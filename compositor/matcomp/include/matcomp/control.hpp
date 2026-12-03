#pragma once

#include "matcomp/types.hpp"

#include <memory>
#include <string>
#include <vector>

namespace matcomp {

class Server;

// Unix-stream control socket ($XDG_RUNTIME_DIR/matcomp-control.sock) that lets
// the shell drive workspaces, launching and closing from outside the
// compositor. One command per line, one reply line per command. All I/O is
// non-blocking and runs on the compositor's wl_event_loop, so commands execute
// on the main loop exactly like keybindings do.
class ControlSocket {
public:
    ControlSocket(Server& server, wl_event_loop* loop);
    ~ControlSocket();
    ControlSocket(const ControlSocket&) = delete;
    ControlSocket& operator=(const ControlSocket&) = delete;

    // Creates, binds and listens. Failure (e.g. no XDG_RUNTIME_DIR) is logged
    // and reported; the compositor keeps running without shell control.
    bool start();
    // Removes event sources, closes every connection and unlinks the socket.
    void stop();

    // Executes one protocol line and returns the reply (without newline).
    // Exposed so the headless self-test can cover the protocol without I/O.
    std::string execute(const std::string& line);

private:
    struct Client {
        int fd{-1};
        wl_event_source* source{nullptr};
        std::string inbuf;
        std::string outbuf;
    };

    static int on_accept(int fd, uint32_t mask, void* data);
    static int on_client_io(int fd, uint32_t mask, void* data);
    void accept_clients();
    void client_io(Client& client, uint32_t mask);
    bool flush(Client& client);
    void drop_client(Client& client);

    Server& server_;
    wl_event_loop* loop_;
    int listen_fd_{-1};
    wl_event_source* listen_source_{nullptr};
    std::string path_;
    std::vector<std::unique_ptr<Client>> clients_;
};

} // namespace matcomp