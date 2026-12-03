#pragma once

#include <QByteArray>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QVariantList>

#include <memory>

#include "matinstall/answer.hpp"

namespace mat {

/// Real installer backend for the matinstall wizard.
///
/// Enumeration and firmware detection are read-only. plan() only ever calls the
/// dry-run planner in matinstall-core; it never executes a command. install()
/// requires the explicit erase confirmation plus a validated plan, re-checks
/// that the target is not live media, and then runs the core engine (in-process
/// when already root, otherwise through sudo in a private worker mode of this
/// same binary). Every log line is redacted before it reaches appendLog().
class InstallBackend final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList disks READ disks NOTIFY disksChanged)
    Q_PROPERTY(QString firmware READ firmware CONSTANT)
    Q_PROPERTY(QString sourcePath READ sourcePath CONSTANT)
    Q_PROPERTY(bool runningAsRoot READ runningAsRoot CONSTANT)
    Q_PROPERTY(bool confirmed READ confirmed WRITE setConfirmed NOTIFY confirmedChanged)
    Q_PROPERTY(bool installing READ installing NOTIFY installingChanged)
    Q_PROPERTY(bool hasPlan READ hasPlan NOTIFY planChanged)
    Q_PROPERTY(QString planJson READ planJson NOTIFY planChanged)
    Q_PROPERTY(QString planError READ planError NOTIFY planChanged)
    Q_PROPERTY(QString installError READ installError NOTIFY installErrorChanged)
    Q_PROPERTY(QString logText READ logText NOTIFY logChanged)
    Q_PROPERTY(bool resultSuccess READ resultSuccess NOTIFY resultChanged)
    Q_PROPERTY(QString resultMessage READ resultMessage NOTIFY resultChanged)

public:
    explicit InstallBackend(QObject *parent = nullptr);
    ~InstallBackend() override;

    QVariantList disks() const { return m_disks; }
    QString firmware() const { return m_firmware; }
    QString sourcePath() const { return m_sourcePath; }
    bool runningAsRoot() const { return m_runningAsRoot; }
    bool confirmed() const { return m_confirmed; }
    void setConfirmed(bool confirmed);
    bool installing() const { return m_installing; }
    bool hasPlan() const { return m_hasPlan; }
    QString planJson() const { return m_planJson; }
    QString planError() const { return m_planError; }
    QString installError() const { return m_installError; }
    QString logText() const { return m_logText; }
    bool resultSuccess() const { return m_resultSuccess; }
    QString resultMessage() const { return m_resultMessage; }

    /// Real block devices from read-only lsblk JSON; live media, loop, zram,
    /// optical and mounted disks are excluded. Refreshes the disks property.
    Q_INVOKABLE QVariantList enumerateDisks();
    /// "uefi" when /sys/firmware/efi exists, otherwise "bios".
    Q_INVOKABLE QString detectFirmware() const;
    /// Dry-run plan through matinstall-core. Returns false and sets planError
    /// on any validation/geometry failure. Never executes anything.
    Q_INVOKABLE bool plan(const QString &hostname, const QString &username,
                          const QString &password, const QString &diskPath,
                          const QString &filesystem);
    /// Starts the real install. Refuses (returns false, sets installError)
    /// unless confirmed is set, a plan exists and the disk is still eligible.
    /// adminPassword authenticates sudo when the wizard is not running as root;
    /// it is passed over stdin only and redacted from every log line.
    Q_INVOKABLE bool install(const QString &adminPassword = QString());
    /// Real reboot, only ever called from an explicit button click.
    Q_INVOKABLE void reboot();
    Q_INVOKABLE QString formatSize(qint64 bytes) const { return formatSizeBytes(bytes); }

    // Pure helpers, unit-tested without touching any device.
    static QVariantList filterDiskJson(const QByteArray &lsblkJson);
    static bool isLiveMountpoint(const QString &mountpoint);
    static QString firmwareFromPath(const QString &efiSysfsPath);
    static QString formatSizeBytes(qint64 bytes);
    static QByteArray buildAnswerJson(const QString &hostname, const QString &username,
                                      const QString &password, const QString &diskPath,
                                      const QString &filesystem, const QString &firmware,
                                      const QString &source, bool destructive);
    static QString redactSecret(const QString &line, const QString &secret);
    /// Empty string when the install gates pass; otherwise the refusal reason.
    static QString installRefusalReason(bool hasPlan, bool confirmed, bool installing);

    /// Remember a secret so it can never appear in a log signal.
    void rememberSecret(const QString &secret);
    QString redactSecrets(const QString &line) const;
    /// Internal log path: redacts secrets, appends to logText, emits appendLog.
    void handleLogLine(const QString &line);

signals:
    void disksChanged();
    void confirmedChanged();
    void installingChanged();
    void planChanged();
    void installErrorChanged();
    void logChanged();
    void resultChanged();
    void appendLog(const QString &line);
    void finished(bool success, const QString &message);

private:
    void setInstalling(bool installing);
    void refuseInstall(const QString &reason);
    void finishInstall(bool success, const QString &message);
    QString detectSource() const;
    bool diskStillEligible(const QString &diskPath);
    void startWorker(const QString &adminPassword);
    void consumeWorkerChunk(const QByteArray &chunk, bool errorChannel);
    void handleWorkerLine(const QString &line);

    QVariantList m_disks;
    QString m_firmware;
    QString m_sourcePath;
    bool m_runningAsRoot = false;
    bool m_confirmed = false;
    bool m_installing = false;
    bool m_hasPlan = false;
    QString m_planJson;
    QString m_planError;
    QString m_installError;
    QString m_logText;
    bool m_resultSuccess = false;
    QString m_resultMessage;
    QStringList m_secrets;
    matinstall::Answer m_answer;
    QProcess *m_process = nullptr;
    std::unique_ptr<QTemporaryDir> m_answerDir;
    QByteArray m_stdoutBuffer;
    QByteArray m_stderrBuffer;
    bool m_workerResultSeen = false;
    bool m_workerSuccess = false;
    QString m_workerMessage;
};

} // namespace mat