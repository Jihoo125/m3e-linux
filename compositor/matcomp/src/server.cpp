#include "matcomp/server.hpp"
#include "matcomp/backend.hpp"
#include "matcomp/control.hpp"
#include "matcomp/window.hpp"
#include "xdg-shell-client-protocol.h"

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <poll.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <iostream>
#include <stdexcept>

namespace matcomp {
namespace {

void start_client(void* data) {
    // Owns the command copy: keybinding literals and control-socket lines are
    // both copied here so the idle callback never reads freed caller memory.
    std::unique_ptr<std::string> command(static_cast<std::string*>(data));
    if (fork() == 0) {
        // App output must not depend on the compositor's stdout pipe (a tee
        // that can die). Write straight to the serial console so failures are
        // visible in VM acceptance logs.
        const int tty = ::open("/dev/ttyS0", O_WRONLY | O_NOCTTY);
        if (tty >= 0) {
            ::dup2(tty, 1);
            ::dup2(tty, 2);
            ::close(tty);
        }
        execl("/bin/sh", "/bin/sh", "-c", command->c_str(), static_cast<char*>(nullptr));
        _exit(127);
    }
    // Reap any finished children so launched apps never become zombies.
    while (waitpid(-1, nullptr, WNOHANG) > 0) {}
}

void parse_output_mode(const std::string& text, int& width, int& height, int& refresh) {
    if (text == "auto") return;
    const auto x = text.find('x');
    const auto hz = text.find('@');
    if (x == std::string::npos) throw std::runtime_error("output mode must be WIDTHxHEIGHT[@HZ]");
    width = std::stoi(text.substr(0, x));
    height = std::stoi(text.substr(x + 1, hz == std::string::npos ? std::string::npos : hz - x - 1));
    if (hz != std::string::npos) refresh = static_cast<int>(std::stof(text.substr(hz + 1)) * 1000);
}

// ---------------------------------------------------------------------------
// In-process self-test client. A real Wayland client (wl_display_connect_to_fd
// over a socketpair fed to wl_client_create) maps one xdg toplevel so the
// self-test can assert focus and workspace-tree behaviour with a live view.
// Both ends run on this thread: flush client requests, dispatch the
// compositor's event loop, then drain client events.
// ---------------------------------------------------------------------------
struct SelfTestClient {
    wl_display* display{nullptr};
    wl_compositor* compositor{nullptr};
    xdg_wm_base* wm_base{nullptr};
    wl_shm* shm{nullptr};
    wl_surface* surface{nullptr};
    xdg_surface* xdg_surf{nullptr};
    xdg_toplevel* toplevel{nullptr};
    wl_buffer* buffer{nullptr};
    int buffer_fd{-1};
    bool configured{false};
    bool close_requested{false};
};

void test_registry_global(void* data, wl_registry* registry, uint32_t name, const char* interface, uint32_t) {
    auto* client = static_cast<SelfTestClient*>(data);
    // Version 1 of every global is all the test requests need.
    if (std::strcmp(interface, wl_compositor_interface.name) == 0)
        client->compositor = static_cast<wl_compositor*>(wl_registry_bind(registry, name, &wl_compositor_interface, 1));
    else if (std::strcmp(interface, xdg_wm_base_interface.name) == 0)
        client->wm_base = static_cast<xdg_wm_base*>(wl_registry_bind(registry, name, &xdg_wm_base_interface, 1));
    else if (std::strcmp(interface, wl_shm_interface.name) == 0)
        client->shm = static_cast<wl_shm*>(wl_registry_bind(registry, name, &wl_shm_interface, 1));
}
void test_registry_global_remove(void*, wl_registry*, uint32_t) {}
const wl_registry_listener test_registry_listener = {test_registry_global, test_registry_global_remove};

void test_wm_base_ping(void*, xdg_wm_base* base, uint32_t serial) { xdg_wm_base_pong(base, serial); }
const xdg_wm_base_listener test_wm_base_listener = {.ping = test_wm_base_ping};

void test_xdg_surface_configure(void* data, xdg_surface* surface, uint32_t serial) {
    static_cast<SelfTestClient*>(data)->configured = true;
    xdg_surface_ack_configure(surface, serial);
}
const xdg_surface_listener test_xdg_surface_listener = {.configure = test_xdg_surface_configure};

void test_toplevel_configure(void*, xdg_toplevel*, int32_t, int32_t, wl_array*) {}
void test_toplevel_close(void* data, xdg_toplevel*) { static_cast<SelfTestClient*>(data)->close_requested = true; }
const xdg_toplevel_listener test_toplevel_listener = {.configure = test_toplevel_configure, .close = test_toplevel_close};

// Pumps both ends until done() or the round budget runs out. Client-side
// events must be read explicitly (dispatch_pending only serves already-read
// events), using the non-blocking prepare_read/read_events pattern so the
// compositor's loop can run between iterations.
bool test_pump(Server& server, wl_display* client_display, const std::function<bool()>& done, int rounds = 500) {
    for (int i = 0; i < rounds; ++i) {
        if (done()) return true;
        if (client_display) {
            wl_display_flush(client_display);
            while (wl_display_prepare_read(client_display) != 0)
                wl_display_dispatch_pending(client_display);
            pollfd pfd{wl_display_get_fd(client_display), POLLIN, 0};
            if (poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) wl_display_read_events(client_display);
            else wl_display_cancel_read(client_display);
            wl_display_dispatch_pending(client_display);
        }
        wl_event_loop_dispatch(server.event_loop(), 5);
        // wl_display_run flushes client output after every dispatch; a bare
        // wl_event_loop_dispatch does not, so do it explicitly here.
        wl_display_flush_clients(server.display_);
    }
    return done();
}

bool test_client_create_view(Server& server, SelfTestClient& client) {
    int fds[2];
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, fds) < 0) return false;
    if (!wl_client_create(server.display_, fds[0])) {
        close(fds[0]);
        close(fds[1]);
        return false;
    }
    client.display = wl_display_connect_to_fd(fds[1]); // owns fds[1]
    if (!client.display) return false;
    wl_registry* registry = wl_display_get_registry(client.display);
    wl_registry_add_listener(registry, &test_registry_listener, &client);
    if (!test_pump(server, client.display, [&] { return client.compositor && client.wm_base && client.shm; }))
        return false;
    wl_registry_destroy(registry);
    xdg_wm_base_add_listener(client.wm_base, &test_wm_base_listener, &client);
    client.surface = wl_compositor_create_surface(client.compositor);
    client.xdg_surf = xdg_wm_base_get_xdg_surface(client.wm_base, client.surface);
    xdg_surface_add_listener(client.xdg_surf, &test_xdg_surface_listener, &client);
    client.toplevel = xdg_surface_get_toplevel(client.xdg_surf);
    xdg_toplevel_add_listener(client.toplevel, &test_toplevel_listener, &client);
    xdg_toplevel_set_title(client.toplevel, "matcomp-self-test");
    xdg_toplevel_set_app_id(client.toplevel, "matcomp-self-test");
    wl_surface_commit(client.surface); // initial commit: asks for the first configure
    if (!test_pump(server, client.display, [&] { return client.configured; })) return false;
    // A 64x64 shm buffer is enough for the surface to map; contents stay zero.
    constexpr int kSize = 64;
    client.buffer_fd = memfd_create("matcomp-self-test", MFD_CLOEXEC);
    if (client.buffer_fd < 0 || ftruncate(client.buffer_fd, kSize * kSize * 4) < 0) return false;
    wl_shm_pool* pool = wl_shm_create_pool(client.shm, client.buffer_fd, kSize * kSize * 4);
    client.buffer = wl_shm_pool_create_buffer(pool, 0, kSize, kSize, kSize * 4, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    wl_surface_attach(client.surface, client.buffer, 0, 0);
    wl_surface_damage(client.surface, 0, 0, kSize, kSize);
    wl_surface_commit(client.surface);
    return test_pump(server, client.display, [&] {
        return !server.views_.empty() && server.views_.front()->mapped;
    });
}

void test_client_destroy(Server& server, SelfTestClient& client) {
    if (client.buffer) wl_buffer_destroy(client.buffer);
    if (client.toplevel) xdg_toplevel_destroy(client.toplevel);
    if (client.xdg_surf) xdg_surface_destroy(client.xdg_surf);
    if (client.surface) wl_surface_destroy(client.surface);
    if (client.display) {
        wl_display_flush(client.display);
        wl_display_disconnect(client.display); // closes the fd; server drops the client
        client.display = nullptr;
    }
    if (client.buffer_fd >= 0) close(client.buffer_fd);
    test_pump(server, nullptr, [&] { return server.views_.empty(); }, 200);
}

// Connects to a real control socket like matcompctl does and checks replies.
// Uses a private temp runtime dir: the inherited XDG_RUNTIME_DIR may sit on a
// filesystem that cannot host AF_UNIX sockets (e.g. WSL's /mnt/c).
bool test_control_socket_io(Server& server) {
    char dir[] = "/tmp/matcomp-selftest-XXXXXX";
    if (!mkdtemp(dir)) return false;
    const char* previous = std::getenv("XDG_RUNTIME_DIR");
    const std::string saved = previous ? previous : "";
    setenv("XDG_RUNTIME_DIR", dir, 1);
    ControlSocket control(server, server.event_loop());
    const bool started = control.start();
    if (previous) setenv("XDG_RUNTIME_DIR", saved.c_str(), 1);
    else unsetenv("XDG_RUNTIME_DIR");
    if (!started) {
        rmdir(dir);
        return false;
    }
    const std::string path = std::string(dir) + "/matcomp-control.sock";
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::copy(path.begin(), path.end(), addr.sun_path);
    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    bool ok = fd >= 0 && connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0;
    // One command per round trip, exactly like the CLI.
    const auto round_trip = [&](const std::string& command, const std::string& expected) {
        if (!ok) return;
        const std::string line = command + "\n";
        ok = send(fd, line.data(), line.size(), MSG_NOSIGNAL) == static_cast<ssize_t>(line.size());
        std::string reply;
        for (int i = 0; ok && i < 200 && reply.find('\n') == std::string::npos; ++i) {
            wl_event_loop_dispatch(server.event_loop(), 5);
            char buffer[256];
            const ssize_t got = recv(fd, buffer, sizeof(buffer), MSG_DONTWAIT);
            if (got > 0) reply.append(buffer, static_cast<std::size_t>(got));
            else if (got < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) ok = false;
        }
        ok = ok && reply == expected + "\n";
        if (!ok) std::cerr << "matcomp: self-test control reply for '" << command << "': " << reply;
    };
    round_trip("status", "ok current=" + std::to_string(server.current_workspace())
        + " count=" + std::to_string(server.workspace_count()));
    round_trip("workspace 1", "ok workspace=1");
    ok = ok && server.current_workspace() == 1;
    round_trip("workspace 0", "ok workspace=0");
    if (fd >= 0) close(fd);
    control.stop();
    rmdir(dir);
    return ok;
}

} // namespace

Server::Server(Config config) : config_(std::move(config)) {}
Server::~Server() {
    // Control sources must be removed while the display event loop is alive.
    control_.reset();
    // Outputs must be destroyed while their signal listeners and Server-owned
    // storage are still valid. wlr_backend_destroy emits output.destroy.
    if (backend_) wlr_backend_destroy(backend_);
    listeners_.clear();
    if (display_) wl_display_destroy(display_);
}

void Server::initialize() {
    wlr_log_init(WLR_INFO, nullptr);
    display_ = wl_display_create();
    if (!display_) throw std::runtime_error("cannot create Wayland display");
    create_backend();
    scene_ = wlr_scene_create();
    layout_ = wlr_output_layout_create();
    if (!scene_ || !layout_) throw std::runtime_error("cannot create compositor scene/output layout");
    background_tree_ = wlr_scene_tree_create(&scene_->node);
    bottom_tree_ = wlr_scene_tree_create(&scene_->node);
    for (auto*& tree : workspace_trees_) tree = wlr_scene_tree_create(&scene_->node);
    fullscreen_tree_ = wlr_scene_tree_create(&scene_->node);
    const float backdrop_color[] = {0.075f, 0.067f, 0.09f, 1.0f};
    // The backdrop must live in the background layer. Creating it on the scene
    // root after the workspace trees would paint it OVER every client window.
    backdrop_ = wlr_scene_rect_create(&background_tree_->node, 0, 0, backdrop_color);
    if (!backdrop_) throw std::runtime_error("cannot create scene backdrop");
    top_tree_ = wlr_scene_tree_create(&scene_->node);
    overlay_tree_ = wlr_scene_tree_create(&scene_->node);
    popups_ = wlr_scene_tree_create(&scene_->node);
    for (std::size_t i = 0; i < workspace_trees_.size(); ++i)
        wlr_scene_node_set_enabled(&workspace_trees_[i]->node, i == 0);
    wlr_scene_node_set_enabled(&fullscreen_tree_->node, false);
    const float color[] = {0.075f, 0.067f, 0.09f, 1.0f};
    wlr_scene_rect_set_color(backdrop_, color);
    create_protocols();

    cursor_ = wlr_cursor_create();
    wlr_cursor_attach_output_layout(cursor_, layout_);
    cursor_manager_ = wlr_xcursor_manager_create(nullptr, 24);
    if (!wlr_xcursor_manager_load(cursor_manager_, 1))
        std::cerr << "matcomp: WARNING xcursor theme failed to load (no visible cursor)\n";
    seat_ = wlr_seat_create(display_, "seat0");
    if (!seat_) throw std::runtime_error("cannot create seat");
    xkb_context_ = {xkb_context_new(XKB_CONTEXT_NO_FLAGS), xkb_context_unref};

    auto bind = [this](auto& signal, auto callback) {
        listeners_.push_back(std::make_unique<Listener>());
        listeners_.back()->connect(signal, std::move(callback));
    };
    bind(backend_->events.new_output, [this](void* data) { add_output(static_cast<wlr_output*>(data)); });
    bind(backend_->events.new_input, [this](void* data) { add_input(static_cast<wlr_input_device*>(data)); });
    bind(cursor_->events.motion, [this](void* data) {
        auto* event = static_cast<wlr_event_pointer_motion*>(data);
        wlr_cursor_move(cursor_, event->device, event->delta_x, event->delta_y);
        process_cursor_motion(event->time_msec);
    });
    bind(cursor_->events.motion_absolute, [this](void* data) {
        auto* event = static_cast<wlr_event_pointer_motion_absolute*>(data);
        wlr_cursor_warp_absolute(cursor_, event->device, event->x, event->y);
        process_cursor_motion(event->time_msec);
    });
    bind(cursor_->events.button, [this](void* data) { on_cursor_button(static_cast<wlr_event_pointer_button*>(data)); });
    bind(cursor_->events.axis, [this](void* data) {
        auto* event = static_cast<wlr_event_pointer_axis*>(data);
        wlr_seat_pointer_notify_axis(seat_, event->time_msec, event->orientation,
            event->delta, event->delta_discrete, event->source);
    });
    bind(cursor_->events.frame, [this](void*) { pointer_frame(); });
    bind(xdg_shell_->events.new_surface, [this](void* data) { add_view(static_cast<wlr_xdg_surface*>(data)); });
    bind(layer_shell_->events.new_surface, [this](void* data) { add_layer(static_cast<wlr_layer_surface_v1*>(data)); });
    bind(decorations_->events.new_toplevel_decoration, [this](void* data) {
        auto* decoration = static_cast<wlr_xdg_toplevel_decoration_v1*>(data);
        wlr_xdg_toplevel_decoration_v1_set_mode(decoration,
            config_.server_decorations ? WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE
                                       : WLR_XDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE);
    });
    bind(seat_->events.request_set_cursor, [this](void* data) {
        auto* event = static_cast<wlr_seat_pointer_request_set_cursor_event*>(data);
        if (seat_->pointer_state.focused_client == event->seat_client)
            wlr_cursor_set_surface(cursor_, event->surface, event->hotspot_x, event->hotspot_y);
    });
    event_loop_ = wl_display_get_event_loop(display_);
}

void Server::create_backend() {
    if (config_.backend == BackendPreference::Headless) {
        backend_ = wlr_headless_backend_create(display_);
    } else {
        // The DRM backend alone creates NO input devices. libinput must be
        // requested explicitly or the session has no keyboard/pointer at all.
        if (config_.backend == BackendPreference::Drm) setenv("WLR_BACKENDS", "drm,libinput", 1);
        backend_ = wlr_backend_autocreate(display_);
    }
    if (!backend_) throw std::runtime_error("cannot create wlroots backend (try --headless)");
    renderer_ = wlr_renderer_autocreate(backend_);
    if (!renderer_) throw std::runtime_error("cannot create renderer");
    wlr_renderer_init_wl_display(renderer_, display_);
    allocator_ = wlr_allocator_autocreate(backend_, renderer_);
    if (!allocator_) wlr_log(WLR_INFO, "headless backend uses its own software buffers; no allocator");
    std::cerr << "matcomp: backend initialized (headless=" << (config_.backend == BackendPreference::Headless) << ")\n";
}

void Server::create_protocols() {
    wlr_compositor_create(display_, renderer_);
    wlr_data_device_manager_create(display_);
    wlr_primary_selection_v1_device_manager_create(display_);
    xdg_shell_ = wlr_xdg_shell_create(display_);
    layer_shell_ = wlr_layer_shell_v1_create(display_);
    decorations_ = wlr_xdg_decoration_manager_v1_create(display_);
    wlr_presentation_create(display_, backend_);
    // Real screen capture for the screenshot tool (wlr-screencopy-unstable-v1).
    wlr_screencopy_manager_v1_create(display_);
}

void Server::run(const std::string& startup_command) {
    if (config_.backend == BackendPreference::Headless && outputs_.empty()) {
        auto* output = wlr_headless_add_output(backend_, config_.headless_width, config_.headless_height);
        if (!output) throw std::runtime_error("cannot create headless output");
        add_output(output);
    }
    if (!wlr_backend_start(backend_)) throw std::runtime_error("cannot start wlroots backend");
    const char* requested_socket = std::getenv("WAYLAND_DISPLAY");
    const char* socket = requested_socket && *requested_socket
            ? requested_socket : wl_display_add_socket_auto(display_);
    if (requested_socket && *requested_socket && wl_display_add_socket(display_, requested_socket) != 0)
        socket = nullptr;
    if (!socket) throw std::runtime_error("cannot allocate Wayland socket");
    setenv("WAYLAND_DISPLAY", socket, 1);
    std::cout << "matcomp: WAYLAND_DISPLAY=" << socket << '\n';
    // Shell control channel (matcompctl). A failure here disables shell
    // control but must not take the whole session down.
    control_ = std::make_unique<ControlSocket>(*this, event_loop_);
    if (!control_->start()) control_.reset();
    // SIGTERM/SIGINT terminate the display loop so run() returns and the
    // control socket is unlinked; a bare kill would leave a stale socket.
    const auto on_signal = [](int, void* data) {
        wl_display_terminate(static_cast<Server*>(data)->display_);
        return 0;
    };
    wl_event_loop_add_signal(event_loop_, SIGTERM, on_signal, this);
    wl_event_loop_add_signal(event_loop_, SIGINT, on_signal, this);
    if (!startup_command.empty()) launch(startup_command);
    wl_display_run(display_);
    if (control_) control_->stop();
}

bool Server::self_test() {
    if (config_.backend != BackendPreference::Headless) return false;
    if (outputs_.empty()) {
        auto* output = wlr_headless_add_output(backend_, 800, 600);
        if (!output) return false;
        add_output(output);
    }
    if (!wlr_backend_start(backend_)) return false;
    if (outputs_.empty()) return false;
    process_cursor_motion(0);

    const auto check = [](bool condition, const char* what) {
        if (!condition) std::cerr << "matcomp: self-test FAILED: " << what << '\n';
        return condition;
    };
    const auto trees_gated = [&](int active) {
        for (int i = 0; i < workspace_count(); ++i)
            if (workspace_trees_[i]->node.state.enabled != (i == active)) return false;
        return true;
    };
    bool ok = true;

    // Workspace switching and tree gating with no views at all.
    ok &= check(workspace_count() == 4 && current_workspace() == 0, "initial workspace state");
    switch_workspace(2);
    ok &= check(current_workspace() == 2, "switch_workspace(2)");
    ok &= check(trees_gated(2), "only the active workspace tree is enabled");
    ok &= check(focused_view() == nullptr, "empty workspace has no focused view");
    next_workspace();
    next_workspace(); // 3 -> 0 wrap
    ok &= check(current_workspace() == 0, "next_workspace wraps around");
    prev_workspace(); // 0 -> 3 wrap
    ok &= check(current_workspace() == 3, "prev_workspace wraps around");
    switch_workspace(0);

    // A real mapped view, driven by an in-process Wayland client.
    SelfTestClient client;
    const bool have_view = test_client_create_view(*this, client);
    ok &= check(have_view, "in-process test client mapped a view");
    View* view = have_view ? views_.front().get() : nullptr;
    if (have_view) {
        ok &= check(view->mapped && view->workspace == 0, "test view mapped on workspace 0");
        ok &= check(focused_view() == view, "newly mapped view takes keyboard focus");
        switch_workspace(1);
        ok &= check(trees_gated(1), "tree gating follows the switch");
        ok &= check(focused_view() == nullptr, "focus does not follow to an empty workspace");
        switch_workspace(0);
        ok &= check(focused_view() == view, "returning restores the remembered focus");
        move_to_workspace(*view, 2);
        ok &= check(view->workspace == 2 && focused_view() == nullptr,
            "moving the focused view away drops focus");
        switch_workspace(2);
        ok &= check(focused_view() == view, "moved view is focused on its new workspace");
    }

    // Control protocol coverage without socket I/O.
    ControlSocket control(*this, event_loop_);
    ok &= check(control.execute("status") == "ok current=2 count=4", "status reply");
    ok &= check(control.execute("workspace 0") == "ok workspace=0", "workspace reply");
    ok &= check(current_workspace() == 0 && focused_view() == nullptr, "socket workspace switch applies");
    ok &= check(control.execute("workspace 4") == "err bad-workspace", "out-of-range workspace rejected");
    ok &= check(control.execute("workspace x") == "err bad-workspace", "non-numeric workspace rejected");
    ok &= check(control.execute("next") == "ok workspace=1", "next reply");
    ok &= check(control.execute("prev") == "ok workspace=0", "prev reply");
    ok &= check(control.execute("launch true") == "ok launched", "launch reply");
    wl_event_loop_dispatch(event_loop_, 0); // run the launch idle callback
    ok &= check(control.execute("frobnicate") == "err unknown-command", "unknown command rejected");
    if (have_view) {
        ok &= check(control.execute("workspace 2") == "ok workspace=2", "switch back to the view");
        ok &= check(control.execute("close") == "ok", "close reply");
        ok &= test_pump(*this, client.display, [&] { return client.close_requested; }, 200);
        ok &= check(client.close_requested, "close reaches the focused view");
    }

    // Real socket round trip, like matcompctl does it.
    ok &= check(test_control_socket_io(*this), "control socket status/workspace round trip");

    test_client_destroy(*this, client);
    if (have_view) ok &= check(views_.empty(), "test view removed when the client disconnects");
    switch_workspace(0);
    if (ok) std::cout << "matcomp: self-test passed (workspaces + control socket)\n";
    return ok;
}

void Server::add_output(wlr_output* raw) {
    if (!raw) return;
    if (!wlr_output_is_headless(raw)) {
        if (config_.output_mode != "auto") {
            int width = raw->width, height = raw->height, refresh = raw->refresh;
            parse_output_mode(config_.output_mode, width, height, refresh);
            wlr_output_set_custom_mode(raw, width, height, refresh);
        } else {
            wlr_output_set_mode(raw, wlr_output_preferred_mode(raw));
        }
    }
    auto output = std::make_unique<Output>(*this, raw);
    outputs_.push_back(std::move(output));
    wlr_output_layout_add_auto(layout_, raw);
    // Every real output must be initialized with the allocator/renderer before
    // enabling it, as required by wlroots' DRM backend. This also schedules the
    // first frame after a modeset; skipping it leaves clients unexposed.
    if (!wlr_output_is_headless(raw)) {
        if (!wlr_output_init_render(raw, allocator_, renderer_))
            throw std::runtime_error("cannot initialize output rendering");
        // The pixman renderer composites everything in software; hardware
        // cursor planes are invisible to screen capture and vary per virtual
        // GPU. Lock software cursors so the pointer is always in the frame.
        wlr_output_lock_software_cursors(raw, true);
        wlr_output_enable(raw, true);
        if (!wlr_output_commit(raw))
            wlr_log(WLR_ERROR, "initial output commit failed for %s", raw->name ? raw->name : "unknown");
    }
    wlr_scene_output_create(scene_, raw);
    apply_output_layout();
    // A new DRM output must request its first frame explicitly. Otherwise a
    // freshly mapped shell can remain blank until an unrelated input event.
    if (!wlr_output_is_headless(raw)) {
        wlr_output_schedule_frame(raw);
        std::cout << "matcomp: scheduled initial frame frame_pending=" << raw->frame_pending << '\n';
    }
}

void Server::add_input(wlr_input_device* device) {
    std::cout << "matcomp: input device type=" << device->type
              << " name=" << (device->name ? device->name : "unknown") << '\n';
    if (device->type == WLR_INPUT_DEVICE_KEYBOARD) {
        keyboards_.push_back(std::make_unique<Keyboard>(*this, device));
        wlr_seat_set_capabilities(seat_, WL_SEAT_CAPABILITY_KEYBOARD | WL_SEAT_CAPABILITY_POINTER);
    } else if (device->type == WLR_INPUT_DEVICE_POINTER) {
        wlr_cursor_attach_input_device(cursor_, device);
        wlr_seat_set_capabilities(seat_, WL_SEAT_CAPABILITY_POINTER |
            (keyboards_.empty() ? 0 : WL_SEAT_CAPABILITY_KEYBOARD));
        wlr_xcursor_manager_set_cursor_image(cursor_manager_, "left_ptr", cursor_);
    }
}

void Server::add_view(wlr_xdg_surface* surface) {
    if (surface->role == WLR_XDG_SURFACE_ROLE_POPUP) {
        if (surface->popup->parent) new Popup(*this, popup_parent(), surface);
        return;
    }
    if (surface->role != WLR_XDG_SURFACE_ROLE_TOPLEVEL) return;
    views_.push_back(std::make_unique<View>(*this, surface));
}

void Server::add_layer(wlr_layer_surface_v1* surface) {
    layers_.push_back(std::make_unique<LayerSurface>(*this, surface, surface->output));
}

Output* Server::primary_output() const { return outputs_.empty() ? nullptr : outputs_.front().get(); }

Output* Server::output_at(double x, double y) const {
    auto* raw = wlr_output_layout_output_at(layout_, x, y);
    if (!raw) return primary_output();
    return raw->data ? static_cast<Output*>(raw->data) : nullptr;
}

Output* Server::output_for(const View& view) const {
    if (view.output && view.output->data) return static_cast<Output*>(view.output->data);
    return output_at(view.x, view.y);
}

wlr_box Server::output_box(Output& output, bool usable) const {
    auto* box = wlr_output_layout_get_box(layout_, output.raw);
    if (!box) return {0, 0, 800, 600};
    wlr_box result = *box;
    if (usable) {
        result.x += output.reserved_left;
        result.y += output.reserved_top;
        result.width -= output.reserved_left + output.reserved_right;
        result.height -= output.reserved_top + output.reserved_bottom;
    }
    return result;
}

void Server::apply_output_layout() {
    for (auto& output : outputs_) {
        auto box = output_box(*output, false);
        wlr_scene_rect_set_size(backdrop_, box.width, box.height);
        for (auto& view : views_) {
            if (view->maximized || view->fullscreen) view->place(output_box(*output, true));
        }
        for (auto& layer : layers_) if (layer->mapped) arrange_layer(*layer);
    }
    update_reserved_areas();
}

void Server::update_workspaces() {
    for (std::size_t i = 0; i < workspace_trees_.size(); ++i)
        wlr_scene_node_set_enabled(&workspace_trees_[i]->node, static_cast<int>(i) == current_workspace_);
    // Fullscreen views live in a single tree above all workspaces. Gate each
    // node by its workspace, and the tree by whether anything on the current
    // workspace is fullscreen; otherwise a fullscreen window would follow the
    // user across every workspace switch.
    bool fullscreen_visible = false;
    for (auto& view : views_) {
        if (!view->fullscreen || !view->tree) continue;
        const bool visible = view->mapped && view->workspace == current_workspace_;
        wlr_scene_node_set_enabled(&view->tree->node, visible);
        fullscreen_visible = fullscreen_visible || visible;
    }
    wlr_scene_node_set_enabled(&fullscreen_tree_->node, fullscreen_visible);
    if (focused_ && focused_->workspace != current_workspace_) focus_best();
}

void Server::update_reserved_areas() {
    for (auto& output : outputs_) {
        output->reserved_top = output->reserved_right = output->reserved_bottom = output->reserved_left = 0;
        auto* manager = layer_shell_;
        (void)manager;
        for (auto& layer : layers_) {
            if (layer->output != output->raw || !layer->mapped || layer->surface->current.exclusive_zone <= 0) continue;
            const auto& state = layer->surface->current;
            if (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP) output->reserved_top += state.exclusive_zone;
            if (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM) output->reserved_bottom += state.exclusive_zone;
            if (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT) output->reserved_left += state.exclusive_zone;
            if (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT) output->reserved_right += state.exclusive_zone;
        }
    }
}

void Server::arrange_layer(LayerSurface& layer) {
    auto* output = layer.output && layer.output->data ? static_cast<Output*>(layer.output->data) : primary_output();
    if (!output) return;
    auto box = output_box(*output, true);
    const auto& state = layer.surface->current;
    int width = state.desired_width;
    int height = state.desired_height;
    const bool horizontal = (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT) && (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    const bool vertical = (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP) && (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM);
    if (horizontal) width = box.width;
    if (vertical) height = box.height;
    int x = box.x;
    int y = box.y;
    if (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT) x = box.x + box.width - width;
    else if (!(state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT)) x = box.x + (box.width - width) / 2;
    if (state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM) y = box.y + box.height - height;
    else if (!(state.anchor & ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP)) y = box.y + (box.height - height) / 2;
    if (!layer.tree) {
        // Parent into the tree matching the surface's requested layer. The old
        // code put EVERY layer surface in top_tree_, so a BACKGROUND desktop
        // shell rendered above (and stole pointer input from) app windows, and
        // OVERLAY surfaces had no true overlay path.
        wlr_scene_tree* parent = nullptr;
        switch (layer.scene_layer) {
        case ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND: parent = background_tree_; break;
        case ZWLR_LAYER_SHELL_V1_LAYER_BOTTOM: parent = bottom_tree_; break;
        case ZWLR_LAYER_SHELL_V1_LAYER_TOP: parent = top_tree_; break;
        case ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY: parent = overlay_tree_; break;
        }
        auto* node = wlr_scene_surface_create(&parent->node, layer.surface->surface);
        if (!node) return;
        // A wlroots scene-surface node has no public tree accessor in 0.15.
        layer.tree = reinterpret_cast<wlr_scene_tree*>(node);
    }
    wlr_scene_node_set_position(&layer.tree->node, x, y);
    wlr_layer_surface_v1_configure(layer.surface, static_cast<uint32_t>(width), static_cast<uint32_t>(height));
    layer.owner = {SurfaceOwner::Kind::LayerSurface, &layer.tree->node};
    layer.tree->node.data = &layer.owner;
}

void Server::on_layer_mapped(LayerSurface& layer) {
    arrange_layer(layer);
    // Only keyboard-interactive layers take the seat keyboard on map. A
    // non-interactive desktop background must not steal focus from apps.
    if (layer.surface->current.keyboard_interactive) focus_layer(layer);
    update_reserved_areas();
    apply_output_layout();
}

void Server::on_layer_unmapped(LayerSurface& layer) {
    if (focused_layer_ == &layer) focused_layer_ = nullptr;
    update_reserved_areas();
    apply_output_layout();
    focus_best();
}

void Server::remove_layer(LayerSurface& layer) {
    if (focused_layer_ == &layer) focused_layer_ = nullptr;
    std::erase_if(layers_, [&layer](const auto& item) { return item.get() == &layer; });
}

void Server::switch_workspace(int workspace) {
    if (workspace < 0 || workspace >= static_cast<int>(workspace_trees_.size())) return;
    if (workspace == current_workspace_) return;
    // A move/resize grab cannot survive leaving the grabbed view's workspace.
    if (grabbed_) finish_interactive();
    workspaces_[current_workspace_].last_focus = focused_;
    current_workspace_ = workspace;
    update_workspaces();
    // Keyboard focus: the remembered window on the target workspace, else any
    // mapped window there, else nothing. focus_best deactivates the old view.
    focus_best();
    // Pointer focus must not linger on a now-hidden surface. Re-run the hit
    // test at the current cursor position against the newly enabled trees.
    wlr_seat_pointer_clear_focus(seat_);
    process_cursor_motion(0);
}

void Server::next_workspace() {
    switch_workspace((current_workspace_ + 1) % workspace_count());
}

void Server::prev_workspace() {
    switch_workspace((current_workspace_ + workspace_count() - 1) % workspace_count());
}

void Server::move_to_workspace(View& view, int workspace) {
    if (workspace < 0 || workspace >= static_cast<int>(workspace_trees_.size())) return;
    if (view.workspace == workspace) return;
    const bool was_focused = focused_ == &view;
    cancel_interactive(view);
    // A fullscreen node lives in fullscreen_tree_; leaving fullscreen first
    // restores its geometry and puts it back under workspace-tree ownership.
    if (view.fullscreen) fullscreen(view, false);
    view.workspace = workspace;
    if (view.tree) {
        wlr_scene_node_reparent(&view.tree->node, &workspace_trees_[workspace]->node);
        // The workspace tree gates visibility by enable state; the node itself
        // only tracks mapping. Disabling it here would leave the window
        // invisible even after switching to its new workspace.
        wlr_scene_node_set_enabled(&view.tree->node, view.mapped);
    }
    workspaces_[workspace].last_focus = &view;
    if (was_focused) {
        if (workspace == current_workspace_) focus_view(view);
        else focus_best();
    } else if (!focused_ && workspace == current_workspace_ && view.mapped) {
        focus_view(view);
    }
    if (workspace != current_workspace_) {
        // The pointer may have been resting on the moved (now hidden) view.
        wlr_seat_pointer_clear_focus(seat_);
        process_cursor_motion(0);
    }
}

void Server::focus_view(View& view, wlr_surface* surface) {
    if (!view.mapped || view.workspace != current_workspace_) return;
    if (std::getenv("MAT_DEBUG_INPUT"))
        std::cout << "matcomp: keyboard focus -> "
                  << (view.surface->toplevel->title ? view.surface->toplevel->title : "untitled") << '\n';
    // Only one toplevel may believe it is active.
    if (focused_ && focused_ != &view) wlr_xdg_toplevel_set_activated(focused_->surface, false);
    focused_ = &view;
    focused_layer_ = nullptr;
    workspaces_[view.workspace].last_focus = &view;
    wlr_scene_node_raise_to_top(&view.tree->node);
    wlr_xdg_toplevel_set_activated(view.surface, true);
    wlr_seat_keyboard_notify_enter(seat_, surface ? surface : view.surface->surface,
        nullptr, 0, nullptr);
}

void Server::focus_layer(LayerSurface& layer) {
    if (focused_) wlr_xdg_toplevel_set_activated(focused_->surface, false);
    focused_layer_ = &layer;
    focused_ = nullptr;
    wlr_seat_keyboard_notify_enter(seat_, layer.surface->surface, nullptr, 0, nullptr);
}

void Server::focus_best() {
    if (focused_) wlr_xdg_toplevel_set_activated(focused_->surface, false);
    focused_ = nullptr;
    focused_layer_ = nullptr;
    // Prefer the window this workspace last had focused, then the most
    // recently created mapped window.
    View* remembered = workspaces_[current_workspace_].last_focus;
    if (remembered && remembered->mapped && remembered->workspace == current_workspace_) {
        focus_view(*remembered);
        return;
    }
    for (auto it = views_.rbegin(); it != views_.rend(); ++it) {
        if ((*it)->mapped && (*it)->workspace == current_workspace_) {
            focus_view(**it);
            return;
        }
    }
    wlr_seat_keyboard_notify_clear_focus(seat_);
}

void Server::remove_view(View& view) {
    if (focused_ == &view) focused_ = nullptr;
    cancel_interactive(view);
    for (auto& workspace : workspaces_)
        if (workspace.last_focus == &view) workspace.last_focus = nullptr;
    std::erase_if(views_, [&view](const auto& item) { return item.get() == &view; });
    focus_best();
}

void Server::cycle_focus(bool forward) {
    // Collect mapped views on the current workspace in creation order.
    std::vector<View*> candidates;
    for (auto& view : views_)
        if (view->mapped && view->workspace == current_workspace_)
            candidates.push_back(view.get());
    if (candidates.empty()) return;
    if (candidates.size() == 1) { focus_view(*candidates[0]); return; }
    // Find the currently focused view in the list; cycle from there.
    int idx = -1;
    for (int i = 0; i < static_cast<int>(candidates.size()); ++i)
        if (candidates[i] == focused_) { idx = i; break; }
    if (idx < 0) idx = forward ? -1 : 0;
    const int next = forward
        ? (idx + 1) % static_cast<int>(candidates.size())
        : (idx - 1 + static_cast<int>(candidates.size())) % static_cast<int>(candidates.size());
    focus_view(*candidates[next]);
}

void Server::request_close() { if (focused_) wlr_xdg_toplevel_send_close(focused_->surface); }

void Server::launch(const std::string &command) {
    std::cout << "matcomp: launch " << command << '\n';
    // Spawn on the next idle so key handling never blocks on fork/exec. The
    // idle callback owns a heap copy: control-socket command lines die with
    // their connection long before the idle runs.
    wl_event_loop_add_idle(event_loop_, start_client, new std::string(command));
}

wlr_box Server::view_box(const View& view) const {
    return {view.x, view.y, static_cast<int>(view.surface->current.geometry.width), static_cast<int>(view.surface->current.geometry.height)};
}

void Server::snap_view(View& view, Snap snap) {
    auto* output = output_for(view);
    if (!output) return;
    const auto box = output_box(*output, true);
    if (!view.snapped && !view.maximized) view.restore_box = view_box(view);
    wlr_box target = box;
    const int gap = config_.window_gap;
    if (snap == Snap::Left) { target.width /= 2; }
    else if (snap == Snap::Right) { target.x += box.width / 2; target.width /= 2; }
    else if (snap == Snap::Up) { target.height /= 2; }
    else if (snap == Snap::Down) { target.y += box.height / 2; target.height /= 2; }
    else if (snap == Snap::Restore && view.restore_box.width > 0) target = view.restore_box;
    target.x += gap; target.y += gap;
    target.width -= gap * 2; target.height -= gap * 2;
    view.maximized = snap == Snap::Maximize || snap == Snap::Up;
    view.snapped = snap != Snap::Restore;
    view.place(target);
}

void Server::toggle_maximize(View& view) { maximize(view, !view.maximized); }
void Server::maximize(View& view, bool enabled) {
    if (!enabled) { view.place(view.restore_box); view.maximized = false; view.snapped = false; }
    else snap_view(view, Snap::Maximize);
}
void Server::toggle_fullscreen(View& view, wlr_output* output) { fullscreen(view, !view.fullscreen, output); }
void Server::fullscreen(View& view, bool enabled, wlr_output* requested) {
    view.fullscreen = enabled;
    if (requested) view.output = requested;
    if (enabled) {
        if (!view.maximized && !view.snapped) view.restore_box = view_box(view);
        if (view.tree) wlr_scene_node_reparent(&view.tree->node, &fullscreen_tree_->node);
        wlr_xdg_toplevel_set_fullscreen(view.surface, true);
        auto* output = output_for(view);
        if (output) view.place(output_box(*output, false));
    } else {
        wlr_xdg_toplevel_set_fullscreen(view.surface, false);
        if (view.tree) {
            wlr_scene_node_reparent(&view.tree->node, &workspace_trees_[view.workspace]->node);
            wlr_scene_node_set_enabled(&view.tree->node, view.mapped);
        }
        view.place(view.restore_box);
    }
    // Recomputes fullscreen-tree and per-node visibility for every workspace;
    // toggling the tree directly would hide other still-fullscreen views.
    update_workspaces();
}

void Server::begin_interactive(View& view, bool resize, uint32_t edges) {
    if (view.fullscreen) return;
    grabbed_ = &view;
    cursor_mode_ = resize ? CursorMode::Resize : CursorMode::Move;
    grab_x_ = cursor_->x - view.x;
    grab_y_ = cursor_->y - view.y;
    grab_box_ = view_box(view);
    resize_edges_ = edges;
    focus_view(view);
}

void Server::finish_interactive() {
    grabbed_ = nullptr;
    cursor_mode_ = CursorMode::Passthrough;
}

void Server::cancel_interactive(View& view) {
    if (grabbed_ == &view) finish_interactive();
}

HitResult Server::hit_test(double x, double y) const {
    double sx = 0, sy = 0;
    wlr_scene_node* node = wlr_scene_node_at(&scene_->node, x, y, &sx, &sy);
    if (!node || node->type != WLR_SCENE_NODE_SURFACE) return {};
    auto* surface = wlr_scene_surface_from_node(node);
    if (!surface) return {};
    wlr_scene_node* ancestor = node->parent;
    SurfaceOwner* owner = nullptr;
    while (ancestor) {
        if (ancestor->data) { owner = static_cast<SurfaceOwner*>(ancestor->data); break; }
        ancestor = ancestor->parent;
    }
    return {surface->surface, owner, sx, sy};
}

void Server::on_cursor_button(wlr_event_pointer_button* event) {
    if (event->state == WLR_BUTTON_RELEASED) { finish_interactive(); pointer_frame(); return; }
    const HitResult hit = hit_test(cursor_->x, cursor_->y);
    if (hit.owner && hit.owner->kind == SurfaceOwner::Kind::View) {
        for (auto& view : views_) if (&view->owner == hit.owner) { focus_view(*view, hit.surface); break; }
        if (event->button == BTN_LEFT && (wlr_keyboard_get_modifiers(seat_->keyboard_state.keyboard) & WLR_MODIFIER_LOGO) && focused_)
            begin_interactive(*focused_, false, WLR_EDGE_NONE);
    } else if (hit.owner && hit.owner->kind == SurfaceOwner::Kind::LayerSurface) {
        // Only keyboard-interactive layers take the seat keyboard on click.
        // A non-interactive desktop background must not steal focus from apps.
        for (auto& layer : layers_) if (&layer->owner == hit.owner) {
            if (layer->surface->current.keyboard_interactive) focus_layer(*layer);
            break;
        }
    } else focus_best();
    wlr_seat_pointer_notify_button(seat_, event->time_msec, event->button, event->state);
}

void Server::process_cursor_motion(uint32_t time) {
    if (grabbed_) {
        if (cursor_mode_ == CursorMode::Move) {
            grabbed_->x = cursor_->x - grab_x_;
            grabbed_->y = cursor_->y - grab_y_;
            if (grabbed_->tree) wlr_scene_node_set_position(&grabbed_->tree->node, grabbed_->x, grabbed_->y);
        } else {
            int width = grab_box_.width + static_cast<int>(cursor_->x - grab_box_.x - grab_x_);
            int height = grab_box_.height + static_cast<int>(cursor_->y - grab_box_.y - grab_y_);
            grabbed_->place({grab_box_.x, grab_box_.y, std::max(32, width), std::max(32, height)});
        }
        return;
    }
    const HitResult hit = hit_test(cursor_->x, cursor_->y);
    if (hit.surface) {
        wlr_seat_pointer_notify_enter(seat_, hit.surface, hit.sx, hit.sy);
        if (config_.focus_follows_mouse && hit.owner && hit.owner->kind == SurfaceOwner::Kind::View)
            for (auto& view : views_) if (&view->owner == hit.owner) focus_view(*view, hit.surface);
    } else {
        wlr_seat_pointer_clear_focus(seat_);
        wlr_xcursor_manager_set_cursor_image(cursor_manager_, "left_ptr", cursor_);
    }
    if (time) wlr_seat_pointer_notify_motion(seat_, time, hit.sx, hit.sy);
}

void Server::pointer_frame() { wlr_seat_pointer_notify_frame(seat_); }

} // namespace matcomp
