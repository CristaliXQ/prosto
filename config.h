#pragma once
#include <windows.h>
#include <string>
#include "i18n.h"

struct AppConfig {
    Lang lang = Lang::RU;
    UINT hotkeyVk = VK_SNAPSHOT;
    UINT hotkeyMod = 0;
    std::wstring hotkeyName = L"PrintScreen";
    bool autoCopy = true;
    bool showWindowAfterSnip = true;
    bool playSound = true;
    bool minimizeToTray = true;
    bool showTrayIcon = true;
    bool startHidden = false;
    bool runAtStartup = true;
    bool disableWindowsSnipping = true;
    int snipMode = 0;
    int snipDelay = 0;
    bool autoSave = false;
    std::wstring savePath = L"";
};

std::wstring GetExePath();
void LoadConfig(AppConfig& cfg);
void SaveConfig(const AppConfig& cfg);
void ApplyStartupRegistry(bool enable);
void ApplyWindowsSnippingOverride(bool disable);
std::wstring FormatHotkeyName(UINT vk, UINT mod);
