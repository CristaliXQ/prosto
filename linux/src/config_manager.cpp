#include "config_manager.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>
#include <QCoreApplication>

QString ConfigManager::getConfigDir() {
    QString configBase = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    QDir dir(configBase);
    dir.mkpath("prosto");
    return dir.filePath("prosto");
}

QString ConfigManager::getConfigFilePath() {
    return QDir(getConfigDir()).filePath("config.json");
}

QString ConfigManager::getDefaultScreenshotsDir() {
    QString picDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (picDir.isEmpty()) {
        picDir = QDir::homePath();
    }
    QDir dir(picDir);
    dir.mkpath("Screenshots");
    return dir.filePath("Screenshots");
}

void ConfigManager::loadConfig(AppConfig& cfg) {
    if (cfg.savePath.isEmpty()) {
        cfg.savePath = getDefaultScreenshotsDir();
    }

    QFile file(getConfigFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) return;

    QJsonObject obj = doc.object();
    if (obj.contains("lang")) {
        cfg.lang = (obj["lang"].toString() == "en") ? Lang::EN : Lang::RU;
    }
    if (obj.contains("hotkey")) cfg.hotkey = obj["hotkey"].toString();
    if (obj.contains("autoCopy")) cfg.autoCopy = obj["autoCopy"].toBool();
    if (obj.contains("showWindowAfterSnip")) cfg.showWindowAfterSnip = obj["showWindowAfterSnip"].toBool();
    if (obj.contains("playSound")) cfg.playSound = obj["playSound"].toBool();
    if (obj.contains("minimizeToTray")) cfg.minimizeToTray = obj["minimizeToTray"].toBool();
    if (obj.contains("showTrayIcon")) cfg.showTrayIcon = obj["showTrayIcon"].toBool();
    if (obj.contains("startHidden")) cfg.startHidden = obj["startHidden"].toBool();
    if (obj.contains("runAtStartup")) cfg.runAtStartup = obj["runAtStartup"].toBool();
    if (obj.contains("interceptPrintScreen")) cfg.interceptPrintScreen = obj["interceptPrintScreen"].toBool();
    if (obj.contains("snipMode")) cfg.snipMode = obj["snipMode"].toInt();
    if (obj.contains("snipDelay")) cfg.snipDelay = obj["snipDelay"].toInt();
    if (obj.contains("autoSave")) cfg.autoSave = obj["autoSave"].toBool();
    if (obj.contains("savePath")) {
        QString p = obj["savePath"].toString();
        if (!p.isEmpty()) cfg.savePath = p;
    }
}

void ConfigManager::saveConfig(const AppConfig& cfg) {
    QJsonObject obj;
    obj["lang"] = (cfg.lang == Lang::EN) ? "en" : "ru";
    obj["hotkey"] = cfg.hotkey;
    obj["autoCopy"] = cfg.autoCopy;
    obj["showWindowAfterSnip"] = cfg.showWindowAfterSnip;
    obj["playSound"] = cfg.playSound;
    obj["minimizeToTray"] = cfg.minimizeToTray;
    obj["showTrayIcon"] = cfg.showTrayIcon;
    obj["startHidden"] = cfg.startHidden;
    obj["runAtStartup"] = cfg.runAtStartup;
    obj["interceptPrintScreen"] = cfg.interceptPrintScreen;
    obj["snipMode"] = cfg.snipMode;
    obj["snipDelay"] = cfg.snipDelay;
    obj["autoSave"] = cfg.autoSave;
    obj["savePath"] = cfg.savePath;

    QJsonDocument doc(obj);
    QFile file(getConfigFilePath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
    }

    applyAutostart(cfg.runAtStartup);
}

void ConfigManager::applyAutostart(bool enable) {
    QString configBase = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    QDir autostartDir(configBase + "/autostart");
    autostartDir.mkpath(".");
    QString desktopPath = autostartDir.filePath("prosto.desktop");

    if (!enable) {
        if (QFile::exists(desktopPath)) {
            QFile::remove(desktopPath);
        }
        return;
    }

    QFile file(desktopPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        QString appPath = QCoreApplication::applicationFilePath();
        out << "[Desktop Entry]\n"
            << "Type=Application\n"
            << "Name=Prosto\n"
            << "Comment=Snipping Tool\n"
            << "Exec=" << appPath << " --tray\n"
            << "Icon=prosto\n"
            << "Terminal=false\n"
            << "Categories=Utility;Graphics;\n"
            << "X-GNOME-Autostart-enabled=true\n";
        file.close();
    }
}

bool ConfigManager::isAutostartEnabled() {
    QString configBase = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    QString desktopPath = configBase + "/autostart/prosto.desktop";
    return QFile::exists(desktopPath);
}
