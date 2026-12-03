#include "workspace_client.hpp"

#include <QDebug>
#include <QProcess>
#include <QStandardPaths>

namespace mat {

namespace {

QString firstLine(const QByteArray &output)
{
    const auto lines = output.split('\n');
    for (const QByteArray &line : lines) {
        const QByteArray trimmed = line.trimmed();
        if (!trimmed.isEmpty()) return QString::fromUtf8(trimmed);
    }
    return {};
}

/// A control command must never hang the poll loop; kill it after 3 s.
void armTimeout(QProcess *process)
{
    QTimer::singleShot(3000, process, [process]() {
        if (process->state() != QProcess::NotRunning) process->kill();
    });
}

} // namespace

WorkspaceClient::WorkspaceClient(QObject *parent) : QObject(parent)
{
    m_pollTimer.setInterval(1000);
    connect(&m_pollTimer, &QTimer::timeout, this, &WorkspaceClient::poll);
    m_pollTimer.start();
    poll();
}

bool WorkspaceClient::parseStatus(const QString &line, int &current, int &count)
{
    const QStringList parts = line.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (parts.size() != 3 || parts[0] != QLatin1String("ok")) return false;
    if (!parts[1].startsWith(QLatin1String("current=")) || !parts[2].startsWith(QLatin1String("count="))) return false;
    bool currentOk = false, countOk = false;
    const int parsedCurrent = parts[1].mid(8).toInt(&currentOk);
    const int parsedCount = parts[2].mid(6).toInt(&countOk);
    if (!currentOk || !countOk || parsedCurrent < 0 || parsedCount <= 0 || parsedCurrent >= parsedCount) return false;
    current = parsedCurrent;
    count = parsedCount;
    return true;
}

bool WorkspaceClient::parseWorkspace(const QString &line, int &workspace)
{
    const QStringList parts = line.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (parts.size() != 2 || parts[0] != QLatin1String("ok")) return false;
    if (!parts[1].startsWith(QLatin1String("workspace="))) return false;
    bool ok = false;
    const int parsed = parts[1].mid(10).toInt(&ok);
    if (!ok || parsed < 0) return false;
    workspace = parsed;
    return true;
}

void WorkspaceClient::switchTo(int workspace)
{
    if (workspace < 0 || (m_count > 0 && workspace >= m_count)) return;
    runCommand({QStringLiteral("workspace"), QString::number(workspace)});
}

void WorkspaceClient::next() { runCommand({QStringLiteral("next")}); }
void WorkspaceClient::prev() { runCommand({QStringLiteral("prev")}); }
void WorkspaceClient::refresh() { poll(); }

void WorkspaceClient::poll()
{
    const QString binary = QStandardPaths::findExecutable(QStringLiteral("matcompctl"));
    if (binary.isEmpty()) {
        setAvailable(false);
        return;
    }
    if (m_statusRunning) return; // previous poll still in flight
    m_statusRunning = true;
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process](int exitCode, QProcess::ExitStatus exitStatus) {
        m_statusRunning = false;
        process->deleteLater();
        const QString line = firstLine(process->readAllStandardOutput());
        int current = -1, count = 0;
        if (exitStatus == QProcess::NormalExit && exitCode == 0 && parseStatus(line, current, count)) {
            applyStatus(current, count);
            setAvailable(true);
        } else {
            setAvailable(false);
        }
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return; // crash/timeout arrive via finished()
        m_statusRunning = false;
        process->deleteLater();
        setAvailable(false);
    });
    armTimeout(process);
    process->start(binary, {QStringLiteral("status")});
}

void WorkspaceClient::runCommand(const QStringList &arguments)
{
    const QString binary = QStandardPaths::findExecutable(QStringLiteral("matcompctl"));
    if (binary.isEmpty()) {
        setAvailable(false);
        return;
    }
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process](int exitCode, QProcess::ExitStatus exitStatus) {
        process->deleteLater();
        const QString line = firstLine(process->readAllStandardOutput());
        int workspace = -1;
        if (exitStatus == QProcess::NormalExit && exitCode == 0 && parseWorkspace(line, workspace))
            applyWorkspace(workspace);
        else
            poll(); // resync with the compositor's real state
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;
        process->deleteLater();
        setAvailable(false);
    });
    armTimeout(process);
    process->start(binary, arguments);
}

void WorkspaceClient::setAvailable(bool available)
{
    if (available == m_available) return;
    m_available = available;
    if (!available) qInfo() << "matcompctl unavailable; workspace chips hidden";
    emit availableChanged();
}

void WorkspaceClient::applyStatus(int current, int count)
{
    if (count != m_count) {
        m_count = count;
        emit countChanged();
    }
    applyWorkspace(current);
}

void WorkspaceClient::applyWorkspace(int workspace)
{
    if (workspace == m_current) return;
    m_current = workspace;
    emit currentChanged();
}

} // namespace mat