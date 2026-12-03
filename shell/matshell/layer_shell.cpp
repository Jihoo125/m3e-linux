#include "layer_shell.hpp"

#include <QCoreApplication>
#include <QDebug>
#include <QEvent>
#include <QGuiApplication>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickView>
#include <QStyleHints>

#include <linux/input.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cstring>

namespace mat {

namespace {

constexpr uint32_t kAnchorAllEdges = ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM
                                   | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT;

Qt::MouseButton evdevToQtButton(uint32_t button)
{
    switch (button) {
    case BTN_LEFT: return Qt::LeftButton;
    case BTN_RIGHT: return Qt::RightButton;
    case BTN_MIDDLE: return Qt::MiddleButton;
    case BTN_SIDE: return Qt::BackButton;
    case BTN_EXTRA: return Qt::ForwardButton;
    default: return Qt::NoButton;
    }
}

} // namespace

bool LayerShell::available()
{
    wl_display *display = wl_display_connect(nullptr);
    if (!display) return false;
    bool found = false;
    wl_registry *registry = wl_display_get_registry(display);
    const wl_registry_listener listener = {
        .global = [](void *data, wl_registry *, uint32_t, const char *interface, uint32_t) {
            if (std::strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0)
                *static_cast<bool *>(data) = true;
        },
        .global_remove = [](void *, wl_registry *, uint32_t) {},
    };
    wl_registry_add_listener(registry, &listener, &found);
    wl_display_roundtrip(display);
    wl_registry_destroy(registry);
    wl_display_disconnect(display);
    return found;
}

LayerShell::LayerShell(QQuickView *view, QObject *parent) : QObject(parent), m_view(view)
{
    m_xkbContext = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    m_repeatTimer.setSingleShot(true);
    connect(&m_repeatTimer, &QTimer::timeout, this, [this]() {
        if (m_repeatKeycode < 0) return;
        if (m_repeatTimer.isSingleShot()) {
            m_repeatTimer.setSingleShot(false);
            m_repeatTimer.start(1000 / qMax(1, m_repeatRate));
        }
        sendKey(QEvent::KeyPress, m_repeatKeycode, 0);
    });
}

LayerShell::~LayerShell()
{
    if (m_frameCallback) wl_callback_destroy(m_frameCallback);
    for (auto &pool : m_pools) {
        for (auto &buffer : pool->buffers) if (buffer.buffer) wl_buffer_destroy(buffer.buffer);
        if (pool->pool) wl_shm_pool_destroy(pool->pool);
        if (pool->mapping) munmap(pool->mapping, pool->size);
    }
    // Overlay surface resources (shares the display/seat with the background).
    if (m_overlayFrameCallback) wl_callback_destroy(m_overlayFrameCallback);
    for (auto &pool : m_overlayPools) {
        for (auto &buffer : pool->buffers) if (buffer.buffer) wl_buffer_destroy(buffer.buffer);
        if (pool->pool) wl_shm_pool_destroy(pool->pool);
        if (pool->mapping) munmap(pool->mapping, pool->size);
    }
    if (m_overlayLayerSurface) zwlr_layer_surface_v1_destroy(m_overlayLayerSurface);
    if (m_overlaySurface) wl_surface_destroy(m_overlaySurface);
    if (m_panelLayerSurface) zwlr_layer_surface_v1_destroy(m_panelLayerSurface);
    if (m_panelSurface) wl_surface_destroy(m_panelSurface);
    if (m_cursorBuffer) wl_buffer_destroy(m_cursorBuffer);
    if (m_cursorSurface) wl_surface_destroy(m_cursorSurface);
    if (m_pointer) wl_pointer_destroy(m_pointer);
    if (m_keyboard) wl_keyboard_destroy(m_keyboard);
    if (m_seat) wl_seat_destroy(m_seat);
    if (m_layerSurface) zwlr_layer_surface_v1_destroy(m_layerSurface);
    if (m_surface) wl_surface_destroy(m_surface);
    if (m_layerShell) zwlr_layer_shell_v1_destroy(m_layerShell);
    if (m_shm) wl_shm_destroy(m_shm);
    if (m_compositor) wl_compositor_destroy(m_compositor);
    if (m_registry) wl_registry_destroy(m_registry);
    if (m_display) wl_display_disconnect(m_display);
    if (m_xkbState) xkb_state_unref(m_xkbState);
    if (m_xkbKeymap) xkb_keymap_unref(m_xkbKeymap);
    if (m_xkbContext) xkb_context_unref(m_xkbContext);
}

bool LayerShell::start()
{
    m_display = wl_display_connect(nullptr);
    if (!m_display) {
        qWarning() << "LayerShell: cannot connect to the Wayland display";
        return false;
    }
    m_registry = wl_display_get_registry(m_display);
    const wl_registry_listener registryListener = {
        .global = registryGlobal,
        .global_remove = registryGlobalRemove,
    };
    wl_registry_add_listener(m_registry, &registryListener, this);
    wl_display_roundtrip(m_display); // bind globals
    if (!m_compositor || !m_shm || !m_layerShell) {
        qWarning() << "LayerShell: compositor lacks wl_compositor/wl_shm/zwlr_layer_shell_v1";
        return false;
    }
    wl_display_roundtrip(m_display); // seat capabilities

    m_surface = wl_compositor_create_surface(m_compositor);
    m_layerSurface = zwlr_layer_shell_v1_get_layer_surface(m_layerShell, m_surface, nullptr,
                                                           ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND, "matshell");
    const zwlr_layer_surface_v1_listener layerListener = {
        .configure = layerConfigure,
        .closed = layerClosed,
    };
    zwlr_layer_surface_v1_add_listener(m_layerSurface, &layerListener, this);
    zwlr_layer_surface_v1_set_size(m_layerSurface, 0, 0); // compositor sizes us to the output
    zwlr_layer_surface_v1_set_anchor(m_layerSurface, kAnchorAllEdges);
    zwlr_layer_surface_v1_set_exclusive_zone(m_layerSurface, 0);
    // ON_DEMAND (layer-shell v4): matcomp focus_layer() gives us the keyboard
    // when mapped or clicked, and hands it back when an application is focused.
    zwlr_layer_surface_v1_set_keyboard_interactivity(m_layerSurface,
        m_layerShellVersion >= 4 ? ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND
                                 : ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
    wl_surface_commit(m_surface);
    wl_display_flush(m_display);

    // A second, OVERLAY-layer surface hosts the desktop context menu and the
    // workspace OSD so they render above application windows (the background
    // shell surface is occluded by apps). It shares this display/seat; its
    // pointer events are translated into the overlay QML view.
    startOverlay();

    // A third, TOP-layer surface hosts the panel with an exclusive zone so
    // application windows are placed below it (not overlapping). The background
    // shell still renders the panel in-scene for the offscreen/dev path; this
    // surface reserves the space in the compositor's output layout.
    startPanel();

    m_view->installEventFilter(this);
    m_notifier = new QSocketNotifier(wl_display_get_fd(m_display), QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &LayerShell::dispatchEvents);
    return true;
}

void LayerShell::dispatchEvents()
{
    if (!m_display) return;
    while (wl_display_prepare_read(m_display) != 0)
        wl_display_dispatch_pending(m_display);
    wl_display_flush(m_display);
    if (wl_display_read_events(m_display) < 0) {
        qWarning() << "LayerShell: Wayland connection read failed";
        m_notifier->setEnabled(false);
        return;
    }
    wl_display_dispatch_pending(m_display);
}

// --- Overlay surface (desktop menu + workspace OSD above app windows) --------

bool LayerShell::startOverlay()
{
    if (!m_display || !m_compositor || !m_shm || !m_layerShell) return false;
    m_overlayView = new QQuickView();
    m_overlayView->setColor(Qt::transparent);
    m_overlayView->setResizeMode(QQuickView::SizeRootObjectToView);
    auto *ctx = m_overlayView->engine()->rootContext();
    // Reuse the main shell's context properties so the overlay can launch apps
    // and post notifications through the same real backends.
    auto *mainCtx = m_view->engine()->rootContext();
    for (const QString &name : {QStringLiteral("applicationModel"), QStringLiteral("notificationServer"),
                                QStringLiteral("themeInterface"), QStringLiteral("workspaces")}) {
        QObject *obj = mainCtx->contextProperty(name).value<QObject *>();
        if (obj) ctx->setContextProperty(name, obj);
    }
    if (qEnvironmentVariableIsSet("QML2_IMPORT_PATH"))
        m_overlayView->engine()->addImportPath(qEnvironmentVariable("QML2_IMPORT_PATH"));
    m_overlayView->setSource(QUrl(QStringLiteral("qrc:/shell/Overlay.qml")));
    if (m_overlayView->status() == QQuickView::Error) {
        qWarning() << "LayerShell: overlay QML failed to load" << m_overlayView->errors();
        delete m_overlayView; m_overlayView = nullptr;
        return false;
    }
    m_overlaySurface = wl_compositor_create_surface(m_compositor);
    m_overlayLayerSurface = zwlr_layer_shell_v1_get_layer_surface(m_layerShell, m_overlaySurface, nullptr,
                                                                  ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY, "matshell-overlay");
    const zwlr_layer_surface_v1_listener layerListener = {
        .configure = overlayConfigure,
        .closed = overlayClosed,
    };
    zwlr_layer_surface_v1_add_listener(m_overlayLayerSurface, &layerListener, this);
    zwlr_layer_surface_v1_set_size(m_overlayLayerSurface, 0, 0);
    zwlr_layer_surface_v1_set_anchor(m_overlayLayerSurface, kAnchorAllEdges);
    zwlr_layer_surface_v1_set_exclusive_zone(m_overlayLayerSurface, 0);
    zwlr_layer_surface_v1_set_keyboard_interactivity(m_overlayLayerSurface,
        m_layerShellVersion >= 4 ? ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_ON_DEMAND
                                 : ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
    wl_surface_commit(m_overlaySurface);
    wl_display_flush(m_display);
    m_overlayView->installEventFilter(this);
    return true;
}

void LayerShell::overlayConfigure(void *data, zwlr_layer_surface_v1 *surface, uint32_t serial, uint32_t width, uint32_t height)
{
    auto *self = static_cast<LayerShell *>(data);
    zwlr_layer_surface_v1_ack_configure(surface, serial);
    const QSize size(static_cast<int>(width), static_cast<int>(height));
    if (size.isEmpty()) return;
    if (self->m_overlayConfigured && size == self->m_overlaySize) return;
    self->m_overlaySize = size;
    self->m_overlayConfigured = true;
    if (self->m_overlayView) self->m_overlayView->resize(size);
    for (auto &pool : self->m_overlayPools) pool->retiring = true;
    if (!self->createOverlayPool(size)) return;
    self->markOverlayDirty();
}

void LayerShell::overlayClosed(void *, zwlr_layer_surface_v1 *)
{
    qWarning() << "LayerShell: compositor closed the overlay surface";
}

LayerShell::Pool *LayerShell::createOverlayPool(const QSize &size)
{
    auto pool = std::make_unique<Pool>();
    const int stride = size.width() * 4;
    pool->size = stride * size.height() * 2;
    const int fd = memfd_create("matshell-overlay", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, pool->size) < 0) {
        if (fd >= 0) ::close(fd);
        return nullptr;
    }
    pool->mapping = static_cast<uchar *>(mmap(nullptr, pool->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    pool->pool = wl_shm_create_pool(m_shm, fd, pool->size);
    ::close(fd);
    if (pool->mapping == MAP_FAILED || !pool->pool) {
        if (pool->mapping != MAP_FAILED) munmap(pool->mapping, pool->size);
        return nullptr;
    }
    const wl_buffer_listener bufferListener = { .release = overlayBufferRelease };
    for (int i = 0; i < 2; ++i) {
        Buffer &buffer = pool->buffers[i];
        buffer.data = pool->mapping + i * stride * size.height();
        buffer.buffer = wl_shm_pool_create_buffer(pool->pool, i * stride * size.height(),
                                                  size.width(), size.height(), stride, WL_SHM_FORMAT_ARGB8888);
        wl_buffer_add_listener(buffer.buffer, &bufferListener, this);
    }
    Pool *raw = pool.get();
    m_overlayPools.push_back(std::move(pool));
    return raw;
}

void LayerShell::releaseOverlayPoolIfDone(Pool &pool)
{
    if (!pool.retiring || pool.buffers[0].busy || pool.buffers[1].busy) return;
    for (auto &buffer : pool.buffers) if (buffer.buffer) wl_buffer_destroy(buffer.buffer);
    if (pool.pool) wl_shm_pool_destroy(pool.pool);
    if (pool.mapping) munmap(pool.mapping, pool.size);
    std::erase_if(m_overlayPools, [&pool](const auto &item) { return item.get() == &pool; });
}

void LayerShell::markOverlayDirty()
{
    m_overlayDirty = true;
    maybeRenderOverlay();
}

void LayerShell::maybeRenderOverlay()
{
    if (!m_overlayConfigured || !m_overlayDirty || m_overlayGrabInFlight || m_overlayFramePending) return;
    if (!m_overlayView || !m_overlayView->rootObject()) return;
    m_overlayDirty = false;
    m_overlayGrabInFlight = true;
    m_overlayGrab = m_overlayView->rootObject()->grabToImage();
    if (!m_overlayGrab) { m_overlayGrabInFlight = false; return; }
    connect(m_overlayGrab.data(), &QQuickItemGrabResult::ready, this, [this]() {
        m_overlayGrabInFlight = false;
        if (m_overlayGrab) renderOverlayGrabbed(m_overlayGrab->image());
        m_overlayGrab.clear();
    });
}

void LayerShell::renderOverlayGrabbed(const QImage &image)
{
    if (image.isNull() || m_overlayPools.empty()) { markOverlayDirty(); return; }
    Pool &pool = *m_overlayPools.back();
    Buffer *free = nullptr;
    for (auto &buffer : pool.buffers) if (!buffer.busy) { free = &buffer; break; }
    if (!free) { markOverlayDirty(); return; }
    const QImage frame = image.format() == QImage::Format_ARGB32_Premultiplied
        ? image : image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const int stride = m_overlaySize.width() * 4;
    const int rows = qMin(frame.height(), m_overlaySize.height());
    const int bytes = qMin(frame.width(), m_overlaySize.width()) * 4;
    for (int y = 0; y < rows; ++y)
        std::memcpy(free->data + y * stride, frame.constScanLine(y), bytes);
    commitOverlayFrame(*free);
}

void LayerShell::commitOverlayFrame(Buffer &buffer)
{
    wl_surface_attach(m_overlaySurface, buffer.buffer, 0, 0);
    wl_surface_damage_buffer(m_overlaySurface, 0, 0, m_overlaySize.width(), m_overlaySize.height());
    if (!m_overlayFramePending) {
        m_overlayFrameCallback = wl_surface_frame(m_overlaySurface);
        const wl_callback_listener frameListener = { .done = overlayFrameDone };
        wl_callback_add_listener(m_overlayFrameCallback, &frameListener, this);
        m_overlayFramePending = true;
    }
    wl_surface_commit(m_overlaySurface);
    wl_display_flush(m_display);
    buffer.busy = true;
    if (!m_overlayMapped) {
        m_overlayMapped = true;
        qInfo() << "Shell overlay surface mapped geometry:" << m_overlaySize;
    }
}

void LayerShell::overlayFrameDone(void *data, wl_callback *callback, uint32_t)
{
    auto *self = static_cast<LayerShell *>(data);
    wl_callback_destroy(callback);
    self->m_overlayFrameCallback = nullptr;
    self->m_overlayFramePending = false;
    self->maybeRenderOverlay();
}

void LayerShell::overlayBufferRelease(void *data, wl_buffer *buffer)
{
    auto *self = static_cast<LayerShell *>(data);
    for (auto &pool : self->m_overlayPools) {
        for (auto &item : pool->buffers) {
            if (item.buffer == buffer) {
                item.busy = false;
                self->releaseOverlayPoolIfDone(*pool);
                self->maybeRenderOverlay();
                return;
            }
        }
    }
}

void LayerShell::sendOverlayMouse(QEvent::Type type, const QPointF &pos, Qt::MouseButton button, ulong timestamp)
{
    if (!m_overlayView) return;
    QMouseEvent event(type, pos, pos, button, m_buttons, m_modifiers);
    event.setTimestamp(timestamp);
    QCoreApplication::sendEvent(m_overlayView, &event);
}

void LayerShell::openDesktopMenu(int x, int y)
{
    if (!m_overlayView || !m_overlayView->rootObject()) return;
    QObject *menu = m_overlayView->rootObject()->findChild<QObject *>(QStringLiteral("desktopMenu"));
    if (menu) QMetaObject::invokeMethod(menu, "openAt", Q_ARG(QVariant, x), Q_ARG(QVariant, y));
    markOverlayDirty();
}

void LayerShell::closeDesktopMenu()
{
    if (!m_overlayView || !m_overlayView->rootObject()) return;
    QObject *menu = m_overlayView->rootObject()->findChild<QObject *>(QStringLiteral("desktopMenu"));
    if (menu) QMetaObject::invokeMethod(menu, "close");
    markOverlayDirty();
}

void LayerShell::showWorkspaceOsd(int workspace)
{
    if (!m_overlayView || !m_overlayView->rootObject()) return;
    QObject *osd = m_overlayView->rootObject()->findChild<QObject *>(QStringLiteral("workspaceOsd"));
    if (osd) QMetaObject::invokeMethod(osd, "show", Q_ARG(QVariant, workspace));
    markOverlayDirty();
}

void LayerShell::showVolumeOsd(int percent, bool muted)
{
    if (!m_overlayView || !m_overlayView->rootObject()) return;
    QObject *osd = m_overlayView->rootObject()->findChild<QObject *>(QStringLiteral("volumeOsd"));
    if (osd) QMetaObject::invokeMethod(osd, "show", Q_ARG(QVariant, percent), Q_ARG(QVariant, muted));
    markOverlayDirty();
}

void LayerShell::showBrightnessOsd(int percent)
{
    if (!m_overlayView || !m_overlayView->rootObject()) return;
    QObject *osd = m_overlayView->rootObject()->findChild<QObject *>(QStringLiteral("brightnessOsd"));
    if (osd) QMetaObject::invokeMethod(osd, "show", Q_ARG(QVariant, percent));
    markOverlayDirty();
}

// --- Panel TOP-layer surface (exclusive zone) --------------------------------

bool LayerShell::startPanel()
{
    if (!m_display || !m_compositor || !m_layerShell) return false;
    m_panelSurface = wl_compositor_create_surface(m_compositor);
    m_panelLayerSurface = zwlr_layer_shell_v1_get_layer_surface(m_layerShell, m_panelSurface, nullptr,
                                                                ZWLR_LAYER_SHELL_V1_LAYER_TOP, "matshell-panel");
    const zwlr_layer_surface_v1_listener listener = { .configure = panelConfigure, .closed = panelClosed };
    zwlr_layer_surface_v1_add_listener(m_panelLayerSurface, &listener, this);
    // Anchor top+left+right, height 56, exclusive zone 56: the compositor reserves
    // this space so application windows are placed below the panel.
    zwlr_layer_surface_v1_set_size(m_panelLayerSurface, 0, 56);
    zwlr_layer_surface_v1_set_anchor(m_panelLayerSurface,
        ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    zwlr_layer_surface_v1_set_exclusive_zone(m_panelLayerSurface, 56);
    zwlr_layer_surface_v1_set_keyboard_interactivity(m_panelLayerSurface,
        ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
    // Commit a transparent 1x1 buffer so the surface maps and the exclusive zone
    // takes effect. The actual panel pixels are rendered by the background shell.
    const int fd = memfd_create("matshell-panel", MFD_CLOEXEC);
    if (fd >= 0) {
        ftruncate(fd, 4);
        auto *data = static_cast<uchar *>(mmap(nullptr, 4, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
        if (data != MAP_FAILED) {
            data[0] = data[1] = data[2] = data[3] = 0; // transparent
            wl_shm_pool *pool = wl_shm_create_pool(m_shm, fd, 4);
            wl_buffer *buf = wl_shm_pool_create_buffer(pool, 0, 1, 1, 4, WL_SHM_FORMAT_ARGB8888);
            wl_surface_attach(m_panelSurface, buf, 0, 0);
            wl_surface_damage_buffer(m_panelSurface, 0, 0, 1, 1);
            wl_surface_commit(m_panelSurface);
            wl_display_flush(m_display);
            wl_buffer_destroy(buf);
            wl_shm_pool_destroy(pool);
            munmap(data, 4);
        }
        ::close(fd);
    }
    return true;
}

void LayerShell::panelConfigure(void *data, zwlr_layer_surface_v1 *surface, uint32_t serial, uint32_t, uint32_t)
{
    zwlr_layer_surface_v1_ack_configure(surface, serial);
    static_cast<LayerShell *>(data)->m_panelConfigured = true;
}

void LayerShell::panelClosed(void *, zwlr_layer_surface_v1 *) {}

void LayerShell::overlayPointerEnter(void *data, wl_pointer *, uint32_t serial, wl_surface *, wl_fixed_t x, wl_fixed_t y)
{
    auto *self = static_cast<LayerShell *>(data);
    self->m_enterSerial = serial;
    self->m_pointerPos = QPointF(wl_fixed_to_double(x), wl_fixed_to_double(y));
    self->setCursor(serial);
    if (self->m_overlayView) {
        QEnterEvent event(self->m_pointerPos, self->m_pointerPos, self->m_pointerPos);
        QCoreApplication::sendEvent(self->m_overlayView, &event);
    }
}

void LayerShell::overlayPointerLeave(void *data, wl_pointer *, uint32_t, wl_surface *)
{
    auto *self = static_cast<LayerShell *>(data);
    self->m_buttons = Qt::NoButton;
    if (self->m_overlayView) {
        QEvent event(QEvent::Leave);
        QCoreApplication::sendEvent(self->m_overlayView, &event);
    }
}

void LayerShell::overlayPointerMotion(void *data, wl_pointer *, uint32_t time, wl_fixed_t x, wl_fixed_t y)
{
    auto *self = static_cast<LayerShell *>(data);
    self->m_pointerPos = QPointF(wl_fixed_to_double(x), wl_fixed_to_double(y));
    self->sendOverlayMouse(QEvent::MouseMove, self->m_pointerPos, Qt::NoButton, time);
}

void LayerShell::overlayPointerButton(void *data, wl_pointer *, uint32_t, uint32_t time, uint32_t button, uint32_t state)
{
    auto *self = static_cast<LayerShell *>(data);
    const Qt::MouseButton qtButton = evdevToQtButton(button);
    if (qtButton == Qt::NoButton) return;
    const bool pressed = state == WL_POINTER_BUTTON_STATE_PRESSED;
    if (pressed) {
        self->m_buttons |= qtButton;
        self->sendOverlayMouse(QEvent::MouseButtonPress, self->m_pointerPos, qtButton, time);
        return;
    }
    self->m_buttons &= ~qtButton;
    self->sendOverlayMouse(QEvent::MouseButtonRelease, self->m_pointerPos, qtButton, time);
}

bool LayerShell::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_view && event->type() == QEvent::UpdateRequest) {
        // We drive all rendering through grabToImage(); consuming the request
        // keeps the offscreen window from rendering a second, unused frame.
        markDirty();
        return true;
    }
    if (m_overlayView && watched == m_overlayView && event->type() == QEvent::UpdateRequest) {
        markOverlayDirty();
        return true;
    }
    return QObject::eventFilter(watched, event);
}

void LayerShell::markDirty()
{
    m_dirty = true;
    maybeRender();
}

void LayerShell::maybeRender()
{
    if (!m_configured || !m_dirty || m_grabInFlight || m_framePending) return;
    if (!m_view->rootObject()) return;
    m_dirty = false;
    m_grabInFlight = true;
    m_grab = m_view->rootObject()->grabToImage();
    if (!m_grab) {
        m_grabInFlight = false;
        return;
    }
    connect(m_grab.data(), &QQuickItemGrabResult::ready, this, [this]() {
        m_grabInFlight = false;
        if (m_grab) renderGrabbed(m_grab->image());
        m_grab.clear();
    });
}

LayerShell::Pool *LayerShell::createPool(const QSize &size)
{
    auto pool = std::make_unique<Pool>();
    const int stride = size.width() * 4;
    pool->size = stride * size.height() * 2;
    const int fd = memfd_create("matshell-layer", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, pool->size) < 0) {
        qWarning() << "LayerShell: cannot allocate shm buffers";
        if (fd >= 0) ::close(fd);
        return nullptr;
    }
    pool->mapping = static_cast<uchar *>(mmap(nullptr, pool->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    pool->pool = wl_shm_create_pool(m_shm, fd, pool->size);
    ::close(fd); // the pool owns the descriptor now
    if (pool->mapping == MAP_FAILED || !pool->pool) {
        qWarning() << "LayerShell: shm pool creation failed";
        if (pool->mapping != MAP_FAILED) munmap(pool->mapping, pool->size);
        return nullptr;
    }
    const wl_buffer_listener bufferListener = { .release = bufferRelease };
    for (int i = 0; i < 2; ++i) {
        Buffer &buffer = pool->buffers[i];
        buffer.data = pool->mapping + i * stride * size.height();
        buffer.buffer = wl_shm_pool_create_buffer(pool->pool, i * stride * size.height(),
                                                  size.width(), size.height(), stride, WL_SHM_FORMAT_ARGB8888);
        wl_buffer_add_listener(buffer.buffer, &bufferListener, this);
    }
    Pool *raw = pool.get();
    m_pools.push_back(std::move(pool));
    return raw;
}

void LayerShell::releasePoolIfDone(Pool &pool)
{
    if (!pool.retiring || pool.buffers[0].busy || pool.buffers[1].busy) return;
    for (auto &buffer : pool.buffers) if (buffer.buffer) wl_buffer_destroy(buffer.buffer);
    if (pool.pool) wl_shm_pool_destroy(pool.pool);
    if (pool.mapping) munmap(pool.mapping, pool.size);
    std::erase_if(m_pools, [&pool](const auto &item) { return item.get() == &pool; });
}

void LayerShell::renderGrabbed(const QImage &image)
{
    if (image.isNull() || m_pools.empty()) {
        markDirty();
        return;
    }
    Pool &pool = *m_pools.back();
    Buffer *free = nullptr;
    for (auto &buffer : pool.buffers) if (!buffer.busy) { free = &buffer; break; }
    if (!free) {
        // Both buffers still owned by the compositor; retry on release.
        markDirty();
        return;
    }
    const QImage frame = image.format() == QImage::Format_ARGB32_Premultiplied
        ? image : image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const int stride = m_size.width() * 4;
    const int rows = qMin(frame.height(), m_size.height());
    const int bytes = qMin(frame.width(), m_size.width()) * 4;
    for (int y = 0; y < rows; ++y)
        std::memcpy(free->data + y * stride, frame.constScanLine(y), bytes);
    commitFrame(*free);
}

void LayerShell::commitFrame(Buffer &buffer)
{
    wl_surface_attach(m_surface, buffer.buffer, 0, 0);
    wl_surface_damage_buffer(m_surface, 0, 0, m_size.width(), m_size.height());
    if (!m_framePending) {
        m_frameCallback = wl_surface_frame(m_surface);
        const wl_callback_listener frameListener = { .done = frameDone };
        wl_callback_add_listener(m_frameCallback, &frameListener, this);
        m_framePending = true;
    }
    wl_surface_commit(m_surface);
    wl_display_flush(m_display);
    buffer.busy = true;
    if (!m_mapped) {
        m_mapped = true;
        qInfo() << "Shell layer surface mapped geometry:" << m_size;
        emit mappedChanged();
    }
}

void LayerShell::createCursor()
{
    // A simple arrow cursor; matcomp renders it through wlr_cursor_set_surface.
    QImage image(24, 24, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPolygonF arrow({QPointF(2, 2), QPointF(2, 19), QPointF(7, 14), QPointF(10, 21),
                           QPointF(13, 20), QPointF(10, 13), QPointF(17, 13)});
    painter.setPen(QPen(Qt::black, 1.5));
    painter.setBrush(Qt::white);
    painter.drawPolygon(arrow);
    painter.end();
    const int size = 24 * 24 * 4;
    const int fd = memfd_create("matshell-cursor", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, size) < 0) { if (fd >= 0) ::close(fd); return; }
    auto *data = static_cast<uchar *>(mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    if (data == MAP_FAILED) { ::close(fd); return; }
    std::memcpy(data, image.constBits(), size);
    wl_shm_pool *pool = wl_shm_create_pool(m_shm, fd, size);
    ::close(fd);
    m_cursorBuffer = wl_shm_pool_create_buffer(pool, 0, 24, 24, 24 * 4, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    munmap(data, size);
    m_cursorSurface = wl_compositor_create_surface(m_compositor);
    wl_surface_attach(m_cursorSurface, m_cursorBuffer, 0, 0);
    wl_surface_damage_buffer(m_cursorSurface, 0, 0, 24, 24);
    wl_surface_commit(m_cursorSurface);
}

void LayerShell::setCursor(uint32_t serial)
{
    if (!m_pointer) return;
    if (!m_cursorSurface) createCursor();
    if (m_cursorSurface)
        wl_pointer_set_cursor(m_pointer, serial, m_cursorSurface, 2, 2);
}

void LayerShell::sendMouse(QEvent::Type type, const QPointF &pos, Qt::MouseButton button, ulong timestamp)
{
    QMouseEvent event(type, pos, pos, button, m_buttons, m_modifiers);
    event.setTimestamp(timestamp);
    QCoreApplication::sendEvent(m_view, &event);
}

void LayerShell::updateModifiers()
{
    if (!m_xkbState) return;
    Qt::KeyboardModifiers modifiers = Qt::NoModifier;
    if (xkb_state_mod_name_is_active(m_xkbState, XKB_MOD_NAME_SHIFT, XKB_STATE_MODS_EFFECTIVE))
        modifiers |= Qt::ShiftModifier;
    if (xkb_state_mod_name_is_active(m_xkbState, XKB_MOD_NAME_CTRL, XKB_STATE_MODS_EFFECTIVE))
        modifiers |= Qt::ControlModifier;
    if (xkb_state_mod_name_is_active(m_xkbState, XKB_MOD_NAME_ALT, XKB_STATE_MODS_EFFECTIVE))
        modifiers |= Qt::AltModifier;
    if (xkb_state_mod_name_is_active(m_xkbState, XKB_MOD_NAME_LOGO, XKB_STATE_MODS_EFFECTIVE))
        modifiers |= Qt::MetaModifier;
    m_modifiers = modifiers;
}

void LayerShell::stopRepeat()
{
    m_repeatTimer.stop();
    m_repeatTimer.setSingleShot(true);
    m_repeatKeycode = -1;
}

void LayerShell::sendKey(QEvent::Type type, int keycode, ulong timestamp)
{
    if (!m_xkbState) return;
    const xkb_keysym_t sym = xkb_state_key_get_one_sym(m_xkbState, keycode + 8);
    char text[32] = {};
    if (type == QEvent::KeyPress)
        xkb_state_key_get_utf8(m_xkbState, keycode + 8, text, sizeof(text));
    QKeyEvent event(type, keysymToQtKey(sym), m_modifiers, QString::fromUtf8(text));
    event.setTimestamp(timestamp);
    QCoreApplication::sendEvent(m_view, &event);
}

Qt::Key LayerShell::keysymToQtKey(quint32 keysym)
{
    // Printable ASCII keysyms share their code point with Qt::Key.
    if (keysym >= 0x20 && keysym <= 0x7e)
        return static_cast<Qt::Key>(keysym);
    switch (keysym) {
    case XKB_KEY_BackSpace: return Qt::Key_Backspace;
    case XKB_KEY_Tab: case XKB_KEY_ISO_Left_Tab: return Qt::Key_Tab;
    case XKB_KEY_Return: case XKB_KEY_KP_Enter: return Qt::Key_Return;
    case XKB_KEY_Escape: return Qt::Key_Escape;
    case XKB_KEY_Delete: case XKB_KEY_KP_Delete: return Qt::Key_Delete;
    case XKB_KEY_Insert: case XKB_KEY_KP_Insert: return Qt::Key_Insert;
    case XKB_KEY_Home: case XKB_KEY_KP_Home: return Qt::Key_Home;
    case XKB_KEY_End: case XKB_KEY_KP_End: return Qt::Key_End;
    case XKB_KEY_Page_Up: case XKB_KEY_KP_Page_Up: return Qt::Key_PageUp;
    case XKB_KEY_Page_Down: case XKB_KEY_KP_Page_Down: return Qt::Key_PageDown;
    case XKB_KEY_Left: case XKB_KEY_KP_Left: return Qt::Key_Left;
    case XKB_KEY_Right: case XKB_KEY_KP_Right: return Qt::Key_Right;
    case XKB_KEY_Up: case XKB_KEY_KP_Up: return Qt::Key_Up;
    case XKB_KEY_Down: case XKB_KEY_KP_Down: return Qt::Key_Down;
    case XKB_KEY_Shift_L: case XKB_KEY_Shift_R: return Qt::Key_Shift;
    case XKB_KEY_Control_L: case XKB_KEY_Control_R: return Qt::Key_Control;
    case XKB_KEY_Alt_L: case XKB_KEY_Alt_R: return Qt::Key_Alt;
    case XKB_KEY_Meta_L: case XKB_KEY_Meta_R: case XKB_KEY_Super_L: case XKB_KEY_Super_R: return Qt::Key_Meta;
    case XKB_KEY_Caps_Lock: return Qt::Key_CapsLock;
    case XKB_KEY_Num_Lock: return Qt::Key_NumLock;
    case XKB_KEY_F1: return Qt::Key_F1;
    case XKB_KEY_F2: return Qt::Key_F2;
    case XKB_KEY_F3: return Qt::Key_F3;
    case XKB_KEY_F4: return Qt::Key_F4;
    case XKB_KEY_F5: return Qt::Key_F5;
    case XKB_KEY_F6: return Qt::Key_F6;
    case XKB_KEY_F7: return Qt::Key_F7;
    case XKB_KEY_F8: return Qt::Key_F8;
    case XKB_KEY_F9: return Qt::Key_F9;
    case XKB_KEY_F10: return Qt::Key_F10;
    case XKB_KEY_F11: return Qt::Key_F11;
    case XKB_KEY_F12: return Qt::Key_F12;
    default: return Qt::Key_unknown;
    }
}

// --- Wayland listeners -----------------------------------------------------

void LayerShell::registryGlobal(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version)
{
    auto *self = static_cast<LayerShell *>(data);
    if (std::strcmp(interface, wl_compositor_interface.name) == 0) {
        self->m_compositor = static_cast<wl_compositor *>(wl_registry_bind(registry, name, &wl_compositor_interface, qMin(version, 4u)));
    } else if (std::strcmp(interface, wl_shm_interface.name) == 0) {
        self->m_shm = static_cast<wl_shm *>(wl_registry_bind(registry, name, &wl_shm_interface, 1));
    } else if (std::strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0) {
        self->m_layerShellVersion = qMin(version, 4u);
        self->m_layerShell = static_cast<zwlr_layer_shell_v1 *>(wl_registry_bind(registry, name, &zwlr_layer_shell_v1_interface, self->m_layerShellVersion));
    } else if (std::strcmp(interface, wl_seat_interface.name) == 0) {
        self->m_seat = static_cast<wl_seat *>(wl_registry_bind(registry, name, &wl_seat_interface, qMin(version, 5u)));
        const wl_seat_listener seatListener = { .capabilities = seatCapabilities, .name = seatName };
        wl_seat_add_listener(self->m_seat, &seatListener, self);
    }
}

void LayerShell::registryGlobalRemove(void *, wl_registry *, uint32_t) {}

void LayerShell::seatCapabilities(void *data, wl_seat *seat, uint32_t capabilities)
{
    auto *self = static_cast<LayerShell *>(data);
    if ((capabilities & WL_SEAT_CAPABILITY_POINTER) && !self->m_pointer) {
        self->m_pointer = wl_seat_get_pointer(seat);
        const wl_pointer_listener pointerListener = {
            .enter = pointerEnter,
            .leave = pointerLeave,
            .motion = pointerMotion,
            .button = pointerButton,
            .axis = pointerAxis,
        };
        wl_pointer_add_listener(self->m_pointer, &pointerListener, self);
    }
    if ((capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && !self->m_keyboard) {
        self->m_keyboard = wl_seat_get_keyboard(seat);
        const wl_keyboard_listener keyboardListener = {
            .keymap = keyboardKeymap,
            .enter = keyboardEnter,
            .leave = keyboardLeave,
            .key = keyboardKey,
            .modifiers = keyboardModifiers,
            .repeat_info = keyboardRepeatInfo,
        };
        wl_keyboard_add_listener(self->m_keyboard, &keyboardListener, self);
    }
}

void LayerShell::seatName(void *, wl_seat *, const char *) {}

void LayerShell::layerConfigure(void *data, zwlr_layer_surface_v1 *surface, uint32_t serial, uint32_t width, uint32_t height)
{
    auto *self = static_cast<LayerShell *>(data);
    zwlr_layer_surface_v1_ack_configure(surface, serial);
    const QSize size(static_cast<int>(width), static_cast<int>(height));
    if (size.isEmpty()) return;
    if (self->m_configured && size == self->m_size) return;
    self->m_size = size;
    self->m_configured = true;
    self->m_view->resize(size);
    for (auto &pool : self->m_pools) pool->retiring = true;
    if (!self->createPool(size)) return;
    emit self->configured(size);
    self->markDirty();
}

void LayerShell::layerClosed(void *, zwlr_layer_surface_v1 *)
{
    qWarning() << "LayerShell: compositor closed the shell layer surface";
}

void LayerShell::frameDone(void *data, wl_callback *callback, uint32_t)
{
    auto *self = static_cast<LayerShell *>(data);
    wl_callback_destroy(callback);
    self->m_frameCallback = nullptr;
    self->m_framePending = false;
    self->maybeRender();
}

void LayerShell::bufferRelease(void *data, wl_buffer *buffer)
{
    auto *self = static_cast<LayerShell *>(data);
    for (auto &pool : self->m_pools) {
        for (auto &item : pool->buffers) {
            if (item.buffer == buffer) {
                item.busy = false;
                self->releasePoolIfDone(*pool);
                self->maybeRender();
                return;
            }
        }
    }
}

void LayerShell::pointerEnter(void *data, wl_pointer *, uint32_t serial, wl_surface *surface, wl_fixed_t x, wl_fixed_t y)
{
    auto *self = static_cast<LayerShell *>(data);
    self->m_enterSerial = serial;
    self->m_pointerPos = QPointF(wl_fixed_to_double(x), wl_fixed_to_double(y));
    self->m_pointerOnOverlay = (surface == self->m_overlaySurface);
    self->setCursor(serial);
    QQuickView *target = self->m_pointerOnOverlay ? self->m_overlayView : self->m_view;
    if (target) {
        QEnterEvent event(self->m_pointerPos, self->m_pointerPos, self->m_pointerPos);
        QCoreApplication::sendEvent(target, &event);
    }
}

void LayerShell::pointerLeave(void *data, wl_pointer *, uint32_t, wl_surface *surface)
{
    auto *self = static_cast<LayerShell *>(data);
    self->m_buttons = Qt::NoButton;
    QQuickView *target = (surface == self->m_overlaySurface) ? self->m_overlayView : self->m_view;
    if (target) {
        QEvent event(QEvent::Leave);
        QCoreApplication::sendEvent(target, &event);
    }
}

void LayerShell::pointerMotion(void *data, wl_pointer *, uint32_t time, wl_fixed_t x, wl_fixed_t y)
{
    auto *self = static_cast<LayerShell *>(data);
    self->m_pointerPos = QPointF(wl_fixed_to_double(x), wl_fixed_to_double(y));
    if (self->m_pointerOnOverlay)
        self->sendOverlayMouse(QEvent::MouseMove, self->m_pointerPos, Qt::NoButton, time);
    else
        self->sendMouse(QEvent::MouseMove, self->m_pointerPos, Qt::NoButton, time);
}

void LayerShell::pointerButton(void *data, wl_pointer *, uint32_t, uint32_t time, uint32_t button, uint32_t state)
{
    auto *self = static_cast<LayerShell *>(data);
    const Qt::MouseButton qtButton = evdevToQtButton(button);
    if (qtButton == Qt::NoButton) return;
    const bool pressed = state == WL_POINTER_BUTTON_STATE_PRESSED;
    if (self->m_pointerOnOverlay) {
        // The overlay hosts the menu/OSD; no double-click synthesis needed there.
        if (pressed) self->m_buttons |= qtButton;
        else self->m_buttons &= ~qtButton;
        self->sendOverlayMouse(pressed ? QEvent::MouseButtonPress : QEvent::MouseButtonRelease,
                               self->m_pointerPos, qtButton, time);
        return;
    }
    if (pressed) {
        // Two presses of the same button close together and close in space are
        // a double click: deliver press/release then the native DblClick that
        // QQuickMouseArea requires to emit doubleClicked.
        const bool dbl = qtButton == self->m_lastPressButton
            && time - self->m_lastPressTime <= static_cast<uint32_t>(QGuiApplication::styleHints()->mouseDoubleClickInterval())
            && (self->m_pointerPos - self->m_lastPressPos).manhattanLength() <= 10.0;
        self->m_lastPressTime = time;
        self->m_lastPressButton = qtButton;
        self->m_lastPressPos = self->m_pointerPos;
        self->m_buttons |= qtButton;
        self->sendMouse(QEvent::MouseButtonPress, self->m_pointerPos, qtButton, time);
        if (dbl) {
            self->m_buttons &= ~qtButton;
            self->sendMouse(QEvent::MouseButtonRelease, self->m_pointerPos, qtButton, time);
            self->m_buttons |= qtButton;
            self->sendMouse(QEvent::MouseButtonDblClick, self->m_pointerPos, qtButton, time);
        }
        return;
    }
    self->m_buttons &= ~qtButton;
    self->sendMouse(QEvent::MouseButtonRelease, self->m_pointerPos, qtButton, time);
}

void LayerShell::pointerAxis(void *data, wl_pointer *, uint32_t time, uint32_t axis, wl_fixed_t value)
{
    auto *self = static_cast<LayerShell *>(data);
    // wlroots reports 10 units per wheel detent; Qt expects 120 per detent.
    const int delta = -qRound(wl_fixed_to_double(value) * 12.0);
    const QPoint angleDelta(axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? 0 : delta,
                            axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? delta : 0);
    QWheelEvent event(self->m_pointerPos, self->m_pointerPos, QPoint(0, 0), angleDelta,
                      self->m_buttons, self->m_modifiers, Qt::NoScrollPhase, false);
    event.setTimestamp(time);
    QCoreApplication::sendEvent(self->m_view, &event);
}

void LayerShell::keyboardKeymap(void *data, wl_keyboard *, uint32_t format, int32_t fd, uint32_t size)
{
    auto *self = static_cast<LayerShell *>(data);
    if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1) { ::close(fd); return; }
    auto *mapping = static_cast<char *>(mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0));
    ::close(fd);
    if (mapping == MAP_FAILED) return;
    if (self->m_xkbState) { xkb_state_unref(self->m_xkbState); self->m_xkbState = nullptr; }
    if (self->m_xkbKeymap) { xkb_keymap_unref(self->m_xkbKeymap); self->m_xkbKeymap = nullptr; }
    self->m_xkbKeymap = xkb_keymap_new_from_string(self->m_xkbContext, mapping, XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
    munmap(mapping, size);
    if (self->m_xkbKeymap)
        self->m_xkbState = xkb_state_new(self->m_xkbKeymap);
}

void LayerShell::keyboardEnter(void *data, wl_keyboard *, uint32_t, wl_surface *, wl_array *)
{
    auto *self = static_cast<LayerShell *>(data);
    QFocusEvent event(QEvent::FocusIn, Qt::OtherFocusReason);
    QCoreApplication::sendEvent(self->m_view, &event);
    self->markDirty();
}

void LayerShell::keyboardLeave(void *data, wl_keyboard *, uint32_t, wl_surface *)
{
    auto *self = static_cast<LayerShell *>(data);
    self->stopRepeat();
    QFocusEvent event(QEvent::FocusOut, Qt::OtherFocusReason);
    QCoreApplication::sendEvent(self->m_view, &event);
}

void LayerShell::keyboardKey(void *data, wl_keyboard *, uint32_t, uint32_t time, uint32_t key, uint32_t state)
{
    auto *self = static_cast<LayerShell *>(data);
    if (!self->m_xkbState) return;
    const bool pressed = state == WL_KEYBOARD_KEY_STATE_PRESSED;
    xkb_state_update_key(self->m_xkbState, key + 8, pressed ? XKB_KEY_DOWN : XKB_KEY_UP);
    self->updateModifiers();
    self->sendKey(pressed ? QEvent::KeyPress : QEvent::KeyRelease, static_cast<int>(key), time);
    if (pressed) {
        self->stopRepeat();
        if (self->m_repeatRate > 0) {
            self->m_repeatKeycode = static_cast<int>(key);
            self->m_repeatTimer.start(self->m_repeatDelay);
        }
    } else if (self->m_repeatKeycode == static_cast<int>(key)) {
        self->stopRepeat();
    }
}

void LayerShell::keyboardModifiers(void *data, wl_keyboard *, uint32_t, uint32_t depressed, uint32_t latched, uint32_t locked, uint32_t group)
{
    auto *self = static_cast<LayerShell *>(data);
    if (!self->m_xkbState) return;
    xkb_state_update_mask(self->m_xkbState, depressed, latched, locked, 0, 0, group);
    self->updateModifiers();
}

void LayerShell::keyboardRepeatInfo(void *data, wl_keyboard *, int32_t rate, int32_t delay)
{
    auto *self = static_cast<LayerShell *>(data);
    self->m_repeatRate = rate;
    self->m_repeatDelay = delay;
}

} // namespace mat