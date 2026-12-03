#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>

namespace mat {

/// Async client for the compositor control CLI (`matcompctl`).
///
/// Contract (line protocol over $XDG_RUNTIME_DIR/matcomp-control.sock, spoken
/// by the CLI, never by this class directly):
///   matcompctl status        -> "ok current=<n> count=<m>" (0-based current)
///   matcompctl workspace <n> -> "ok workspace=<n>"
///   matcompctl next / prev   -> "ok workspace=<n>"
/// Every command exits non-zero and prints "err ..." on failure.
///
/// All process work runs through QProcess signals; nothing blocks the UI
/// thread. `status` is polled once per second. When the CLI is missing (dev
/// host) or the compositor is unreachable, `available` stays false and the
/// panel hides its workspace chips instead of crashing.
class WorkspaceClient final : public QObject {
    Q_OBJECT
    Q_PROPERTY(int current READ current NOTIFY currentChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
public:
    explicit WorkspaceClient(QObject *parent = nullptr);
    int current() const { return m_current; }
    int count() const { return m_count; }
    bool available() const { return m_available; }
    Q_INVOKABLE void switchTo(int workspace);
    Q_INVOKABLE void next();
    Q_INVOKABLE void prev();
    /// Force an immediate status poll (the regular poll runs every 1000 ms).
    Q_INVOKABLE void refresh();

    /// Parses "ok current=<n> count=<m>"; rejects malformed or out-of-range
    /// lines (current is 0-based and must be < count). Exposed for unit tests.
    static bool parseStatus(const QString &line, int &current, int &count);
    /// Parses "ok workspace=<n>" (the reply of workspace/next/prev).
    static bool parseWorkspace(const QString &line, int &workspace);

signals:
    void currentChanged();
    void countChanged();
    void availableChanged();

private:
    void poll();
    void runCommand(const QStringList &arguments);
    void setAvailable(bool available);
    void applyStatus(int current, int count);
    void applyWorkspace(int workspace);

    QTimer m_pollTimer;
    bool m_statusRunning = false;
    int m_current = -1;
    int m_count = 0;
    bool m_available = false;
};

} // namespace mat