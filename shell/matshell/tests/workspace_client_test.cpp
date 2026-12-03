#include <QtTest>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "workspace_client.hpp"

namespace {

/// Writes an executable stub CLI used to exercise the real QProcess path
/// without a compositor. It is stateful so polling agrees with switches.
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

const QByteArray statefulStub =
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

class WorkspaceClientTest : public QObject {
    Q_OBJECT
private slots:
    void parseStatusAcceptsContract();
    void parseStatusRejectsMalformed();
    void parseWorkspaceReply();
    void pollsAndSwitchesViaCli();
    void degradesWhenCliMissing();
};

void WorkspaceClientTest::parseStatusAcceptsContract()
{
    int current = -1, count = 0;
    QVERIFY(mat::WorkspaceClient::parseStatus(QStringLiteral("ok current=1 count=4"), current, count));
    QCOMPARE(current, 1);
    QCOMPARE(count, 4);
    QVERIFY(mat::WorkspaceClient::parseStatus(QStringLiteral("ok current=0 count=1"), current, count));
    QCOMPARE(current, 0);
    QCOMPARE(count, 1);
    QVERIFY(mat::WorkspaceClient::parseStatus(QStringLiteral("  ok   current=3   count=4  "), current, count));
    QCOMPARE(current, 3);
    QCOMPARE(count, 4);
}

void WorkspaceClientTest::parseStatusRejectsMalformed()
{
    int current = -1, count = 0;
    const QStringList bad = {
        QStringLiteral(""),
        QStringLiteral("err compositor unreachable"),
        QStringLiteral("ok current=4 count=4"),   // current must be < count
        QStringLiteral("ok current=-1 count=4"),
        QStringLiteral("ok current=0 count=0"),
        QStringLiteral("ok current=x count=4"),
        QStringLiteral("ok current=1 count=y"),
        QStringLiteral("ok count=4 current=1"),   // contract order is fixed
        QStringLiteral("ok current=1"),
        QStringLiteral("ok current=1 count=4 extra"),
    };
    for (const QString &line : bad)
        QVERIFY2(!mat::WorkspaceClient::parseStatus(line, current, count), qPrintable(line));
}

void WorkspaceClientTest::parseWorkspaceReply()
{
    int workspace = -1;
    QVERIFY(mat::WorkspaceClient::parseWorkspace(QStringLiteral("ok workspace=2"), workspace));
    QCOMPARE(workspace, 2);
    QVERIFY(mat::WorkspaceClient::parseWorkspace(QStringLiteral("ok workspace=0"), workspace));
    QCOMPARE(workspace, 0);
    QVERIFY(!mat::WorkspaceClient::parseWorkspace(QStringLiteral("ok launched"), workspace));
    QVERIFY(!mat::WorkspaceClient::parseWorkspace(QStringLiteral("err nope"), workspace));
    QVERIFY(!mat::WorkspaceClient::parseWorkspace(QStringLiteral("ok workspace=-1"), workspace));
    QVERIFY(!mat::WorkspaceClient::parseWorkspace(QStringLiteral("ok workspace=x"), workspace));
}

void WorkspaceClientTest::pollsAndSwitchesViaCli()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString stubPath = dir.filePath(QStringLiteral("matcompctl"));
    const QString statePath = dir.filePath(QStringLiteral("state"));
    const QString logPath = dir.filePath(QStringLiteral("calls.log"));
    QVERIFY(writeStub(stubPath, statefulStub));
    QFile state(statePath);
    QVERIFY(state.open(QIODevice::WriteOnly));
    state.write("1");
    state.close();
    const QByteArray oldPath = qgetenv("PATH");
    qputenv("PATH", dir.path().toUtf8() + ":" + oldPath);
    qputenv("MAT_TEST_WS_STATE", statePath.toUtf8());
    qputenv("MAT_TEST_WS_LOG", logPath.toUtf8());

    mat::WorkspaceClient client;
    QSignalSpy availableSpy(&client, &mat::WorkspaceClient::availableChanged);
    QSignalSpy currentSpy(&client, &mat::WorkspaceClient::currentChanged);
    QTRY_VERIFY_WITH_TIMEOUT(client.available(), 3000);
    QCOMPARE(client.current(), 1);
    QCOMPARE(client.count(), 4);
    QVERIFY(availableSpy.count() >= 1);
    QVERIFY(currentSpy.count() >= 1);

    client.switchTo(3);
    QTRY_COMPARE_WITH_TIMEOUT(client.current(), 3, 3000);
    client.next(); // (3 + 1) % 4 = 0
    QTRY_COMPARE_WITH_TIMEOUT(client.current(), 0, 3000);
    client.prev(); // (0 + 3) % 4 = 3
    QTRY_COMPARE_WITH_TIMEOUT(client.current(), 3, 3000);
    // A further poll must agree with the switched state, not revert it.
    QTest::qWait(1200);
    QCOMPARE(client.current(), 3);
    QVERIFY(client.available());

    QFile log(logPath);
    QVERIFY(log.open(QIODevice::ReadOnly));
    const QByteArray calls = log.readAll();
    QVERIFY(calls.contains("status"));
    QVERIFY(calls.contains("workspace 3"));
    QVERIFY(calls.contains("next"));
    QVERIFY(calls.contains("prev"));
    qputenv("PATH", oldPath);
}

void WorkspaceClientTest::degradesWhenCliMissing()
{
    QTemporaryDir dir; // empty: no matcompctl anywhere on PATH
    QVERIFY(dir.isValid());
    const QByteArray oldPath = qgetenv("PATH");
    qputenv("PATH", dir.path().toUtf8());
    {
        mat::WorkspaceClient client;
        QTest::qWait(1200); // more than one poll interval
        QVERIFY(!client.available());
        QCOMPARE(client.current(), -1);
        QCOMPARE(client.count(), 0);
        client.switchTo(0);
        client.next();
        client.prev();
        QTest::qWait(200);
        QVERIFY(!client.available());
    }
    qputenv("PATH", oldPath);
}

QTEST_GUILESS_MAIN(WorkspaceClientTest)
#include "workspace_client_test.moc"