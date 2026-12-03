// Desktop interaction smoke test: loads the real Main.qml with the real shell
// backends and drives it with genuine QMouseEvents (QTest -> QWindowSystemInterface
// -> QML MouseArea/Menu). Launch entries are verified end-to-end with stub
// executables on PATH that record their invocation; nothing in the shell itself
// is mocked. Runs on the offscreen QPA with the software scene graph.
#include <QtTest>
#include <functional>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickView>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QTemporaryDir>
#include <QTimer>

#include "application_model.hpp"
#include "notification_server.hpp"
#include "theme_controller.hpp"
#include "device_backend.hpp"
#include "power_backend.hpp"
#include "workspace_client.hpp"

namespace {

bool writeStub(const QString &path, const QByteArray &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    file.write(content);
    file.close();
    return file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
                               QFileDevice::ReadGroup | QFileDevice::ExeGroup |
                               QFileDevice::ReadOther | QFileDevice::ExeOther);
}

const QByteArray terminalStub =
    "#!/bin/sh\n"
    "printf 'launched\\n' > \"${MAT_TEST_TERMINAL_MARKER:?}\"\n";

const QByteArray workspaceStub =
    "#!/bin/sh\n"
    "state=\"${MAT_TEST_WS_STATE:?}\"\n"
    "log=\"${MAT_TEST_WS_LOG:?}\"\n"
    "printf '%s\\n' \"$*\" >> \"$log\"\n"
    "cur=$(cat \"$state\" 2>/dev/null || printf 1)\n"
    "case \"$1\" in\n"
    "  status) printf 'ok current=%s count=4\\n' \"$cur\" ;;\n"
    "  workspace) printf '%s' \"$2\" > \"$state\"; printf 'ok workspace=%s\\n' \"$2\" ;;\n"
    "  next) cur=$(( (cur + 1) % 4 )); printf '%s' \"$cur\" > \"$state\"; printf 'ok workspace=%s\\n' \"$cur\" ;;\n"
    "  prev) cur=$(( (cur + 3) % 4 )); printf '%s' \"$cur\" > \"$state\"; printf 'ok workspace=%s\\n' \"$cur\" ;;\n"
    "  *) echo 'err unknown command'; exit 1 ;;\n"
    "esac\n";

} // namespace

class DesktopSmokeTest : public QObject {
    Q_OBJECT
public:
    DesktopSmokeTest()
    {
        // Stub binaries + isolated XDG data dirs make launchByName() resolve
        // purely through PATH, which is exactly the contract under test.
        m_stubs = std::make_unique<QTemporaryDir>();
        const QString stubDir = m_stubs->path();
        writeStub(stubDir + QStringLiteral("/matterminal"), terminalStub);
        writeStub(stubDir + QStringLiteral("/matcompctl"), workspaceStub);
        QFile state(stubDir + QStringLiteral("/ws-state"));
        state.open(QIODevice::WriteOnly);
        state.write("1");
        state.close();
        qputenv("PATH", stubDir.toUtf8() + ":" + qgetenv("PATH"));
        qputenv("MAT_TEST_TERMINAL_MARKER", (stubDir + QStringLiteral("/terminal-marker")).toUtf8());
        qputenv("MAT_TEST_WS_STATE", (stubDir + QStringLiteral("/ws-state")).toUtf8());
        qputenv("MAT_TEST_WS_LOG", (stubDir + QStringLiteral("/ws-calls.log")).toUtf8());

        m_applications = std::make_unique<mat::ApplicationModel>();
        m_notifications = std::make_unique<mat::NotificationServer>();
        m_theme = std::make_unique<mat::ThemeController>();
        m_power = std::make_unique<mat::PowerBackend>();
        m_devices = std::make_unique<mat::DeviceBackend>();
        m_workspaces = std::make_unique<mat::WorkspaceClient>();
        auto *context = m_view.engine()->rootContext();
        context->setContextProperty(QStringLiteral("themeInterface"), m_theme.get());
        context->setContextProperty(QStringLiteral("devices"), m_devices.get());
        context->setContextProperty(QStringLiteral("power"), m_power.get());
        context->setContextProperty(QStringLiteral("applicationModel"), m_applications.get());
        context->setContextProperty(QStringLiteral("notificationServer"), m_notifications.get());
        context->setContextProperty(QStringLiteral("workspaces"), m_workspaces.get());
    }

private slots:
    void initTestCase();
    bool eventFilter(QObject *watched, QEvent *event) override;
    // Runs first: on Qt 6.2 offscreen, left presses are swallowed once a
    // Controls popup overlay has existed, so prove double-click on a pristine
    // window before any menu test creates one.
    void doubleClickOpensLauncher();
    void rightClickOpensDesktopMenu();
    void menuEntryLaunchesTerminal();
    void singleClickDismissesMenu();
    void missingInstallerNotifies();
    void workspaceChipsSwitchAndOsd();

private:
    QObject *menu() { return m_view.rootObject()->findChild<QObject *>(QStringLiteral("desktopMenu")); }
    QQuickItem *menuItem(const QString &text);
    void clickItem(QQuickItem *item);
    void saveShot(const QString &name);
    QString markerPath() const { return m_stubs->path() + QStringLiteral("/terminal-marker"); }

    std::unique_ptr<QTemporaryDir> m_stubs;
    std::unique_ptr<mat::ApplicationModel> m_applications;
    std::unique_ptr<mat::NotificationServer> m_notifications;
    std::unique_ptr<mat::ThemeController> m_theme;
    std::unique_ptr<mat::PowerBackend> m_power;
    std::unique_ptr<mat::DeviceBackend> m_devices;
    std::unique_ptr<mat::WorkspaceClient> m_workspaces;
    QQuickView m_view;
};

void DesktopSmokeTest::initTestCase()
{
    m_view.installEventFilter(this);
    if (qEnvironmentVariableIsSet("QML2_IMPORT_PATH"))
        m_view.engine()->addImportPath(qEnvironmentVariable("QML2_IMPORT_PATH"));
    m_view.setResizeMode(QQuickView::SizeRootObjectToView);
    m_view.resize(1280, 800);
    m_view.setSource(QUrl(QStringLiteral("qrc:/shell/Main.qml")));
    if (m_view.status() == QQuickView::Error) {
        const auto errors = m_view.errors();
        for (const auto &error : errors) qWarning() << error.toString();
        QFAIL("Main.qml failed to load");
    }
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
    QVERIFY(m_view.rootObject());
    QVERIFY(m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("desktopArea")));
    QVERIFY(menu());
}

bool DesktopSmokeTest::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == &m_view) {
        switch (event->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseButtonDblClick: {
            auto *me = static_cast<QMouseEvent *>(event);
            qDebug() << "DEBUG window event:" << event->type() << "button:" << me->button()
                     << "pos:" << me->position();
            break;
        }
        default: break;
        }
    }
    return QObject::eventFilter(watched, event);
}

QQuickItem *DesktopSmokeTest::menuItem(const QString &text)
{
    const auto candidates = menu()->findChildren<QQuickItem *>();
    for (auto *item : candidates) {
        if (item->objectName().startsWith(QLatin1String("menuEntry"))
            && item->property("text").toString() == text)
            return item;
    }
    return nullptr;
}

void DesktopSmokeTest::clickItem(QQuickItem *item)
{
    QVERIFY(item);
    const QPointF center = item->mapToScene(QPointF(item->width() / 2, item->height() / 2));
    QTest::mouseClick(&m_view, Qt::LeftButton, Qt::KeyboardModifiers(), center.toPoint());
}

void DesktopSmokeTest::saveShot(const QString &name)
{
    QString dir = qEnvironmentVariable("MAT_SHELL_SHOT_DIR");
    if (dir.isEmpty()) dir = QDir::currentPath() + QStringLiteral("/build/screenshots");
    QDir().mkpath(dir);
    // grabToImage works with the software scene graph on the offscreen QPA,
    // where QQuickView::grabWindow() has no native surface to read back.
    const auto result = m_view.rootObject()->grabToImage();
    if (!result) {
        qWarning() << "Could not start screenshot grab" << name;
        return;
    }
    QEventLoop loop;
    connect(result.data(), &QQuickItemGrabResult::ready, &loop, &QEventLoop::quit);
    QTimer::singleShot(3000, &loop, &QEventLoop::quit);
    loop.exec();
    const QImage image = result->image();
    if (image.isNull()) {
        qWarning() << "Could not grab screenshot" << name;
        return;
    }
    image.save(dir + QLatin1Char('/') + name + QStringLiteral(".png"));
}

void DesktopSmokeTest::rightClickOpensDesktopMenu()
{
    QVERIFY(!menu()->property("visible").toBool());
    QTest::mouseClick(&m_view, Qt::RightButton, Qt::KeyboardModifiers(), QPoint(900, 500));
    QTRY_VERIFY_WITH_TIMEOUT(menu()->property("visible").toBool(), 2000);
    const QStringList expected = {
        QStringLiteral("Terminal"), QStringLiteral("Browser"), QStringLiteral("Files"),
        QStringLiteral("Settings"), QStringLiteral("Screenshot"), QStringLiteral("Calendar"),
        QStringLiteral("Install Materialized Linux"), QStringLiteral("Change wallpaper…"),
    };
    for (const QString &text : expected) QVERIFY2(menuItem(text), qPrintable(text));
    saveShot(QStringLiteral("desktop-menu"));
}

void DesktopSmokeTest::menuEntryLaunchesTerminal()
{
    QVERIFY(menu()->property("visible").toBool());
    QFile::remove(markerPath());
    clickItem(menuItem(QStringLiteral("Terminal")));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(markerPath()), 3000);
    QTRY_VERIFY_WITH_TIMEOUT(!menu()->property("visible").toBool(), 2000);
}

void DesktopSmokeTest::singleClickDismissesMenu()
{
    QTest::mouseClick(&m_view, Qt::RightButton, Qt::KeyboardModifiers(), QPoint(900, 500));
    QTRY_VERIFY_WITH_TIMEOUT(menu()->property("visible").toBool(), 2000);
    // Left click on bare background, away from the open menu.
    QTest::mouseClick(&m_view, Qt::LeftButton, Qt::KeyboardModifiers(), QPoint(300, 300));
    QTRY_VERIFY_WITH_TIMEOUT(!menu()->property("visible").toBool(), 2000);
}

void DesktopSmokeTest::doubleClickOpensLauncher()
{
    auto *launcher = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("launcher"));
    QVERIFY(launcher);
    QVERIFY(!launcher->property("visible").toBool());
    qDebug() << "DEBUG menu visible:" << menu()->property("visible") << "opened:" << menu()->property("opened");
    QTest::qWait(300);
    // The menu's modeless overlay lives in the window's contentItem (NOT the
    // rootObject). Until its exit transition finishes it keeps consuming left
    // presses (dismiss-on-outside-press) while right presses pass through.
    QQuickItem *overlay = nullptr;
    for (auto *c : m_view.contentItem()->children())
        if (QString::fromLatin1(c->metaObject()->className()).contains(QLatin1String("Overlay")))
            overlay = static_cast<QQuickItem *>(c);
    if (overlay)
        QTRY_VERIFY_WITH_TIMEOUT(!overlay->isVisible(), 2000);
    auto *hit = m_view.rootObject()->childAt(900, 500);
    qDebug() << "DEBUG hit at 900,500:" << (hit ? hit->metaObject()->className() : "null")
             << (hit ? hit->objectName() : QString());
    for (auto *w : QGuiApplication::topLevelWindows())
        qDebug() << "DEBUG window:" << w->objectName() << w->isVisible() << w->geometry()
                 << "flags:" << w->flags();
    // Real double-click: QTest delivers hover-move + press/release + native
    // DblClick with proper timestamps, exactly like a platform would.
    QTest::mouseDClick(&m_view, Qt::LeftButton, Qt::KeyboardModifiers(), QPoint(900, 500));
    qDebug() << "DEBUG launcherVisible after dclick:" << m_view.rootObject()->property("launcherVisible");
    QTRY_VERIFY_WITH_TIMEOUT(launcher->property("visible").toBool(), 2000);
    saveShot(QStringLiteral("desktop-launcher"));
    // Click the launcher's top margin: its background MouseArea dismisses it.
    QTest::mouseClick(&m_view, Qt::LeftButton, Qt::KeyboardModifiers(), QPoint(640, 70));
    QTRY_VERIFY_WITH_TIMEOUT(!launcher->property("visible").toBool(), 2000);
}

void DesktopSmokeTest::missingInstallerNotifies()
{
    const int before = m_notifications->model().size();
    QTest::mouseClick(&m_view, Qt::RightButton, Qt::KeyboardModifiers(), QPoint(900, 500));
    QTRY_VERIFY_WITH_TIMEOUT(menu()->property("visible").toBool(), 2000);
    clickItem(menuItem(QStringLiteral("Install Materialized Linux")));
    // matinstall is absent on the dev host: the shell must notify, not crash.
    QTRY_VERIFY_WITH_TIMEOUT(m_notifications->model().size() > before, 3000);
    const QVariantMap newest = m_notifications->model().first().toMap();
    QCOMPARE(newest.value(QStringLiteral("summary")).toString(), QStringLiteral("Application not available"));
    QVERIFY(newest.value(QStringLiteral("body")).toString().contains(QLatin1String("matinstall")));
    QTRY_VERIFY_WITH_TIMEOUT(!menu()->property("visible").toBool(), 2000);
}

void DesktopSmokeTest::workspaceChipsSwitchAndOsd()
{
    auto *chipsRow = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("workspaceChips"));
    auto *osd = m_view.rootObject()->findChild<QQuickItem *>(QStringLiteral("workspaceOsd"));
    QVERIFY(chipsRow);
    QVERIFY(osd);
    QTRY_VERIFY_WITH_TIMEOUT(m_workspaces->available(), 3000);
    QTRY_VERIFY_WITH_TIMEOUT(chipsRow->property("visible").toBool(), 2000);
    QCOMPARE(m_workspaces->count(), 4);
    QCOMPARE(m_workspaces->current(), 1);

    QList<QQuickItem *> chips;
    // Repeater delegates are queried through itemAt(): robust regardless of how
    // the delegates are parented, and it waits for asynchronous instantiation.
    auto *repeater = chipsRow->findChild<QObject *>(QString(), Qt::FindDirectChildrenOnly);
    QObject *rep = nullptr;
    const auto kids = chipsRow->children();
    for (auto *k : kids)
        if (QString::fromLatin1(k->metaObject()->className()).contains(QLatin1String("Repeater"))) rep = k;
    QVERIFY(rep);
    const auto collectChips = [&]() {
        chips.clear();
        const int n = rep->property("count").toInt();
        for (int i = 0; i < n; ++i) {
            QQuickItem *item = nullptr;
            QMetaObject::invokeMethod(rep, "itemAt", Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, i));
            if (item) chips.append(item);
        }
        return chips.size();
    };
    QTRY_VERIFY_WITH_TIMEOUT(collectChips() == 4, 2000);
    QCOMPARE(chips.size(), 4);
    std::sort(chips.begin(), chips.end(), [](const QQuickItem *a, const QQuickItem *b) { return a->x() < b->x(); });
    QVERIFY(chips[1]->property("checked").toBool());
    QVERIFY(!chips[2]->property("checked").toBool());
    saveShot(QStringLiteral("desktop-workspaces"));

    clickItem(chips[2]);
    QTRY_COMPARE_WITH_TIMEOUT(m_workspaces->current(), 2, 3000);
    QTRY_VERIFY_WITH_TIMEOUT(osd->property("shown").toBool(), 2000);
    QVERIFY(chips[2]->property("checked").toBool());
    saveShot(QStringLiteral("desktop-workspace-osd"));

    QFile log(m_stubs->path() + QStringLiteral("/ws-calls.log"));
    QVERIFY(log.open(QIODevice::ReadOnly));
    QVERIFY(log.readAll().contains("workspace 2"));
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    // Isolate the application model from host .desktop files so launchByName
    // deterministically exercises the exec-name fallback.
    QTemporaryDir xdgData;
    qputenv("XDG_DATA_HOME", xdgData.path().toUtf8());
    qputenv("XDG_DATA_DIRS", xdgData.path().toUtf8());
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("matshell-desktop-smoke"));
    DesktopSmokeTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "desktop_smoke_test.moc"