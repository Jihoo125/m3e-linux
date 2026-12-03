// matcompctl — command-line client for the matcomp control socket.
//
// Usage: matcompctl status | workspace N | next | prev | launch CMD... | close
//
// Connects to $XDG_RUNTIME_DIR/matcomp-control.sock, sends exactly one protocol
// line, prints the reply verbatim and exits 0 iff the reply starts with "ok".
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>

namespace {

constexpr std::size_t kMaxReply = 64 * 1024;

void usage(const char* program) {
    std::cerr << "Usage: " << program << " status | workspace N | next | prev | launch CMD... | close\n";
}

// Builds the single protocol line for the given arguments, or returns false
// (with a diagnostic) when they do not form a valid command.
bool build_line(int argc, char** argv, std::string& line) {
    const std::string_view command = argv[1];
    if (command == "status" || command == "next" || command == "prev" || command == "close") {
        if (argc != 2) {
            std::cerr << "matcompctl: '" << command << "' takes no arguments\n";
            return false;
        }
        line = command;
        return true;
    }
    if (command == "workspace") {
        if (argc != 3) {
            std::cerr << "matcompctl: 'workspace' needs exactly one index\n";
            return false;
        }
        line = "workspace ";
        line += argv[2];
        return true;
    }
    if (command == "launch") {
        if (argc < 3) {
            std::cerr << "matcompctl: 'launch' needs a command\n";
            return false;
        }
        line = "launch";
        for (int i = 2; i < argc; ++i) {
            line += ' ';
            line += argv[i];
        }
        return true;
    }
    // Unknown commands are forwarded verbatim so the compositor's
    // "err unknown-command" reply (and the nonzero exit) is authoritative.
    if (argc != 2) {
        std::cerr << "matcompctl: '" << command << "' takes no arguments\n";
        return false;
    }
    line = command;
    return true;
}

bool send_all(int fd, const std::string& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
        const ssize_t got = send(fd, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);
        if (got > 0) {
            sent += static_cast<std::size_t>(got);
        } else if (got < 0 && errno == EINTR) {
            continue;
        } else {
            std::cerr << "matcompctl: send: " << std::strerror(errno) << '\n';
            return false;
        }
    }
    return true;
}

// Reads one reply line (without the newline). The compositor answers every
// command with exactly one line, so stop at the first '\n'.
bool read_reply(int fd, std::string& reply) {
    char buffer[4096];
    while (reply.size() < kMaxReply) {
        const ssize_t got = recv(fd, buffer, sizeof(buffer), 0);
        if (got > 0) {
            reply.append(buffer, static_cast<std::size_t>(got));
            if (const auto newline = reply.find('\n'); newline != std::string::npos) {
                reply.resize(newline);
                return true;
            }
        } else if (got == 0) {
            std::cerr << "matcompctl: compositor closed the connection without a reply\n";
            return false;
        } else if (errno == EINTR) {
            continue;
        } else {
            std::cerr << "matcompctl: recv: " << std::strerror(errno) << '\n';
            return false;
        }
    }
    std::cerr << "matcompctl: reply too large\n";
    return false;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        usage(argv[0]);
        return 64;
    }
    std::string line;
    if (!build_line(argc, argv, line)) {
        usage(argv[0]);
        return 64;
    }
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    if (!runtime || !*runtime) {
        std::cerr << "matcompctl: XDG_RUNTIME_DIR is not set\n";
        return 1;
    }
    const std::string path = std::string(runtime) + "/matcomp-control.sock";
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (path.size() >= sizeof(addr.sun_path)) {
        std::cerr << "matcompctl: control socket path too long\n";
        return 1;
    }
    std::memcpy(addr.sun_path, path.data(), path.size());
    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        std::cerr << "matcompctl: socket: " << std::strerror(errno) << '\n';
        return 1;
    }
    // Never hang forever on a wedged compositor.
    const timeval timeout{5, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "matcompctl: cannot connect to " << path << ": " << std::strerror(errno) << '\n';
        close(fd);
        return 1;
    }
    line += '\n';
    std::string reply;
    const bool ok = send_all(fd, line) && read_reply(fd, reply);
    close(fd);
    if (!ok) return 1;
    std::cout << reply << '\n';
    return reply.starts_with("ok") ? 0 : 1;
}