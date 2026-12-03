#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>

#include "install_backend.hpp"
#include "matinstall/installer.hpp"
#include "matinstall/json.hpp"
#include "matinstall/process.hpp"

namespace {

// Private worker mode, only ever spawned by install() after the explicit erase
// confirmation (directly when already root, through sudo otherwise). It runs
// the real matinstall-core engine and streams every redacted step log line to
// stdout, followed by one MATINSTALL-RESULT JSON line. No QML, no secrets in
// argv: the answer travels in a private 0600 file removed by the parent.
int runInstallWorker(int argc, char **argv)
{
    if (argc != 4 || std::strcmp(argv[3], "--i-understand-this-erases-data") != 0) {
        std::cerr << "usage: matinstall --install-worker ANSWER.json --i-understand-this-erases-data\n";
        return 64;
    }
    const auto emitResult = [](bool success, const std::string &message, const std::string &logFile) {
        matinstall::json::Value result = matinstall::json::Value::object();
        result.set("success", success);
        result.set("message", message);
        result.set("log_file", logFile);
        std::cout << "MATINSTALL-RESULT " << matinstall::json::stringify(result, 0) << "\n";
        std::cout.flush();
    };
    try {
        const matinstall::Answer answer = matinstall::load_answer(argv[2]);
        const std::string secret = answer.password;
        const auto redact = [&secret](std::string line) {
            if (!secret.empty()) {
                std::string::size_type pos = 0;
                while ((pos = line.find(secret, pos)) != std::string::npos) {
                    line.replace(pos, secret.size(), "<redacted>");
                    pos += std::strlen("<redacted>");
                }
            }
            return line;
        };
        const auto observer = [&redact](const std::string &line) {
            std::cout << redact(line) << "\n";
            std::cout.flush();
        };
        matinstall::SystemProcessRunner runner;
        const matinstall::ExecutionReport report =
            matinstall::execute_installation(answer, true, runner, {}, observer);
        const std::string message = report.success
            ? "Installation completed successfully. You can reboot into the installed system."
            : report.error;
        emitResult(report.success, redact(message), report.log_file);
        return report.success ? 0 : 1;
    } catch (const std::exception &error) {
        emitResult(false, error.what(), {});
        return 2;
    }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc >= 2 && std::strcmp(argv[1], "--install-worker") == 0) {
        return runInstallWorker(argc, argv);
    }
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("matinstall"));
    mat::InstallBackend backend;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("installer"), &backend);
    engine.load(QUrl(QStringLiteral("qrc:/matinstall/Main.qml")));
    if (engine.rootObjects().isEmpty()) return 1;
    // The live session routes app stderr to the serial console; VM acceptance
    // gates on this exact line.
    std::fprintf(stderr, "matinstall: wizard started (live mode)\n");
    std::fflush(stderr);
    return app.exec();
}