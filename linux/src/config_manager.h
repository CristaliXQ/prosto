#pragma once
#include <QString>
#include "i18n.h"

struct AppConfig {
    Lang lang = Lang::RU;
    QString hotkey = "Print";
    bool autoCopy = true;
    bool showWindowAfterSnip = true;
    bool playSound = true;
    bool minimizeToTray = true;
    bool showTrayIcon = true;
    bool startHidden = false;
    bool runAtStartup = true;
    bool interceptPrintScreen = true;
    int snipMode = 0; // 0 = Rect, 1 = Full
    int snipDelay = 0; // 0, 3, 5, 10
    bool autoSave = false;
    QString savePath = "";
};

class ConfigManager {
public:
    static QString getConfigDir();
    static QString getConfigFilePath();
    static QString getDefaultScreenshotsDir();
    static void loadConfig(AppConfig& cfg);
    static void saveConfig(const AppConfig& cfg);
    static void applyAutostart(bool enable);
    static bool isAutostartEnabled();
};
