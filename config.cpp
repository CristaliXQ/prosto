#include "config.h"
#include <shlwapi.h>
#include <shlobj.h>

std::wstring GetExePath() {
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(NULL, buf, MAX_PATH);
    return std::wstring(buf);
}


std::wstring FormatHotkeyName(UINT vk, UINT mod) {
    std::wstring res;
    if (mod & MOD_CONTROL) res += L"Ctrl + ";
    if (mod & MOD_ALT) res += L"Alt + ";
    if (mod & MOD_SHIFT) res += L"Shift + ";
    if (mod & MOD_WIN) res += L"Win + ";

    if (vk == VK_SNAPSHOT) {
        res += L"PrintScreen";
    } else if (vk >= VK_F1 && vk <= VK_F24) {
        res += L"F" + std::to_wstring(vk - VK_F1 + 1);
    } else if (vk >= 'A' && vk <= 'Z') {
        res += (wchar_t)vk;
    } else if (vk >= '0' && vk <= '9') {
        res += (wchar_t)vk;
    } else if (vk == VK_INSERT) {
        res += L"Insert";
    } else if (vk == VK_DELETE) {
        res += L"Delete";
    } else if (vk == VK_PAUSE) {
        res += L"Pause";
    } else if (vk == VK_HOME) {
        res += L"Home";
    } else if (vk == VK_END) {
        res += L"End";
    } else if (vk == VK_PRIOR) {
        res += L"PageUp";
    } else if (vk == VK_NEXT) {
        res += L"PageDown";
    } else if (vk == VK_SPACE) {
        res += L"Space";
    } else {
        wchar_t name[64] = {0};
        UINT scanCode = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
        if (GetKeyNameTextW((LONG)(scanCode << 16), name, 64) > 0) {
            res += name;
        } else {
            res += L"Key(" + std::to_wstring(vk) + L")";
        }
    }
    return res;
}

void LoadConfig(AppConfig& cfg) {
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Prosto", 0, KEY_READ, &hKey) != ERROR_SUCCESS) return;

    DWORD dw = 0, sz = sizeof(dw);
    if (RegQueryValueExW(hKey, L"lang", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.lang = (dw == 1) ? Lang::EN : Lang::RU;
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"hotkeyVk", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.hotkeyVk = dw;
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"hotkeyMod", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.hotkeyMod = dw;
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"autoCopy", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.autoCopy = (dw != 0);
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"showWindowAfterSnip", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.showWindowAfterSnip = (dw != 0);
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"playSound", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.playSound = (dw != 0);
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"minimizeToTray", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.minimizeToTray = (dw != 0);
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"showTrayIcon", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.showTrayIcon = (dw != 0);
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"startHidden", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.startHidden = (dw != 0);
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"runAtStartup", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.runAtStartup = (dw != 0);
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"disableWindowsSnipping", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.disableWindowsSnipping = (dw != 0);
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"snipMode", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.snipMode = (int)dw;
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"snipDelay", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.snipDelay = (int)dw;
    sz = sizeof(dw); if (RegQueryValueExW(hKey, L"autoSave", NULL, NULL, (BYTE*)&dw, &sz) == ERROR_SUCCESS) cfg.autoSave = (dw != 0);

    wchar_t nameBuf[64] = {0};
    DWORD nameSz = sizeof(nameBuf);
    if (RegQueryValueExW(hKey, L"hotkeyName", NULL, NULL, (BYTE*)nameBuf, &nameSz) == ERROR_SUCCESS) cfg.hotkeyName = nameBuf;

    wchar_t pathBuf[MAX_PATH] = {0};
    DWORD pathSz = sizeof(pathBuf);
    if (RegQueryValueExW(hKey, L"savePath", NULL, NULL, (BYTE*)pathBuf, &pathSz) == ERROR_SUCCESS) {
        cfg.savePath = pathBuf;
    }

    if (cfg.savePath.empty()) {
        wchar_t myPics[MAX_PATH] = {0};
        if (SHGetFolderPathW(NULL, CSIDL_MYPICTURES, NULL, 0, myPics) == S_OK) {
            cfg.savePath = std::wstring(myPics) + L"\\Screenshots";
        }
    }

    RegCloseKey(hKey);
}

void SaveConfig(const AppConfig& cfg) {
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Prosto", 0, NULL, 0, KEY_SET_VALUE, NULL, &hKey, NULL) != ERROR_SUCCESS) return;

    auto setDw = [&](const wchar_t* name, DWORD v) {
        RegSetValueExW(hKey, name, 0, REG_DWORD, (const BYTE*)&v, sizeof(v));
    };

    setDw(L"lang", (cfg.lang == Lang::EN) ? 1 : 0);
    setDw(L"hotkeyVk", cfg.hotkeyVk);
    setDw(L"hotkeyMod", cfg.hotkeyMod);
    setDw(L"autoCopy", cfg.autoCopy ? 1 : 0);
    setDw(L"showWindowAfterSnip", cfg.showWindowAfterSnip ? 1 : 0);
    setDw(L"playSound", cfg.playSound ? 1 : 0);
    setDw(L"minimizeToTray", cfg.minimizeToTray ? 1 : 0);
    setDw(L"showTrayIcon", cfg.showTrayIcon ? 1 : 0);
    setDw(L"startHidden", cfg.startHidden ? 1 : 0);
    setDw(L"runAtStartup", cfg.runAtStartup ? 1 : 0);
    setDw(L"disableWindowsSnipping", cfg.disableWindowsSnipping ? 1 : 0);
    setDw(L"snipMode", (DWORD)cfg.snipMode);
    setDw(L"snipDelay", (DWORD)cfg.snipDelay);
    setDw(L"autoSave", cfg.autoSave ? 1 : 0);

    RegSetValueExW(hKey, L"hotkeyName", 0, REG_SZ, (const BYTE*)cfg.hotkeyName.c_str(), (DWORD)((cfg.hotkeyName.length() + 1) * sizeof(wchar_t)));
    RegSetValueExW(hKey, L"savePath", 0, REG_SZ, (const BYTE*)cfg.savePath.c_str(), (DWORD)((cfg.savePath.length() + 1) * sizeof(wchar_t)));

    RegCloseKey(hKey);
}

void ApplyStartupRegistry(bool enable) {
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        if (enable) {
            std::wstring exe = L"\"" + GetExePath() + L"\" --autostart";
            RegSetValueExW(hKey, L"Prosto", 0, REG_SZ, (const BYTE*)exe.c_str(), (DWORD)((exe.length() + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(hKey, L"Prosto");
        }
        RegCloseKey(hKey);
    }
}

void ApplyWindowsSnippingOverride(bool disable) {
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Keyboard", 0, NULL, 0, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        DWORD val = disable ? 0 : 1;
        RegSetValueExW(hKey, L"PrintScreenKeyForSnippingEnabled", 0, REG_DWORD, (const BYTE*)&val, sizeof(DWORD));
        RegCloseKey(hKey);
    }
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"Keyboard", SMTO_ABORTIFHUNG, 100, NULL);
}
