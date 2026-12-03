#include "install_backend.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QStandardPaths>

#include <unistd.h>

#include <exception>
#include <utility>

#include "matinstall/installer.hpp"
#include "matinstall/json.hpp"
#include "matinstall/planner.hpp"
#include "matinstall/process.hpp"

namespace mat {

namespace {

constexpr qint64 kLogTextCap = 512 * 1024;
const QString kResultPrefix = QStringLiteral("MATINSTALL-RESULT ");

void collectMountpoints(const QJsonObject &row, QStringList &mounts)
{
    const QJsonArray points = row.value(QStringLiteral("mountpoints")).toArray();
    for (const QJsonValue &value : points) {
        if (value.isString() && !value.toString().isEmpty()) mounts.append(value.toString());
    }
    const QJsonArray children = row.value(QStringLiteral("children")).toArray();
    for (const QJsonValue &child : children) {
        if (child.isObject()) collectMountpoints(child.toObject(), mounts);
    }
}

bool excludedDeviceName(const QString &name)
{
    return name.startsWith(QLatin1String("loop")) || name.startsWith(QLatin1String("zram")) ||
           name.startsWith(QLatin1String("sr")) || name.startsWith(QLatin1String("ram")) ||
           name.startsWith(QLatin1String("fd")) || name.startsWith(QLatin1String("dm-"));
}

} // namespace

InstallBackend::InstallBackend(QObject *parent) : QObject(parent)
{
    m_firmware = detectFirmware();
    m_sourcePath = detectSource();
    m_runningAsRoot = ::geteuid() == 0;
    enumerateDisks();
}

InstallBackend::~InstallBackend()
{
    if (m_process != nullptr) {
        if (m_process->state() != QProcess::NotRunning) {
            m_process->kill();
            m_process->waitForFinished(3000);
        }
        delete m_process;
        m_process = nullptr;
    }
}

void InstallBackend::setConfirmed(bool confirmed)
{
    if (m_confirmed == confirmed) return;
    m_confirmed = confirmed;
    emit confirmedChanged();
}

void InstallBackend::setInstalling(bool installing)
{
    if (m_installing == installing) return;
    m_installing = installing;
    emit installingChanged();
}

QVariantList InstallBackend::enumerateDisks()
{
    QProcess lsblk;
    lsblk.start(QStringLiteral("lsblk"),
                {QStringLiteral("-J"), QStringLiteral("-b"), QStringLiteral("-o"),
                 QStringLiteral("NAME,SIZE,MODEL,TRAN,TYPE,MOUNTPOINTS")});
    if (!lsblk.waitForStarted(3000) || !lsblk.waitForFinished(5000) ||
        lsblk.exitStatus() != QProcess::NormalExit || lsblk.exitCode() != 0) {
        m_disks.clear();
        emit disksChanged();
        return m_disks;
    }
    m_disks = filterDiskJson(lsblk.readAllStandardOutput());
    emit disksChanged();
    return m_disks;
}

QVariantList InstallBackend::filterDiskJson(const QByteArray &lsblkJson)
{
    QVariantList disks;
    const QJsonDocument document = QJsonDocument::fromJson(lsblkJson);
    if (!document.isObject()) return disks;
    const QJsonArray devices = document.object().value(QStringLiteral("blockdevices")).toArray();
    for (const QJsonValue &value : devices) {
        if (!value.isObject()) continue;
        const QJsonObject row = value.toObject();
        const QString name = row.value(QStringLiteral("name")).toString();
        const QString type = row.value(QStringLiteral("type")).toString();
        if (name.isEmpty() || type != QLatin1String("disk") || excludedDeviceName(name)) continue;
        const qint64 size = static_cast<qint64>(row.value(QStringLiteral("size")).toDouble());
        if (size <= 0) continue;
        QStringList mounts;
        collectMountpoints(row, mounts);
        // Live media (the running ISO, /cdrom, the live root) is never a target;
        // neither is any disk with mounted partitions or active swap — the core
        // would refuse it at plan/run time anyway.
        bool liveMedia = false;
        for (const QString &mount : mounts) {
            if (isLiveMountpoint(mount)) { liveMedia = true; break; }
        }
        if (liveMedia || !mounts.isEmpty()) continue;
        QVariantMap disk;
        disk.insert(QStringLiteral("name"), name);
        disk.insert(QStringLiteral("path"), QStringLiteral("/dev/") + name);
        disk.insert(QStringLiteral("sizeBytes"), size);
        disk.insert(QStringLiteral("model"), row.value(QStringLiteral("model")).toString());
        disk.insert(QStringLiteral("transport"), row.value(QStringLiteral("tran")).toString());
        disks.append(disk);
    }
    return disks;
}

bool InstallBackend::isLiveMountpoint(const QString &mountpoint)
{
    return mountpoint == QLatin1String("/") ||
           mountpoint == QLatin1String("/cdrom") || mountpoint.startsWith(QLatin1String("/cdrom/")) ||
           mountpoint == QLatin1String("/run/live") || mountpoint.startsWith(QLatin1String("/run/live/")) ||
           mountpoint == QLatin1String("/lib/live/mount") || mountpoint.startsWith(QLatin1String("/lib/live/mount/"));
}

QString InstallBackend::firmwareFromPath(const QString &efiSysfsPath)
{
    return QFileInfo(efiSysfsPath).isDir() ? QStringLiteral("uefi") : QStringLiteral("bios");
}

QString InstallBackend::detectFirmware() const
{
    return firmwareFromPath(QStringLiteral("/sys/firmware/efi"));
}

QString InstallBackend::detectSource() const
{
    const QString override = qEnvironmentVariable("MATINSTALL_SOURCE");
    if (!override.isEmpty()) return override;
    const QStringList candidates = {
        QStringLiteral("/run/live/medium/live/filesystem.squashfs"),
        QStringLiteral("/lib/live/mount/medium/live/filesystem.squashfs"),
        QStringLiteral("/cdrom/live/filesystem.squashfs"),
        QStringLiteral("/run/live/medium/filesystem.squashfs"),
        QStringLiteral("/cdrom/filesystem.squashfs"),
    };
    for (const QString &candidate : candidates) {
        if (QFileInfo(candidate).isFile()) return candidate;
    }
    return QString();
}

QString InstallBackend::formatSizeBytes(qint64 bytes)
{
    if (bytes <= 0) return QStringLiteral("0 B");
    static const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB", "PiB"};
    double size = static_cast<double>(bytes);
    int unit = 0;
    while (size >= 1024.0 && unit < 5) {
        size /= 1024.0;
        ++unit;
    }
    if (unit == 0) return QString::number(bytes) + QLatin1String(" B");
    return QString::number(size, 'f', 1) + QLatin1Char(' ') + QLatin1String(units[unit]);
}

QByteArray InstallBackend::buildAnswerJson(const QString &hostname, const QString &username,
                                           const QString &password, const QString &diskPath,
                                           const QString &filesystem, const QString &firmware,
                                           const QString &source, bool destructive)
{
    QJsonObject user;
    user.insert(QStringLiteral("name"), username);
    user.insert(QStringLiteral("password"), password);
    QJsonObject fs;
    fs.insert(QStringLiteral("root"), filesystem);
    QJsonObject answer;
    answer.insert(QStringLiteral("disk"), diskPath);
    answer.insert(QStringLiteral("firmware"), firmware);
    answer.insert(QStringLiteral("filesystem"), fs);
    answer.insert(QStringLiteral("source"), source);
    answer.insert(QStringLiteral("hostname"), hostname);
    answer.insert(QStringLiteral("user"), user);
    answer.insert(QStringLiteral("destructive"), destructive);
    return QJsonDocument(answer).toJson(QJsonDocument::Compact);
}

bool InstallBackend::plan(const QString &hostname, const QString &username,
                          const QString &password, const QString &diskPath,
                          const QString &filesystem)
{
    m_hasPlan = false;
    m_planJson.clear();
    m_planError.clear();
    rememberSecret(password);
    try {
        if (m_sourcePath.isEmpty()) {
            throw matinstall::ValidationError(
                "no live SquashFS image found; boot the live ISO or set MATINSTALL_SOURCE");
        }
        if (!diskStillEligible(diskPath)) {
            throw matinstall::ValidationError(
                "selected disk is live media, mounted, or not an eligible whole disk");
        }
        const QByteArray json = buildAnswerJson(hostname, username, password, diskPath,
                                                filesystem, detectFirmware(), m_sourcePath, false);
        const matinstall::Answer answer = matinstall::parse_answer(json.toStdString());
        // Read-only geometry probe; the core refuses read-only/mounted targets.
        matinstall::SystemProcessRunner runner;
        const matinstall::Disk disk = matinstall::inspect_disk(answer.disk, runner);
        if (disk.read_only || disk.in_use) {
            throw matinstall::ValidationError("selected disk is read-only, mounted or has holders");
        }
        const matinstall::InstallationPlan plan = matinstall::make_installation_plan(answer, disk);
        m_answer = answer;
        m_planJson = QString::fromStdString(
            matinstall::json::stringify(matinstall::installation_plan_to_json(plan)));
        m_hasPlan = true;
    } catch (const std::exception &error) {
        m_planError = QString::fromUtf8(error.what());
    }
    emit planChanged();
    return m_hasPlan;
}

bool InstallBackend::diskStillEligible(const QString &diskPath)
{
    const QVariantList eligible = enumerateDisks();
    for (const QVariant &entry : eligible) {
        if (entry.toMap().value(QStringLiteral("path")).toString() == diskPath) return true;
    }
    return false;
}

QString InstallBackend::installRefusalReason(bool hasPlan, bool confirmed, bool installing)
{
    if (installing) return QStringLiteral("An installation is already running.");
    if (!hasPlan) return QStringLiteral("Installation refused: no validated dry-run plan exists.");
    if (!confirmed) {
        return QStringLiteral("Installation refused: check \"I understand this erases the selected disk\" first.");
    }
    return QString();
}

void InstallBackend::refuseInstall(const QString &reason)
{
    m_installError = reason;
    emit installErrorChanged();
}

bool InstallBackend::install(const QString &adminPassword)
{
    const QString refusal = installRefusalReason(m_hasPlan, m_confirmed, m_installing);
    if (!refusal.isEmpty()) {
        refuseInstall(refusal);
        return false;
    }
    if (!diskStillEligible(QString::fromStdString(m_answer.disk))) {
        refuseInstall(QStringLiteral("Installation refused: the selected disk is live media, mounted, or no longer present."));
        return false;
    }
    if (!adminPassword.isEmpty()) rememberSecret(adminPassword);
    const QByteArray answerJson = buildAnswerJson(
        QString::fromStdString(m_answer.hostname), QString::fromStdString(m_answer.username),
        QString::fromStdString(m_answer.password), QString::fromStdString(m_answer.disk),
        QString::fromStdString(matinstall::to_string(m_answer.root_filesystem)),
        QString::fromStdString(matinstall::to_string(m_answer.firmware)),
        QString::fromStdString(m_answer.source), true);
    // Private 0700 directory + 0600 answer file, removed as soon as the worker
    // finishes. The password never appears in argv, logs or the UI.
    m_answerDir = std::make_unique<QTemporaryDir>();
    if (!m_answerDir->isValid()) {
        refuseInstall(QStringLiteral("cannot create a private temporary directory for the install answer"));
        return false;
    }
    QFile answerFile(m_answerDir->filePath(QStringLiteral("answer.json")));
    if (!answerFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        m_answerDir.reset();
        refuseInstall(QStringLiteral("cannot write the private install answer file"));
        return false;
    }
    answerFile.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    answerFile.write(answerJson);
    answerFile.close();
    m_installError.clear();
    emit installErrorChanged();
    setInstalling(true);
    startWorker(adminPassword);
    return true;
}

void InstallBackend::startWorker(const QString &adminPassword)
{
    const QString self = QCoreApplication::applicationFilePath();
    const QString answerPath = m_answerDir->filePath(QStringLiteral("answer.json"));
    QString program;
    QStringList args;
    if (m_runningAsRoot) {
        program = self;
        args << QStringLiteral("--install-worker") << answerPath
             << QStringLiteral("--i-understand-this-erases-data");
    } else {
        const QString sudo = QStandardPaths::findExecutable(QStringLiteral("sudo"));
        if (sudo.isEmpty()) {
            finishInstall(false, QStringLiteral("sudo is not available; run matinstall as root to install."));
            return;
        }
        program = sudo;
        // -S reads the password from stdin only; -p '' suppresses the prompt.
        args << (adminPassword.isEmpty() ? QStringLiteral("-n") : QStringLiteral("-S"))
             << QStringLiteral("-p") << QString() << QStringLiteral("--")
             << self << QStringLiteral("--install-worker") << answerPath
             << QStringLiteral("--i-understand-this-erases-data");
    }
    m_workerResultSeen = false;
    m_workerSuccess = false;
    m_workerMessage.clear();
    m_stdoutBuffer.clear();
    m_stderrBuffer.clear();
    m_process = new QProcess(this);
    connect(m_process, &QProcess::readyReadStandardOutput, this, [this] {
        consumeWorkerChunk(m_process->readAllStandardOutput(), false);
    });
    connect(m_process, &QProcess::readyReadStandardError, this, [this] {
        consumeWorkerChunk(m_process->readAllStandardError(), true);
    });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            finishInstall(false, QStringLiteral("could not start the installer worker: %1").arg(m_process->errorString()));
        }
    });
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
        consumeWorkerChunk(m_process->readAllStandardOutput(), false);
        consumeWorkerChunk(m_process->readAllStandardError(), true);
        if (!m_stdoutBuffer.isEmpty()) handleWorkerLine(QString::fromUtf8(m_stdoutBuffer));
        if (!m_stderrBuffer.isEmpty()) handleLogLine(QString::fromUtf8(m_stderrBuffer));
        m_stdoutBuffer.clear();
        m_stderrBuffer.clear();
        bool success = false;
        QString message;
        if (m_workerResultSeen) {
            success = m_workerSuccess;
            message = m_workerMessage;
        } else if (exitStatus == QProcess::CrashExit) {
            message = QStringLiteral("the installer worker crashed");
        } else if (exitCode != 0) {
            message = QStringLiteral("the installer worker exited with code %1 (see the log above)").arg(exitCode);
            if (!m_runningAsRoot) {
                message += QStringLiteral("; if authentication failed, enter the live session password on the Confirm page");
            }
        } else {
            message = QStringLiteral("the installer worker ended without reporting a result");
        }
        finishInstall(success, message);
    });
    m_process->start(program, args, QIODevice::ReadWrite);
    if (m_process->waitForStarted(3000)) {
        if (!m_runningAsRoot && !adminPassword.isEmpty()) {
            m_process->write(adminPassword.toUtf8() + '\n');
        }
        m_process->closeWriteChannel();
    }
}

void InstallBackend::consumeWorkerChunk(const QByteArray &chunk, bool errorChannel)
{
    QByteArray &buffer = errorChannel ? m_stderrBuffer : m_stdoutBuffer;
    buffer.append(chunk);
    int newline = buffer.indexOf('\n');
    while (newline >= 0) {
        const QByteArray line = buffer.left(newline);
        buffer.remove(0, newline + 1);
        const QString text = QString::fromUtf8(line);
        if (errorChannel) handleLogLine(text);
        else handleWorkerLine(text);
        newline = buffer.indexOf('\n');
    }
}

void InstallBackend::handleWorkerLine(const QString &line)
{
    if (line.startsWith(kResultPrefix)) {
        const QJsonDocument document = QJsonDocument::fromJson(line.mid(kResultPrefix.size()).toUtf8());
        if (document.isObject()) {
            const QJsonObject result = document.object();
            m_workerResultSeen = true;
            m_workerSuccess = result.value(QStringLiteral("success")).toBool(false);
            m_workerMessage = result.value(QStringLiteral("message")).toString();
            return;
        }
    }
    handleLogLine(line);
}

void InstallBackend::rememberSecret(const QString &secret)
{
    if (!secret.isEmpty() && !m_secrets.contains(secret)) m_secrets.append(secret);
}

QString InstallBackend::redactSecret(const QString &line, const QString &secret)
{
    if (secret.isEmpty()) return line;
    QString redacted = line;
    redacted.replace(secret, QStringLiteral("<redacted>"));
    return redacted;
}

QString InstallBackend::redactSecrets(const QString &line) const
{
    QString redacted = line;
    for (const QString &secret : m_secrets) redacted = redactSecret(redacted, secret);
    return redacted;
}

void InstallBackend::handleLogLine(const QString &line)
{
    const QString safe = redactSecrets(line);
    m_logText += safe + QLatin1Char('\n');
    if (m_logText.size() > kLogTextCap) {
        // Keep the tail for display; appendLog still carries every line.
        m_logText = m_logText.mid(m_logText.size() - kLogTextCap / 2);
        const int firstNewline = m_logText.indexOf(QLatin1Char('\n'));
        if (firstNewline >= 0) m_logText = m_logText.mid(firstNewline + 1);
    }
    emit appendLog(safe);
    emit logChanged();
}

void InstallBackend::finishInstall(bool success, const QString &message)
{
    if (!m_installing) return;
    if (m_process != nullptr) {
        m_process->deleteLater();
        m_process = nullptr;
    }
    m_answerDir.reset();
    setInstalling(false);
    m_resultSuccess = success;
    m_resultMessage = message;
    emit resultChanged();
    emit finished(success, message);
}

void InstallBackend::reboot()
{
    QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("reboot")});
}

} // namespace mat