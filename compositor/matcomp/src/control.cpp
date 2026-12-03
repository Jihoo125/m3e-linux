#include "matcomp/control.hpp"
#include "matcomp/server.hpp"

#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace matcomp {
namespace {

// A command line (or pending reply backlog) larger than this is a broken or
// abusive client; drop the connection instead of buffering without bound.
constexpr std::size_t kMaxInput = 64 * 1024;
constexpr std::size_t kMaxOutput = 1024 * 1024;

} // namespace

ControlSocket::ControlSocket(Server& server, wl_event_loop* loop) : server_(server), loop_(loop) {}

ControlSocket::~ControlSocket() { stop(); }

bool ControlSocket::start() {
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    if (!runtime || !*runtime) {
        std::cerr << "matcomp: WARNING XDG_RUNTIME_DIR unset; shell control socket disabled\n";
        return false;
    }
    path_ = std::string(runtime) + "/matcomp-control.sock";
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (path_.size() >= sizeof(addr.sun_path)) {
        std::cerr << "matcomp: WARNING control socket path too long; shell control disabled\n";
        path_.clear();
        return false;
    }
    std::copy(path_.begin(), path_.end(), addr.sun_path);
    listen_fd_ = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (listen_fd_ < 0) {
        std::cerr << "matcomp: WARNING control socket: " << std::strerror(errno) << '\n';
        path_.clear();
        return false;
    }
    auto fail = [this](const char* what) {
        std::cerr << "matcomp: WARNING control socket " << what << ": " << std::strerror(errno) << '\n';
        close(listen_fd_);
        listen_fd_ = -1;
        path_.clear();
        return false;
    };
    if (bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        if (errno != EADDRINUSE) return fail("bind");
        // Either another compositor owns the socket, or a previous instance
        // crashed without cleanup. Only replace it if nobody answers.
        const int probe = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        const bool live = probe >= 0 && connect(probe, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0;
        if (probe >= 0) close(probe);
        if (live) {
            std::cerr << "matcomp: WARNING control socket already served by another instance\n";
            close(listen_fd_);
            listen_fd_ = -1;
            path_.clear();
            return false;
        }
        unlink(path_.c_str());
        if (bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) return fail("bind");
    }
    // Private to the session user before anyone can connect.
    if (fchmod(listen_fd_, 0600) < 0) return fail("chmod");
    if (listen(listen_fd_, 8) < 0) return fail("listen");
    listen_source_ = wl_event_loop_add_fd(loop_, listen_fd_, WL_EVENT_READABLE, &ControlSocket::on_accept, this);
    if (!listen_source_) return fail("event source");
    std::cout << "matcomp: control socket " << path_ << '\n';
    return true;
}

void ControlSocket::stop() {
    for (auto& client : clients_) {
        if (client->source) wl_event_source_remove(client->source);
        if (client->fd >= 0) close(client->fd);
    }
    clients_.clear();
    if (listen_source_) {
        wl_event_source_remove(listen_source_);
        listen_source_ = nullptr;
    }
    if (listen_fd_ >= 0) {
        close(listen_fd_);
        listen_fd_ = -1;
    }
    if (!path_.empty()) {
        unlink(path_.c_str());
        path_.clear();
    }
}

std::string ControlSocket::execute(const std::string& line) {
    std::string_view text(line);
    if (!text.empty() && text.back() == '\r') text.remove_suffix(1);
    const auto sep = text.find_first_of(" \t");
    const std::string_view command = text.substr(0, sep);
    std::string_view rest = sep == std::string_view::npos ? std::string_view{} : text.substr(sep + 1);
    while (!rest.empty() && (rest.front() == ' ' || rest.front() == '\t')) rest.remove_prefix(1);
    if (command == "status") {
        return "ok current=" + std::to_string(server_.current_workspace())
            + " count=" + std::to_string(server_.workspace_count());
    }
    if (command == "workspace") {
        int workspace = -1;
        const auto parsed = std::from_chars(rest.data(), rest.data() + rest.size(), workspace);
        if (rest.empty() || parsed.ec != std::errc{} || parsed.ptr != rest.data() + rest.size()
                || workspace < 0 || workspace >= server_.workspace_count())
            return "err bad-workspace";
        server_.switch_workspace(workspace);
        return "ok workspace=" + std::to_string(workspace);
    }
    if (command == "next") {
        server_.next_workspace();
        return "ok workspace=" + std::to_string(server_.current_workspace());
    }
    if (command == "prev") {
        server_.prev_workspace();
        return "ok workspace=" + std::to_string(server_.current_workspace());
    }
    if (command == "launch") {
        if (rest.empty()) return "err bad-command";
        server_.launch(std::string(rest));
        return "ok launched";
    }
    if (command == "close") {
        server_.request_close();
        return "ok";
    }
    return "err unknown-command";
}

int ControlSocket::on_accept(int, uint32_t, void* data) {
    static_cast<ControlSocket*>(data)->accept_clients();
    return 0;
}

void ControlSocket::accept_clients() {
    for (;;) {
        const int fd = accept4(listen_fd_, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC);
        if (fd < 0) {
            if (errno == EINTR) continue;
            break; // EAGAIN: everything accepted; anything else: stop trying.
        }
        auto client = std::make_unique<Client>();
        client->fd = fd;
        client->source = wl_event_loop_add_fd(loop_, fd, WL_EVENT_READABLE, &ControlSocket::on_client_io, this);
        if (!client->source) {
            close(fd);
            continue;
        }
        clients_.push_back(std::move(client));
    }
}

int ControlSocket::on_client_io(int fd, uint32_t mask, void* data) {
    auto* self = static_cast<ControlSocket*>(data);
    for (auto& client : self->clients_) {
        if (client->fd == fd) {
            self->client_io(*client, mask);
            return 0; // client_io may have dropped (and freed) the client.
        }
    }
    return 0;
}

void ControlSocket::client_io(Client& client, uint32_t mask) {
    bool dead = false;
    if (mask & WL_EVENT_READABLE) {
        char buffer[4096];
        for (;;) {
            const ssize_t got = recv(client.fd, buffer, sizeof(buffer), 0);
            if (got > 0) {
                client.inbuf.append(buffer, static_cast<std::size_t>(got));
                if (client.inbuf.size() > kMaxInput) {
                    dead = true;
                    break;
                }
                // One packet may carry several commands, or only part of one.
                std::size_t newline;
                while ((newline = client.inbuf.find('\n')) != std::string::npos) {
                    std::string line = client.inbuf.substr(0, newline);
                    client.inbuf.erase(0, newline + 1);
                    client.outbuf += execute(line);
                    client.outbuf += '\n';
                }
                if (client.outbuf.size() > kMaxOutput) {
                    dead = true;
                    break;
                }
            } else if (got == 0) {
                dead = true; // Peer closed.
                break;
            } else {
                if (errno == EINTR) continue;
                if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                dead = true;
                break;
            }
        }
    }
    if (!flush(client)) dead = true;
    if (dead || (mask & (WL_EVENT_HANGUP | WL_EVENT_ERROR))) {
        drop_client(client);
        return;
    }
    wl_event_source_fd_update(client.source,
        WL_EVENT_READABLE | (client.outbuf.empty() ? 0 : WL_EVENT_WRITABLE));
}

bool ControlSocket::flush(Client& client) {
    while (!client.outbuf.empty()) {
        const ssize_t sent = send(client.fd, client.outbuf.data(), client.outbuf.size(), MSG_NOSIGNAL);
        if (sent > 0) {
            client.outbuf.erase(0, static_cast<std::size_t>(sent));
        } else if (sent < 0 && errno == EINTR) {
            continue;
        } else {
            // EAGAIN: the remainder goes out when the fd is writable again.
            return errno == EAGAIN || errno == EWOULDBLOCK;
        }
    }
    return true;
}

void ControlSocket::drop_client(Client& client) {
    if (client.source) wl_event_source_remove(client.source);
    if (client.fd >= 0) close(client.fd);
    std::erase_if(clients_, [&client](const auto& item) { return item.get() == &client; });
}

} // namespace matcomp