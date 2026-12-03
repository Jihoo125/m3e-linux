#include <QCoreApplication>
#include <QDebug>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QVariantMap>

#include "install_backend.hpp"
#include "matinstall/installer.hpp"
#include "matinstall/json.hpp"
#include "matinstall/planner.hpp"

namespace {

int failures = 0;

void check(bool condition, const char *what)
{
    if (!condition) {
        qCritical() << "FAIL:" << what;
        ++failures;
    }
}

const QByteArray kLsblkFixture = R"({
  "blockdevices": [
    {"name":"sda","size":128849018880,"model":"Test Disk","tran":"sata","type":"disk","mountpoints":[null]},
    {"name":"loop0","size":1048576,"model":null,"tran":null,"type":"loop","mountpoints":["/run/live/medium"]},
    {"name":"zram0","size":1048576,"model":null,"tran":null,"type":"disk","mountpoints":["[SWAP]"]},
    {"name":"sr0","size":1048576,"model":"DVD","tran":"ata","type":"rom","mountpoints":["/cdrom"]},
    {"name":"sdb","size":2097152,"model":"Live USB","tran":"usb","type":"disk","mountpoints":[null],
     "children":[{"name":"sdb1","size":2097152,"type":"part","mountpoints":["/run/live/medium"]}]},
    {"name":"sdc","size":2097152,"model":"Running root","tran":null,"type":"disk","mountpoints":["/"]},
    {"name":"sdd","size":2097152,"model":"Optical child","tran":null,"type":"disk","mountpoints":[null],
     "children":[{"name":"sdd1","size":2097152,"type":"part","mountpoints":["/cdrom"]}]},
    {"name":"nvme0n1","size":512110190592,"model":"NVMe Test","tran":"nvme","type":"disk","mountpoints":[null]},
    {"name":"sde","size":2097152,"model":"Mounted data","tran":null,"type":"disk","mountpoints":["/mnt/data"]},
    {"name":"sdf1","size":2097152,"model":null,"tran":null,"type":"part","mountpoints":[null]}
  ]
})";

void testDiskFiltering()
{
    const QVariantList disks = mat::InstallBackend::filterDiskJson(kLsblkFixture);
    check(disks.size() == 2, "only sda and nvme0n1 survive filtering");
    if (disks.size() != 2) return;
    const QVariantMap sda = disks[0].toMap();
    check(sda.value("name").toString() == "sda", "first disk name");
    check(sda.value("path").toString() == "/dev/sda", "disk path");
    check(sda.value("sizeBytes").toLongLong() == 128849018880LL, "byte size preserved");
    check(sda.value("model").toString() == "Test Disk", "model kept");
    check(sda.value("transport").toString() == "sata", "transport kept");
    const QVariantMap nvme = disks[1].toMap();
    check(nvme.value("path").toString() == "/dev/nvme0n1", "nvme path");
    check(nvme.value("transport").toString() == "nvme", "nvme transport");
    check(mat::InstallBackend::filterDiskJson("not json").isEmpty(), "invalid JSON yields no disks");
    check(mat::InstallBackend::filterDiskJson("{}").isEmpty(), "missing blockdevices yields no disks");
}

void testLiveMountpoints()
{
    using mat::InstallBackend;
    check(InstallBackend::isLiveMountpoint("/"), "live root");
    check(InstallBackend::isLiveMountpoint("/cdrom"), "cdrom");
    check(InstallBackend::isLiveMountpoint("/cdrom/live"), "cdrom child");
    check(InstallBackend::isLiveMountpoint("/run/live"), "run/live");
    check(InstallBackend::isLiveMountpoint("/run/live/medium"), "run/live child");
    check(InstallBackend::isLiveMountpoint("/lib/live/mount/medium"), "legacy live mount");
    check(!InstallBackend::isLiveMountpoint("/home"), "home is not live");
    check(!InstallBackend::isLiveMountpoint("/run/liveshare"), "prefix must be a path component");
    check(!InstallBackend::isLiveMountpoint("/cdromx"), "cdrom prefix must be exact");
    check(!InstallBackend::isLiveMountpoint("/mnt/cdrom"), "nested cdrom name is not the live mount");
    check(!InstallBackend::isLiveMountpoint(""), "empty mountpoint");
}

void testFirmwareFallback()
{
    QTemporaryDir dir;
    check(dir.isValid(), "temp dir for firmware test");
    check(mat::InstallBackend::firmwareFromPath(dir.path()) == "uefi", "existing efivars dir means uefi");
    check(mat::InstallBackend::firmwareFromPath(dir.path() + "/definitely-missing") == "bios",
          "missing /sys/firmware/efi falls back to bios");
}

void testSizeFormatting()
{
    using mat::InstallBackend;
    check(InstallBackend::formatSizeBytes(0) == "0 B", "zero bytes");
    check(InstallBackend::formatSizeBytes(-5) == "0 B", "negative guard");
    check(InstallBackend::formatSizeBytes(512) == "512 B", "plain bytes");
    check(InstallBackend::formatSizeBytes(1024) == "1.0 KiB", "kibibytes");
    check(InstallBackend::formatSizeBytes(1536) == "1.5 KiB", "fractional kibibytes");
    check(InstallBackend::formatSizeBytes(128849018880LL) == "120.0 GiB", "120 GiB disk");
    check(InstallBackend::formatSizeBytes(1099511627776LL) == "1.0 TiB", "tebibytes");
}

void testInstallGates()
{
    using mat::InstallBackend;
    check(!InstallBackend::installRefusalReason(false, false, false).isEmpty(), "no plan refused");
    check(InstallBackend::installRefusalReason(false, false, false).contains("plan"), "no-plan reason mentions plan");
    check(InstallBackend::installRefusalReason(true, false, false).contains("erases"),
          "unconfirmed reason mentions the erase checkbox");
    check(!InstallBackend::installRefusalReason(true, true, true).isEmpty(), "concurrent install refused");
    check(InstallBackend::installRefusalReason(true, true, false).isEmpty(), "all gates pass");

    // Real backend object: install() must refuse without spawning anything.
    InstallBackend backend;
    int finishedCount = 0;
    bool lastSuccess = true;
    QObject::connect(&backend, &InstallBackend::finished, [&](bool success, const QString &) {
        ++finishedCount;
        lastSuccess = success;
    });
    check(!backend.install(), "install() refuses without confirmed flag");
    check(!backend.installing(), "refusal does not start an install");
    check(!backend.installError().isEmpty(), "refusal sets installError");
    check(finishedCount == 0, "refusal is not a finished install");
    backend.setConfirmed(true);
    check(!backend.install(), "install() refuses without a plan even when confirmed");
    check(!backend.installing(), "no-plan refusal does not start an install");
    check(finishedCount == 0, "no-plan refusal emits no finished signal");
    check(lastSuccess, "no failure signal fabricated");
}

void testAnswerValidation()
{
    const QByteArray good = mat::InstallBackend::buildAnswerJson(
        "materialized", "iris", "correct-horse-9", "/dev/sda", "ext4", "uefi",
        "/run/live/medium/live/filesystem.squashfs", false);
    bool parsed = false;
    try {
        const matinstall::Answer answer = matinstall::parse_answer(good.toStdString());
        parsed = answer.disk == "/dev/sda" && answer.username == "iris" && !answer.destructive;
    } catch (const std::exception &) {
    }
    check(parsed, "constructed answer passes core validation");

    const auto rejected = [](const QByteArray &json) {
        try {
            matinstall::parse_answer(json.toStdString());
            return false;
        } catch (const matinstall::ValidationError &) {
            return true;
        }
    };
    check(rejected(mat::InstallBackend::buildAnswerJson("materialized", "Root", "correct-horse-9", "/dev/sda", "ext4", "uefi", "/cdrom/live/filesystem.squashfs", false)),
          "uppercase username rejected by core");
    check(rejected(mat::InstallBackend::buildAnswerJson("materialized", "iris", "short", "/dev/sda", "ext4", "uefi", "/cdrom/live/filesystem.squashfs", false)),
          "short password rejected by core");
    check(rejected(mat::InstallBackend::buildAnswerJson("-bad", "iris", "correct-horse-9", "/dev/sda", "ext4", "uefi", "/cdrom/live/filesystem.squashfs", false)),
          "invalid hostname rejected by core");
    check(rejected(mat::InstallBackend::buildAnswerJson("materialized", "iris", "correct-horse-9", "/dev/loop0", "ext4", "uefi", "/cdrom/live/filesystem.squashfs", false)),
          "loop target rejected by core");
}

void testDryRunPlanRedaction()
{
    // Pure core planning with a fictional disk: no device access, no execution.
    const QByteArray json = mat::InstallBackend::buildAnswerJson(
        "materialized", "iris", "not-a-real-test-password", "/dev/sda", "btrfs", "uefi",
        "/cdrom/live/filesystem.squashfs", false);
    const matinstall::Answer answer = matinstall::parse_answer(json.toStdString());
    matinstall::Disk disk;
    disk.path = "/dev/sda";
    disk.size_bytes = 128849018880ULL;
    disk.logical_sector_size = 512;
    const matinstall::InstallationPlan plan = matinstall::make_installation_plan(answer, disk);
    const std::string text = matinstall::json::stringify(matinstall::installation_plan_to_json(plan));
    check(text.find("\"dry_run\": true") != std::string::npos, "plan is a dry run");
    check(text.find("not-a-real-test-password") == std::string::npos, "password absent from plan JSON");
    check(text.find("chpasswd  # stdin: <redacted>") != std::string::npos, "chpasswd stdin redacted");
    check(text.find("mkfs.btrfs") != std::string::npos, "btrfs format command planned");
}

void testLogSignalRedaction()
{
    // plan() against a nonexistent disk fails safely but remembers the password;
    // every subsequent log line must be scrubbed before appendLog is emitted.
    QTemporaryFile source;
    check(source.open(), "temp source file for override");
    source.write("fake squashfs for validation-only test");
    source.close();
    qputenv("MATINSTALL_SOURCE", source.fileName().toUtf8());
    mat::InstallBackend backend;
    QStringList lines;
    QObject::connect(&backend, &mat::InstallBackend::appendLog, [&](const QString &line) {
        lines.append(line);
    });
    const bool planned = backend.plan("materialized", "tester", "supersecret123",
                                      "/dev/matinstall-nonexistent-test-disk", "ext4");
    check(!planned, "plan against nonexistent disk fails safely");
    check(!backend.planError().isEmpty(), "plan failure reports a reason");
    check(!backend.hasPlan(), "failed plan is not usable");
    backend.handleLogLine("chpasswd: supersecret123 appeared in tool output");
    backend.handleLogLine("plain diagnostic line");
    check(lines.size() == 2, "appendLog emitted for each line");
    if (lines.size() == 2) {
        check(!lines[0].contains("supersecret123"), "password redacted in appendLog signal");
        check(lines[0].contains("<redacted>"), "redaction marker present");
        check(lines[1] == "plain diagnostic line", "non-secret lines unchanged");
    }
    check(!backend.logText().contains("supersecret123"), "password redacted in logText property");
    check(mat::InstallBackend::redactSecret("line", "") == "line", "empty secret is a no-op");
    qunsetenv("MATINSTALL_SOURCE");
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("matinstall-test"));
    testDiskFiltering();
    testLiveMountpoints();
    testFirmwareFallback();
    testSizeFormatting();
    testInstallGates();
    testAnswerValidation();
    testDryRunPlanRedaction();
    testLogSignalRedaction();
    if (failures > 0) {
        qCritical() << failures << "installer backend test(s) failed";
        return 1;
    }
    qInfo() << "Installer backend tests passed";
    return 0;
}