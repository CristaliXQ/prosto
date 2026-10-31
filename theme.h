#pragma once
#include <windows.h>
#include <dwmapi.h>
#include <uxtheme.h>

typedef enum PreferredAppMode {
    Default,
    AllowDark,
    ForceDark,
    ForceLight,
    Max
} PreferredAppMode;

typedef PreferredAppMode (WINAPI *fnSetPreferredAppMode)(PreferredAppMode appMode);
typedef BOOL (WINAPI *fnAllowDarkModeForWindow)(HWND hWnd, BOOL allow);
typedef void (WINAPI *fnFlushMenuThemes)();

inline void InitAppDarkMode() {
    HMODULE hUxTheme = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (hUxTheme) {
        fnSetPreferredAppMode setPreferredAppMode = (fnSetPreferredAppMode)GetProcAddress(hUxTheme, MAKEINTRESOURCEA(135));
        if (setPreferredAppMode) setPreferredAppMode(ForceDark);
        fnFlushMenuThemes flushMenuThemes = (fnFlushMenuThemes)GetProcAddress(hUxTheme, MAKEINTRESOURCEA(136));
        if (flushMenuThemes) flushMenuThemes();
    }
}

inline void ApplyWindowDarkMode(HWND hWnd) {
    BOOL dark = TRUE;
    DwmSetWindowAttribute(hWnd, 20, &dark, sizeof(dark));
    DwmSetWindowAttribute(hWnd, 19, &dark, sizeof(dark));
    BOOL disableTransitions = TRUE;
    DwmSetWindowAttribute(hWnd, DWMWA_TRANSITIONS_FORCEDISABLED, &disableTransitions, sizeof(disableTransitions));
    SetWindowTheme(hWnd, L"DarkMode_Explorer", NULL);
}
