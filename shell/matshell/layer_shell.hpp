#pragma once

#include <QObject>
#include <QEvent>
#include <QPointF>
#include <QPointer>
#include <QSharedPointer>
#include <QSize>
#include <QSocketNotifier>
#include <QTimer>

#include <memory>
#include <vector>

#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

#include "wlr-layer-shell-client-protocol.h"

class QQuickView;
class QQuickItemGrabResult;

namespace mat {

/// Presents the shell window as a wlr-layer-shell BACKGROUND surface.
///
/// matshell renders the wallpaper, dock, panel and overlays in one QML scene.
/// As a plain xdg-toplevel that scene would sit at (32,32) in the workspace
/// tree: clicking the desktop would raise it above every application window
/// (matcomp focus_view -> raise_to_top) and it would vanish on workspace
/// switches. A background layer surface is the correct desktop-shell role:
/// matcomp's scene keeps background_tree_ below the workspace trees, anchors
/// on all four edges size it to the full output at (0,0), and hit_test routes
/// pointer enter/motion/button to it wherever no application covers it.
///
/// Qt has no public layer-shell API (QWindowSystemInterface and the QtWayland
/// shell-integration headers are private), so this backend speaks the Wayland
/// protocol directly with libwayland-client and feeds the QQuickView through
/// public Qt API only:
///   - rendering: QQuickItem::grabToImage (software scene graph) into wl_shm
///     buffers, paced by wl_surface.frame callbacks and QML UpdateRequests;
///   - input: wl_pointer/wl_keyboard events translated to QMouseEvent /
///     QKeyEvent / QWheelEvent and sent to the view with sendEvent;
///   - keyboard focus: set_keyboard_interactive(ON_DEMAND) so matcomp
///     focus_layer() hands the seat keyboard to the shell on click/map.
/// Only public Qt API is used, so the same binary built against Qt 6.2 runs
/// on the Debian 13 Qt 6.8 runtime.
class LayerShell final : public QObject {
    Q_OBJECT
public:
    /// True when a Wayland compositor advertising zwlr_layer_shell_v1 is
    /// reachable. Probed before QGuiApplication exists so main() can select
    /// the offscreen QPA for the layer-backed path.
    static bool available();

    explicit LayerShell(QQuickView *view, QObject *parent = nullptr);
    ~LayerShell() override;

    /// Connects and creates the layer surface. Returns false when the
    /// compositor connection or the layer-shell global is unavailable.
    bool start();

    bool isMapped() const { return m_mapped; }
    QSize size() const { return m_size; }

    /// Open the desktop context menu on the OVERLAY surface at (x,y) in output
    /// coordinates. Falls back to the in-scene menu when no overlay is present.
    Q_INVOKABLE void openDesktopMenu(int x, int y);
    Q_INVOKABLE void closeDesktopMenu();
    Q_INVOKABLE void showWorkspaceOsd(int workspace);
    Q_INVOKABLE void showVolumeOsd(int percent, bool muted);
    Q_INVOKABLE void showBrightnessOsd(int percent);
    bool hasOverlay() const { return m_overlayView != nullptr; }

    bool eventFilter(QObject *watched, QEvent *event) override;

    /// Exposed for unit tests: XKB keysym -> Qt::Key (printable ASCII keysyms
    /// share their code point with Qt::Key; special keys are mapped apart).
    static Qt::Key keysymToQtKey(quint32 keysym);

signals:
    void mappedChanged();
    void configured(const QSize &size);

private:
    struct Buffer {
        wl_buffer *buffer = nullptr;
        uchar *data = nullptr;
        bool busy = false;
    };
    struct Pool {
        wl_shm_pool *pool = nullptr;
        uchar *mapping = nullptr;
        int size = 0;
        Buffer buffers[2];
        bool retiring = false;
    };

    void dispatchEvents();
    void markDirty();
    void maybeRender();
    void renderGrabbed(const QImage &image);
    void commitFrame(Buffer &buffer);
    Pool *createPool(const QSize &size);
    void releasePoolIfDone(Pool &pool);
    void createCursor();
    void setCursor(uint32_t serial);
    void sendMouse(QEvent::Type type, const QPointF &pos, Qt::MouseButton button, ulong timestamp);
    void sendKey(QEvent::Type type, int keycode, ulong timestamp);
    void updateModifiers();
    void stopRepeat();

    // Overlay surface (desktop menu + workspace OSD above app windows).
    bool startOverlay();
    void markOverlayDirty();
    void maybeRenderOverlay();
    void renderOverlayGrabbed(const QImage &image);
    void commitOverlayFrame(Buffer &buffer);
    Pool *createOverlayPool(const QSize &size);
    void releaseOverlayPoolIfDone(Pool &pool);
    void sendOverlayMouse(QEvent::Type type, const QPointF &pos, Qt::MouseButton button, ulong timestamp);

    // Panel TOP-layer surface with exclusive zone (reserves space so apps don't overlap).
    bool startPanel();
    static void panelConfigure(void *data, zwlr_layer_surface_v1 *surface, uint32_t serial, uint32_t width, uint32_t height);
    static void panelClosed(void *data, zwlr_layer_surface_v1 *surface);

    // Wayland has no double-click event; synthesize MouseButtonDblClick from
    // two presses of the same button within the double-click interval.
    uint32_t m_lastPressTime = 0;
    Qt::MouseButton m_lastPressButton = Qt::NoButton;
    QPointF m_lastPressPos;

    // Wayland listeners (static, user data is `this`).
    static void registryGlobal(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version);
    static void registryGlobalRemove(void *data, wl_registry *registry, uint32_t name);
    static void seatCapabilities(void *data, wl_seat *seat, uint32_t capabilities);
    static void seatName(void *data, wl_seat *seat, const char *name);
    static void layerConfigure(void *data, zwlr_layer_surface_v1 *surface, uint32_t serial, uint32_t width, uint32_t height);
    static void layerClosed(void *data, zwlr_layer_surface_v1 *surface);
    static void frameDone(void *data, wl_callback *callback, uint32_t time);
    static void bufferRelease(void *data, wl_buffer *buffer);
    static void pointerEnter(void *data, wl_pointer *pointer, uint32_t serial, wl_surface *surface, wl_fixed_t x, wl_fixed_t y);
    static void pointerLeave(void *data, wl_pointer *pointer, uint32_t serial, wl_surface *surface);
    static void pointerMotion(void *data, wl_pointer *pointer, uint32_t time, wl_fixed_t x, wl_fixed_t y);
    static void pointerButton(void *data, wl_pointer *pointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t state);
    static void pointerAxis(void *data, wl_pointer *pointer, uint32_t time, uint32_t axis, wl_fixed_t value);
    static void overlayConfigure(void *data, zwlr_layer_surface_v1 *surface, uint32_t serial, uint32_t width, uint32_t height);
    static void overlayClosed(void *data, zwlr_layer_surface_v1 *surface);
    static void overlayFrameDone(void *data, wl_callback *callback, uint32_t time);
    static void overlayBufferRelease(void *data, wl_buffer *buffer);
    static void overlayPointerEnter(void *data, wl_pointer *pointer, uint32_t serial, wl_surface *surface, wl_fixed_t x, wl_fixed_t y);
    static void overlayPointerLeave(void *data, wl_pointer *pointer, uint32_t serial, wl_surface *surface);
    static void overlayPointerMotion(void *data, wl_pointer *pointer, uint32_t time, wl_fixed_t x, wl_fixed_t y);
    static void overlayPointerButton(void *data, wl_pointer *pointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t state);
    static void keyboardKeymap(void *data, wl_keyboard *keyboard, uint32_t format, int32_t fd, uint32_t size);
    static void keyboardEnter(void *data, wl_keyboard *keyboard, uint32_t serial, wl_surface *surface, wl_array *keys);
    static void keyboardLeave(void *data, wl_keyboard *keyboard, uint32_t serial, wl_surface *surface);
    static void keyboardKey(void *data, wl_keyboard *keyboard, uint32_t serial, uint32_t time, uint32_t key, uint32_t state);
    static void keyboardModifiers(void *data, wl_keyboard *keyboard, uint32_t serial, uint32_t depressed, uint32_t latched, uint32_t locked, uint32_t group);
    static void keyboardRepeatInfo(void *data, wl_keyboard *keyboard, int32_t rate, int32_t delay);

    QQuickView *m_view = nullptr;
    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    wl_compositor *m_compositor = nullptr;
    wl_shm *m_shm = nullptr;
    zwlr_layer_shell_v1 *m_layerShell = nullptr;
    uint32_t m_layerShellVersion = 0;
    wl_seat *m_seat = nullptr;
    wl_pointer *m_pointer = nullptr;
    wl_keyboard *m_keyboard = nullptr;
    wl_surface *m_surface = nullptr;
    zwlr_layer_surface_v1 *m_layerSurface = nullptr;
    wl_callback *m_frameCallback = nullptr;
    QSocketNotifier *m_notifier = nullptr;

    QSize m_size;
    bool m_configured = false;
    bool m_mapped = false;
    bool m_dirty = false;
    bool m_grabInFlight = false;
    bool m_framePending = false;
    QSharedPointer<QQuickItemGrabResult> m_grab;
    std::vector<std::unique_ptr<Pool>> m_pools;

    // Overlay surface state (menu + OSD above app windows).
    QQuickView *m_overlayView = nullptr;
    wl_surface *m_overlaySurface = nullptr;
    zwlr_layer_surface_v1 *m_overlayLayerSurface = nullptr;
    wl_callback *m_overlayFrameCallback = nullptr;
    QSize m_overlaySize;
    bool m_overlayConfigured = false;
    bool m_overlayMapped = false;
    bool m_overlayDirty = false;
    bool m_overlayGrabInFlight = false;
    bool m_overlayFramePending = false;
    bool m_pointerOnOverlay = false;
    QSharedPointer<QQuickItemGrabResult> m_overlayGrab;
    std::vector<std::unique_ptr<Pool>> m_overlayPools;

    // Panel TOP-layer surface (exclusive zone reserves space for the panel).
    wl_surface *m_panelSurface = nullptr;
    zwlr_layer_surface_v1 *m_panelLayerSurface = nullptr;
    bool m_panelConfigured = false;

    // Pointer/keyboard state.
    QPointF m_pointerPos;
    Qt::MouseButtons m_buttons = Qt::NoButton;
    Qt::KeyboardModifiers m_modifiers = Qt::NoModifier;
    uint32_t m_enterSerial = 0;
    wl_surface *m_cursorSurface = nullptr;
    wl_buffer *m_cursorBuffer = nullptr;
    xkb_context *m_xkbContext = nullptr;
    xkb_keymap *m_xkbKeymap = nullptr;
    xkb_state *m_xkbState = nullptr;
    int m_repeatRate = 0;
    int m_repeatDelay = 0;
    int m_repeatKeycode = -1;
    QTimer m_repeatTimer;
};

} // namespace mat