#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QLocalServer>
#include <QLocalSocket>
#include <QDir>
#include "app_window.h"
#include "config_manager.h"
#include "icon_helper.h"

const QString SOCKET_NAME = "prosto_snipper_ipc_socket";

int main(int argc, char* argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    app.setApplicationName("Prosto");
    app.setApplicationDisplayName("Prosto - Ножницы");
    app.setApplicationVersion("2.1.0");
    app.setWindowIcon(IconHelper::createAppIcon(64));

    QCommandLineParser parser;
    parser.setApplicationDescription("Prosto - Fast & Lightweight Snipping Tool for Linux");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption optSnip(QStringList() << "s" << "snip", "Trigger immediate rectangular screen snip");
    QCommandLineOption optSnipFull(QStringList() << "f" << "snip-full", "Trigger immediate full-screen snip");
    QCommandLineOption optSettings("settings", "Open settings dialog");
    QCommandLineOption optShow("show", "Show main application window");
    QCommandLineOption optTray("tray", "Start minimized to system tray");
    QCommandLineOption optQuit("quit", "Quit running Prosto instance");

    parser.addOption(optSnip);
    parser.addOption(optSnipFull);
    parser.addOption(optSettings);
    parser.addOption(optShow);
    parser.addOption(optTray);
    parser.addOption(optQuit);
    parser.process(app);

    // 1. Try sending command to an existing running instance via local socket
    {
        QLocalSocket socket;
        socket.connectToServer(SOCKET_NAME);
        if (socket.waitForConnected(300)) {
            QString command = "SHOW";
            if (parser.isSet(optSnip)) command = "SNIP_RECT";
            else if (parser.isSet(optSnipFull)) command = "SNIP_FULL";
            else if (parser.isSet(optSettings)) command = "SETTINGS";
            else if (parser.isSet(optQuit)) command = "QUIT";

            socket.write(command.toUtf8());
            socket.waitForBytesWritten(500);
            return 0; // Successfully delegated to active instance!
        }
    }

    // 2. Start primary instance
    QLocalServer::removeServer(SOCKET_NAME);
    QLocalServer server;
    if (!server.listen(SOCKET_NAME)) {
        // Continue even if socket creation fails
    }

    AppConfig cfg;
    ConfigManager::loadConfig(cfg);

    AppWindow window(cfg);

    // Wire up IPC listener
    QObject::connect(&server, &QLocalServer::newConnection, [&]() {
        QLocalSocket* client = server.nextPendingConnection();
        if (!client) return;
        QObject::connect(client, &QLocalSocket::readyRead, [&window, &app, client]() {
            QByteArray cmd = client->readAll().trimmed();
            if (cmd == "SNIP_RECT") {
                window.triggerSnip(0, 0);
            } else if (cmd == "SNIP_FULL") {
                window.triggerSnip(1, 0);
            } else if (cmd == "SETTINGS") {
                window.showSettings();
            } else if (cmd == "SHOW") {
                window.show();
                window.raise();
                window.activateWindow();
            } else if (cmd == "QUIT") {
                app.quit();
            }
        });
    });

    if (parser.isSet(optSnip)) {
        window.triggerSnip(0, 0);
    } else if (parser.isSet(optSnipFull)) {
        window.triggerSnip(1, 0);
    } else if (parser.isSet(optSettings)) {
        window.show();
        window.showSettings();
    } else if (!parser.isSet(optTray) && !cfg.startHidden) {
        window.show();
    }

    return app.exec();
}
