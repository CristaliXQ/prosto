#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <ctime>
#include <string>
#include <vector>
#include <algorithm>

#include "config.h"
#include "i18n.h"
#include "theme.h"
#include "capture.h"
#include "overlay.h"
#include "settings_dialog.h"
#include "installer.h"

#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

#define WM_APP_TRIGGER_SNIP (WM_APP + 1)
#define WM_APP_TRAY         (WM_APP + 2)
#define WM_APP_WAKE_UP      (WM_APP + 3)

#define ID_BTN_NEW          201
#define ID_BTN_MODE         202
#define ID_BTN_DELAY        203
#define ID_BTN_COPY         204
#define ID_BTN_SAVE         205
#define ID_BTN_SETTINGS     206
#define ID_BTN_CLEAR        207

#define ID_TRAY_NEW         301
#define ID_TRAY_SHOW        302
#define ID_TRAY_SETTINGS    303
#define ID_TRAY_EXIT        304

#define ID_TIMER_DELAY      401

#define ID_MENU_MODE_RECT   501
#define ID_MENU_MODE_FULL   502

#define ID_MENU_DELAY_0     601
#define ID_MENU_DELAY_3     602
#define ID_MENU_DELAY_5     603
#define ID_MENU_DELAY_10    604



static AppConfig g_cfg;
static HWND s_hMainWnd = NULL;
static HHOOK s_hKeyboardHook = NULL;
static NOTIFYICONDATAW s_nid = {0};
static HICON s_hAppIcon = NULL;
static HBITMAP s_hCurrentBitmap = NULL;
static std::wstring s_statusMessage;
static int s_delayRemaining = 0;
static bool s_wasVisibleBeforeSnip = true;
static bool s_isSnipping = false;
static DWORD s_lastSnipTime = 0;

static HWND s_hBtnNew = NULL;
static HWND s_hBtnMode = NULL;
static HWND s_hBtnDelay = NULL;
static HWND s_hBtnCopy = NULL;
static HWND s_hBtnSave = NULL;
static HWND s_hBtnSettings = NULL;
static HWND s_hBtnClear = NULL;

static HFONT s_hFontMain = NULL;
static HFONT s_hFontBold = NULL;
static HFONT s_hFontTitle = NULL;

static HICON CreateAppIcon() {
    int size = 32;
    HDC hdc = GetDC(NULL);
    HDC hMemDC = CreateCompatibleDC(hdc);
    HBITMAP hColorBmp = CreateCompatibleBitmap(hdc, size, size);
    HBITMAP hMaskBmp = CreateBitmap(size, size, 1, 1, NULL);

    HBITMAP hOld = (HBITMAP)SelectObject(hMemDC, hColorBmp);
    Gdiplus::Graphics g(hMemDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    Gdiplus::SolidBrush bgBrush(Gdiplus::Color(255, 0, 120, 215));
    g.FillEllipse(&bgBrush, 2, 2, size - 4, size - 4);

    Gdiplus::Pen whitePen(Gdiplus::Color(255, 255, 255, 255), 2.2f);
    g.DrawLine(&whitePen, 9, 9, 23, 23);
    g.DrawLine(&whitePen, 23, 9, 9, 23);
    g.DrawEllipse(&whitePen, 7, 19, 6, 6);
    g.DrawEllipse(&whitePen, 19, 19, 6, 6);

    SelectObject(hMemDC, hOld);
    DeleteDC(hMemDC);
    ReleaseDC(NULL, hdc);

    ICONINFO ii = {0};
    ii.fIcon = TRUE;
    ii.hbmColor = hColorBmp;
    ii.hbmMask = hMaskBmp;
    HICON hIcon = CreateIconIndirect(&ii);

    DeleteObject(hColorBmp);
    DeleteObject(hMaskBmp);
    return hIcon;
}

static void UpdateMemoryWorkingSet() {
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

static std::wstring GetMemoryString() {
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        double mb = (double)pmc.WorkingSetSize / (1024.0 * 1024.0);
        wchar_t buf[64];
        swprintf(buf, 64, L"RAM: %.1f MB", mb);
        return std::wstring(buf);
    }
    return L"RAM: < 1 MB";
}

static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
        KBDLLHOOKSTRUCT* pKey = (KBDLLHOOKSTRUCT*)lParam;
        if (IsOverlayActive()) {
            if (pKey->vkCode == VK_ESCAPE) {
                CancelOverlaySnipping();
                return 1;
            }
            if (pKey->vkCode == VK_RETURN) {
                ConfirmOverlaySnipping();
                return 1;
            }
        }
        if (pKey->vkCode == g_cfg.hotkeyVk) {
            bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
            bool alt = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
            bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
            bool win = ((GetAsyncKeyState(VK_LWIN) & 0x8000) != 0) || ((GetAsyncKeyState(VK_RWIN) & 0x8000) != 0);

            bool reqCtrl = (g_cfg.hotkeyMod & MOD_CONTROL) != 0;
            bool reqAlt = (g_cfg.hotkeyMod & MOD_ALT) != 0;
            bool reqShift = (g_cfg.hotkeyMod & MOD_SHIFT) != 0;
            bool reqWin = (g_cfg.hotkeyMod & MOD_WIN) != 0;

            bool match = false;
            if (g_cfg.hotkeyMod == 0) {
                if (g_cfg.hotkeyVk == VK_SNAPSHOT) {
                    match = (!alt && !win);
                } else {
                    match = (!ctrl && !alt && !shift && !win);
                }
            } else {
                match = (reqCtrl == ctrl && reqAlt == alt && reqShift == shift && reqWin == win);
            }

            if (match) {
                if (s_isSnipping || IsOverlayActive()) {
                    CancelOverlaySnipping();
                    s_isSnipping = false;
                    return 1;
                }
                PostMessageW(s_hMainWnd, WM_APP_TRIGGER_SNIP, 0, 0);
                return 1;
            }
        }
    }
    return CallNextHookEx(s_hKeyboardHook, nCode, wParam, lParam);
}

static std::wstring GetCurrentModeText() {
    const Strings& str = GetStrings(g_cfg.lang);
    std::wstring t = L"⯆ ";
    t += (g_cfg.snipMode == 1) ? str.modeFullScreen : str.modeRect;
    return t;
}

static std::wstring GetCurrentDelayText() {
    const Strings& str = GetStrings(g_cfg.lang);
    std::wstring t = L"⯆ ";
    if (g_cfg.snipDelay == 3) t += str.delay3s;
    else if (g_cfg.snipDelay == 5) t += str.delay5s;
    else if (g_cfg.snipDelay == 10) t += str.delay10s;
    else t += str.delayNone;
    return t;
}

static void UpdateControlsText() {
    const Strings& str = GetStrings(g_cfg.lang);
    SetWindowTextW(s_hMainWnd, str.appTitle);
    SetWindowTextW(s_hBtnNew, str.btnNew);
    SetWindowTextW(s_hBtnCopy, str.btnCopy);
    SetWindowTextW(s_hBtnSave, str.btnSave);
    SetWindowTextW(s_hBtnSettings, str.btnSettings);
    SetWindowTextW(s_hBtnClear, str.btnClear);

    SetWindowTextW(s_hBtnMode, GetCurrentModeText().c_str());
    SetWindowTextW(s_hBtnDelay, GetCurrentDelayText().c_str());

    EnableWindow(s_hBtnCopy, s_hCurrentBitmap != NULL);
    EnableWindow(s_hBtnSave, s_hCurrentBitmap != NULL);
    EnableWindow(s_hBtnClear, s_hCurrentBitmap != NULL);

    InvalidateRect(s_hMainWnd, NULL, TRUE);
}

static void OnOverlayComplete(HBITMAP hCropped, bool canceled) {
    s_isSnipping = false;
    const Strings& str = GetStrings(g_cfg.lang);

    if (canceled || !hCropped) {
        s_statusMessage = str.statusCanceled;
        if (s_wasVisibleBeforeSnip) {
            ShowWindow(s_hMainWnd, SW_SHOW);
            ShowWindow(s_hMainWnd, SW_RESTORE);
            SetForegroundWindow(s_hMainWnd);
        } else {
            UpdateMemoryWorkingSet();
        }
        InvalidateRect(s_hMainWnd, NULL, TRUE);
        return;
    }

    if (s_hCurrentBitmap) {
        DeleteObject(s_hCurrentBitmap);
    }
    s_hCurrentBitmap = hCropped;

    BITMAP bm;
    GetObject(s_hCurrentBitmap, sizeof(bm), &bm);

    if (g_cfg.autoCopy) {
        CopyBitmapToClipboard(s_hMainWnd, s_hCurrentBitmap);
    }

    bool folderSaved = false;
    if (g_cfg.autoSave && !g_cfg.savePath.empty()) {
        SHCreateDirectoryExW(NULL, g_cfg.savePath.c_str(), NULL);
        time_t t = time(NULL);
        tm* lt = localtime(&t);
        wchar_t defName[MAX_PATH];
        swprintf(defName, MAX_PATH, L"Screenshot_%04d-%02d-%02d_%02d%02d%02d.png",
                 lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday,
                 lt->tm_hour, lt->tm_min, lt->tm_sec);
        std::wstring fullPath = g_cfg.savePath;
        if (!fullPath.empty() && fullPath.back() != L'\\' && fullPath.back() != L'/') {
            fullPath += L'\\';
        }
        fullPath += defName;
        if (SaveBitmapToFile(s_hCurrentBitmap, fullPath)) {
            folderSaved = true;
        }
    }

    if (g_cfg.playSound) {
        PlayCaptureSound();
    }

    if (folderSaved) {
        s_statusMessage = str.statusFolderSaved;
    } else {
        s_statusMessage = std::wstring(str.statusCopied) + L" (" + std::to_wstring(bm.bmWidth) + L" x " + std::to_wstring(bm.bmHeight) + L" px)";
    }

    EnableWindow(s_hBtnCopy, TRUE);
    EnableWindow(s_hBtnSave, TRUE);
    EnableWindow(s_hBtnClear, TRUE);

    if (g_cfg.showWindowAfterSnip || s_wasVisibleBeforeSnip) {
        ShowWindow(s_hMainWnd, SW_SHOW);
        ShowWindow(s_hMainWnd, SW_RESTORE);
        SetForegroundWindow(s_hMainWnd);
    } else {
        ShowWindow(s_hMainWnd, SW_HIDE);
        UpdateMemoryWorkingSet();
    }

    InvalidateRect(s_hMainWnd, NULL, TRUE);
}

static void ExecuteSnip() {
    if (IsOverlayActive()) {
        CancelOverlaySnipping();
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        DwmFlush();
    }

    if (IsWindowVisible(s_hMainWnd)) {
        s_wasVisibleBeforeSnip = true;
        SetWindowDisplayAffinity(s_hMainWnd, WDA_EXCLUDEFROMCAPTURE);
        ShowWindow(s_hMainWnd, SW_HIDE);
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        DwmFlush();
        Sleep(40);
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        DwmFlush();
    }

    ScreenRect vr = GetVirtualScreenRect();
    HBITMAP hFrozenBmp = CaptureScreen(vr);
    if (!hFrozenBmp) {
        s_isSnipping = false;
        if (s_wasVisibleBeforeSnip) {
            ShowWindow(s_hMainWnd, SW_SHOW);
            ShowWindow(s_hMainWnd, SW_RESTORE);
            SetForegroundWindow(s_hMainWnd);
        }
        return;
    }

    if (g_cfg.snipMode == 1) {
        OnOverlayComplete(hFrozenBmp, false);
    } else {
        StartOverlaySnipping(s_hMainWnd, g_cfg, OnOverlayComplete, hFrozenBmp);
    }
}

static void StartSnipProcess() {
    if (s_isSnipping || IsOverlayActive()) {
        CancelOverlaySnipping();
        s_isSnipping = false;
        return;
    }
    s_isSnipping = true;

    if (g_cfg.snipDelay > 0) {
        s_delayRemaining = g_cfg.snipDelay;
        s_wasVisibleBeforeSnip = IsWindowVisible(s_hMainWnd);
        if (s_wasVisibleBeforeSnip) {
            SetWindowDisplayAffinity(s_hMainWnd, WDA_EXCLUDEFROMCAPTURE);
            ShowWindow(s_hMainWnd, SW_HIDE);
        }
        SetTimer(s_hMainWnd, ID_TIMER_DELAY, 1000, NULL);
    } else {
        ExecuteSnip();
    }
}

static void SaveCurrentScreenshot() {
    if (!s_hCurrentBitmap) return;

    time_t t = time(NULL);
    tm* lt = localtime(&t);
    wchar_t defName[MAX_PATH];
    swprintf(defName, MAX_PATH, L"Screenshot_%04d-%02d-%02d_%02d%02d%02d.png",
             lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday,
             lt->tm_hour, lt->tm_min, lt->tm_sec);

    wchar_t filePath[MAX_PATH] = {0};
    wcscpy(filePath, defName);

    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = s_hMainWnd;
    ofn.lpstrFilter = GetStrings(g_cfg.lang).filterSave;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    if (!g_cfg.savePath.empty()) {
        ofn.lpstrInitialDir = g_cfg.savePath.c_str();
    }
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"png";

    if (GetSaveFileNameW(&ofn)) {
        if (SaveBitmapToFile(s_hCurrentBitmap, filePath)) {
            s_statusMessage = GetStrings(g_cfg.lang).statusSaved;
            InvalidateRect(s_hMainWnd, NULL, TRUE);
        }
    }
}

static void ShowModeMenu() {
    RECT rc;
    GetWindowRect(s_hBtnMode, &rc);
    HMENU hMenu = CreatePopupMenu();
    const Strings& str = GetStrings(g_cfg.lang);

    AppendMenuW(hMenu, (g_cfg.snipMode == 0 ? MF_CHECKED : MF_UNCHECKED) | MF_STRING, ID_MENU_MODE_RECT, str.modeRect);
    AppendMenuW(hMenu, (g_cfg.snipMode == 1 ? MF_CHECKED : MF_UNCHECKED) | MF_STRING, ID_MENU_MODE_FULL, str.modeFullScreen);

    SetForegroundWindow(s_hMainWnd);
    int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_TOPALIGN | TPM_LEFTALIGN, rc.left, rc.bottom + 2, 0, s_hMainWnd, NULL);
    DestroyMenu(hMenu);

    if (cmd == ID_MENU_MODE_RECT) {
        g_cfg.snipMode = 0;
        SaveConfig(g_cfg);
        UpdateControlsText();
    } else if (cmd == ID_MENU_MODE_FULL) {
        g_cfg.snipMode = 1;
        SaveConfig(g_cfg);
        UpdateControlsText();
    }
}

static void ShowDelayMenu() {
    RECT rc;
    GetWindowRect(s_hBtnDelay, &rc);
    HMENU hMenu = CreatePopupMenu();
    const Strings& str = GetStrings(g_cfg.lang);

    AppendMenuW(hMenu, (g_cfg.snipDelay == 0 ? MF_CHECKED : MF_UNCHECKED) | MF_STRING, ID_MENU_DELAY_0, str.delayNone);
    AppendMenuW(hMenu, (g_cfg.snipDelay == 3 ? MF_CHECKED : MF_UNCHECKED) | MF_STRING, ID_MENU_DELAY_3, str.delay3s);
    AppendMenuW(hMenu, (g_cfg.snipDelay == 5 ? MF_CHECKED : MF_UNCHECKED) | MF_STRING, ID_MENU_DELAY_5, str.delay5s);
    AppendMenuW(hMenu, (g_cfg.snipDelay == 10 ? MF_CHECKED : MF_UNCHECKED) | MF_STRING, ID_MENU_DELAY_10, str.delay10s);

    SetForegroundWindow(s_hMainWnd);
    int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_TOPALIGN | TPM_LEFTALIGN, rc.left, rc.bottom + 2, 0, s_hMainWnd, NULL);
    DestroyMenu(hMenu);

    if (cmd == ID_MENU_DELAY_0) {
        g_cfg.snipDelay = 0;
        SaveConfig(g_cfg);
        UpdateControlsText();
    } else if (cmd == ID_MENU_DELAY_3) {
        g_cfg.snipDelay = 3;
        SaveConfig(g_cfg);
        UpdateControlsText();
    } else if (cmd == ID_MENU_DELAY_5) {
        g_cfg.snipDelay = 5;
        SaveConfig(g_cfg);
        UpdateControlsText();
    } else if (cmd == ID_MENU_DELAY_10) {
        g_cfg.snipDelay = 10;
        SaveConfig(g_cfg);
        UpdateControlsText();
    }
}

static void UpdateTrayIconState() {
    if (g_cfg.showTrayIcon) {
        Shell_NotifyIconW(NIM_ADD, &s_nid);
    } else {
        Shell_NotifyIconW(NIM_DELETE, &s_nid);
    }
}

static void ShowTrayMenu() {
    POINT pt;
    GetCursorPos(&pt);
    HMENU hMenu = CreatePopupMenu();
    const Strings& str = GetStrings(g_cfg.lang);

    AppendMenuW(hMenu, MF_STRING, ID_TRAY_NEW, str.trayNew);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_SHOW, str.trayShow);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_SETTINGS, str.traySettings);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, str.trayExit);

    SetForegroundWindow(s_hMainWnd);
    TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_RIGHTALIGN, pt.x, pt.y, 0, s_hMainWnd, NULL);
    DestroyMenu(hMenu);
}

static LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        ChangeWindowMessageFilter(WM_APP_WAKE_UP, MSGFLT_ADD);
        ChangeWindowMessageFilter(WM_APP_TRIGGER_SNIP, MSGFLT_ADD);
        ApplyWindowDarkMode(hWnd);
        SetWindowDisplayAffinity(hWnd, WDA_EXCLUDEFROMCAPTURE);

        s_hFontMain = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        s_hFontBold = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        s_hFontTitle = CreateFontW(20, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

        s_hBtnNew = CreateWindowW(L"BUTTON", L"+ Создать", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 12, 10, 110, 34, hWnd, (HMENU)ID_BTN_NEW, NULL, NULL);
        s_hBtnMode = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 130, 10, 150, 34, hWnd, (HMENU)ID_BTN_MODE, NULL, NULL);
        s_hBtnDelay = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 288, 10, 140, 34, hWnd, (HMENU)ID_BTN_DELAY, NULL, NULL);

        s_hBtnCopy = CreateWindowW(L"BUTTON", L"Копировать", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 438, 10, 106, 34, hWnd, (HMENU)ID_BTN_COPY, NULL, NULL);
        s_hBtnSave = CreateWindowW(L"BUTTON", L"Сохранить", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 552, 10, 96, 34, hWnd, (HMENU)ID_BTN_SAVE, NULL, NULL);
        s_hBtnClear = CreateWindowW(L"BUTTON", L"Очистить", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 656, 10, 88, 34, hWnd, (HMENU)ID_BTN_CLEAR, NULL, NULL);
        s_hBtnSettings = CreateWindowW(L"BUTTON", L"⚙", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 752, 10, 42, 34, hWnd, (HMENU)ID_BTN_SETTINGS, NULL, NULL);

        UpdateControlsText();
        s_statusMessage = GetStrings(g_cfg.lang).statusReady;
        return 0;
    }

    case WM_SIZE: {
        if (wParam == SIZE_MINIMIZED && g_cfg.minimizeToTray && g_cfg.showTrayIcon) {
            ShowWindow(hWnd, SW_HIDE);
            UpdateMemoryWorkingSet();
            return 0;
        }
        int w = LOWORD(lParam);
        SetWindowPos(s_hBtnSettings, NULL, std::max(10, w - 54), 10, 42, 34, SWP_NOZORDER);
        SetWindowPos(s_hBtnClear, NULL, std::max(10, w - 148), 10, 88, 34, SWP_NOZORDER);
        InvalidateRect(hWnd, NULL, TRUE);
        return 0;
    }

    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
        HDC hdc = dis->hDC;
        RECT rc = dis->rcItem;
        bool isPressed = (dis->itemState & ODS_SELECTED) != 0;
        bool isDisabled = (dis->itemState & ODS_DISABLED) != 0;

        Gdiplus::Graphics g(hdc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

        INT rx = (INT)rc.left;
        INT ry = (INT)rc.top;
        INT rw = (INT)(rc.right - rc.left);
        INT rh = (INT)(rc.bottom - rc.top);

        if (dis->CtlID == ID_BTN_NEW) {
            Gdiplus::Color bgColor = isDisabled ? Gdiplus::Color(255, 60, 60, 60) :
                                    isPressed ? Gdiplus::Color(255, 0, 95, 175) :
                                    Gdiplus::Color(255, 0, 120, 215);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            SelectObject(hdc, s_hFontBold);
            DrawTextW(hdc, GetStrings(g_cfg.lang).btnNew, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else if (dis->CtlID == ID_BTN_SETTINGS) {
            Gdiplus::Color bgColor = isPressed ? Gdiplus::Color(255, 75, 75, 75) : Gdiplus::Color(255, 46, 46, 46);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);
            Gdiplus::Pen border(Gdiplus::Color(255, 70, 70, 70));
            g.DrawRectangle(&border, rx, ry, rw - 1, rh - 1);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(220, 220, 220));
            SelectObject(hdc, s_hFontBold);
            DrawTextW(hdc, L"⚙", -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else {
            Gdiplus::Color bgColor = isDisabled ? Gdiplus::Color(255, 36, 36, 36) :
                                    isPressed ? Gdiplus::Color(255, 70, 70, 70) :
                                    Gdiplus::Color(255, 46, 46, 46);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);

            Gdiplus::Pen border(isDisabled ? Gdiplus::Color(255, 48, 48, 48) : Gdiplus::Color(255, 68, 68, 68));
            g.DrawRectangle(&border, rx, ry, rw - 1, rh - 1);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, isDisabled ? RGB(110, 110, 110) : RGB(235, 235, 235));
            SelectObject(hdc, s_hFontMain);

            wchar_t wbuf[128] = {0};
            GetWindowTextW(dis->hwndItem, wbuf, 128);
            DrawTextW(hdc, wbuf, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        return TRUE;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_BTN_NEW) {
            StartSnipProcess();
        } else if (id == ID_BTN_MODE) {
            ShowModeMenu();
        } else if (id == ID_BTN_DELAY) {
            ShowDelayMenu();
        } else if (id == ID_BTN_COPY) {
            if (s_hCurrentBitmap) {
                CopyBitmapToClipboard(hWnd, s_hCurrentBitmap);
                s_statusMessage = GetStrings(g_cfg.lang).statusCopied;
                InvalidateRect(hWnd, NULL, TRUE);
            }
        } else if (id == ID_BTN_SAVE) {
            SaveCurrentScreenshot();
        } else if (id == ID_BTN_CLEAR) {
            if (s_hCurrentBitmap) {
                DeleteObject(s_hCurrentBitmap);
                s_hCurrentBitmap = NULL;
                EnableWindow(s_hBtnCopy, FALSE);
                EnableWindow(s_hBtnSave, FALSE);
                EnableWindow(s_hBtnClear, FALSE);
                s_statusMessage = GetStrings(g_cfg.lang).statusReady;
                InvalidateRect(hWnd, NULL, TRUE);
            }
        } else if (id == ID_BTN_SETTINGS || id == ID_TRAY_SETTINGS) {
            AppConfig oldCfg = g_cfg;
            if (ShowSettingsDialog(hWnd, g_cfg)) {
                if (oldCfg.showTrayIcon != g_cfg.showTrayIcon) {
                    UpdateTrayIconState();
                }
                if (oldCfg.runAtStartup != g_cfg.runAtStartup) {
                    ApplyStartupRegistry(g_cfg.runAtStartup);
                }
                if (oldCfg.disableWindowsSnipping != g_cfg.disableWindowsSnipping) {
                    ApplyWindowsSnippingOverride(g_cfg.disableWindowsSnipping);
                }
                UnregisterHotKey(hWnd, 100);
                UnregisterHotKey(hWnd, 101);
                UnregisterHotKey(hWnd, 102);
                UnregisterHotKey(hWnd, 103);
                RegisterHotKey(hWnd, 100, g_cfg.hotkeyMod | 0x4000, g_cfg.hotkeyVk);
                if (g_cfg.hotkeyMod == 0 && g_cfg.hotkeyVk == VK_SNAPSHOT) {
                    RegisterHotKey(hWnd, 101, MOD_SHIFT | 0x4000, VK_SNAPSHOT);
                    RegisterHotKey(hWnd, 102, MOD_CONTROL | 0x4000, VK_SNAPSHOT);
                    RegisterHotKey(hWnd, 103, MOD_SHIFT | MOD_CONTROL | 0x4000, VK_SNAPSHOT);
                }
                SaveConfig(g_cfg);
                UpdateControlsText();
            }
        } else if (id == ID_TRAY_NEW) {
            StartSnipProcess();
        } else if (id == ID_TRAY_SHOW) {
            ShowWindow(hWnd, SW_RESTORE);
            SetForegroundWindow(hWnd);
        } else if (id == ID_TRAY_EXIT) {
            DestroyWindow(hWnd);
        }
        return 0;
    }

    case WM_KEYDOWN: {
        bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        if (wParam == VK_F2 || (ctrl && (wParam == 'P' || wParam == VK_OEM_COMMA))) {
            SendMessageW(hWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_SETTINGS, 0), 0);
            return 0;
        }
        if (ctrl && wParam == 'N') {
            SendMessageW(hWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_NEW, 0), 0);
            return 0;
        }
        if (ctrl && wParam == 'C') {
            SendMessageW(hWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_COPY, 0), 0);
            return 0;
        }
        if (ctrl && wParam == 'S') {
            SendMessageW(hWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_SAVE, 0), 0);
            return 0;
        }
        if (wParam == VK_DELETE) {
            SendMessageW(hWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_CLEAR, 0), 0);
            return 0;
        }
        break;
    }

    case WM_TIMER: {
        if (wParam == ID_TIMER_DELAY) {
            s_delayRemaining--;
            if (s_delayRemaining <= 0) {
                KillTimer(hWnd, ID_TIMER_DELAY);
                ExecuteSnip();
            } else {
                const Strings& str = GetStrings(g_cfg.lang);
                wchar_t buf[64];
                swprintf(buf, 64, str.statusWait, s_delayRemaining);
                s_statusMessage = buf;
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
        return 0;
    }

    case WM_APP_TRIGGER_SNIP:
    case WM_HOTKEY: {
        DWORD now = GetTickCount();
        if (now - s_lastSnipTime < 400) {
            return 0;
        }
        s_lastSnipTime = now;
        if (s_isSnipping || IsOverlayActive()) {
            KillTimer(hWnd, ID_TIMER_DELAY);
            CancelOverlaySnipping();
            s_isSnipping = false;
            if (s_wasVisibleBeforeSnip) {
                ShowWindow(hWnd, SW_SHOW);
                ShowWindow(hWnd, SW_RESTORE);
                SetForegroundWindow(hWnd);
            }
            return 0;
        }
        StartSnipProcess();
        return 0;
    }

    case WM_APP_TRAY:
        if (lParam == WM_RBUTTONUP) {
            ShowTrayMenu();
        } else if (lParam == WM_LBUTTONDBLCLK || lParam == WM_LBUTTONUP) {
            ShowWindow(hWnd, SW_SHOW);
            ShowWindow(hWnd, SW_RESTORE);
            SetForegroundWindow(hWnd);
        }
        return 0;

    case WM_APP_WAKE_UP:
        ShowWindow(hWnd, SW_SHOW);
        ShowWindow(hWnd, SW_RESTORE);
        SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        SetWindowPos(hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        SetForegroundWindow(hWnd);
        SetActiveWindow(hWnd);
        SetFocus(hWnd);
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT clientRc;
        GetClientRect(hWnd, &clientRc);
        int cw = clientRc.right - clientRc.left;
        int ch = clientRc.bottom - clientRc.top;

        HDC hMemDC = CreateCompatibleDC(hdc);
        HBITMAP hMemBmp = CreateCompatibleBitmap(hdc, cw, ch);
        HBITMAP hOldBmp = (HBITMAP)SelectObject(hMemDC, hMemBmp);

        Gdiplus::Graphics g(hMemDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

        Gdiplus::SolidBrush topBarBg(Gdiplus::Color(255, 30, 30, 30));
        g.FillRectangle(&topBarBg, 0, 0, cw, 54);

        Gdiplus::Pen sepPen(Gdiplus::Color(255, 48, 48, 48));
        g.DrawLine(&sepPen, 0, 54, cw, 54);

        int canvasY = 55;
        int footerH = 28;
        int canvasH = std::max(10, ch - canvasY - footerH);

        Gdiplus::SolidBrush canvasBg(Gdiplus::Color(255, 20, 20, 20));
        g.FillRectangle(&canvasBg, 0, canvasY, cw, canvasH);

        if (s_hCurrentBitmap) {
            BITMAP bm;
            GetObject(s_hCurrentBitmap, sizeof(bm), &bm);

            double scaleX = (double)(cw - 32) / (double)bm.bmWidth;
            double scaleY = (double)(canvasH - 32) / (double)bm.bmHeight;
            double scale = std::min(1.0, std::min(scaleX, scaleY));

            int drawW = (int)(bm.bmWidth * scale);
            int drawH = (int)(bm.bmHeight * scale);
            int drawX = (cw - drawW) / 2;
            int drawY = canvasY + (canvasH - drawH) / 2;

            Gdiplus::SolidBrush shadowBr(Gdiplus::Color(100, 0, 0, 0));
            g.FillRectangle(&shadowBr, drawX + 3, drawY + 3, drawW, drawH);

            Gdiplus::Bitmap bmp(s_hCurrentBitmap, NULL);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
            g.DrawImage(&bmp, drawX, drawY, drawW, drawH);

            Gdiplus::Pen imgBorder(Gdiplus::Color(255, 60, 60, 60));
            g.DrawRectangle(&imgBorder, drawX, drawY, drawW, drawH);
        } else {
            const Strings& str = GetStrings(g_cfg.lang);

            int centerY = canvasY + canvasH / 2 - 30;

            Gdiplus::SolidBrush circleBg(Gdiplus::Color(255, 34, 34, 34));
            g.FillEllipse(&circleBg, cw / 2 - 36, centerY - 50, 72, 72);

            Gdiplus::Pen camPen(Gdiplus::Color(255, 0, 120, 215), 2.5f);
            g.DrawRectangle(&camPen, cw / 2 - 20, centerY - 32, 40, 28);
            g.DrawEllipse(&camPen, cw / 2 - 10, centerY - 24, 18, 18);

            SetBkMode(hMemDC, TRANSPARENT);
            SelectObject(hMemDC, s_hFontTitle);
            SetTextColor(hMemDC, RGB(235, 235, 235));
            RECT titleRc = {0, centerY + 32, cw, centerY + 62};
            DrawTextW(hMemDC, str.placeholderTitle, -1, &titleRc, DT_CENTER | DT_SINGLELINE);

            SelectObject(hMemDC, s_hFontMain);
            SetTextColor(hMemDC, RGB(150, 150, 150));
            RECT subRc = {0, centerY + 64, cw, centerY + 88};
            DrawTextW(hMemDC, str.placeholderSub, -1, &subRc, DT_CENTER | DT_SINGLELINE);

            std::wstring keyPill = L"[ " + g_cfg.hotkeyName + L" ]";
            RECT keyRc = {0, centerY + 94, cw, centerY + 120};
            SetTextColor(hMemDC, RGB(0, 160, 255));
            DrawTextW(hMemDC, keyPill.c_str(), -1, &keyRc, DT_CENTER | DT_SINGLELINE);
        }

        int footerY = ch - footerH;
        Gdiplus::SolidBrush footerBg(Gdiplus::Color(255, 26, 26, 26));
        g.FillRectangle(&footerBg, 0, footerY, cw, footerH);
        g.DrawLine(&sepPen, 0, footerY, cw, footerY);

        SetBkMode(hMemDC, TRANSPARENT);
        SelectObject(hMemDC, s_hFontMain);
        SetTextColor(hMemDC, RGB(180, 180, 180));

        RECT statusRc = {14, footerY + 5, cw - 250, ch - 2};
        DrawTextW(hMemDC, s_statusMessage.c_str(), -1, &statusRc, DT_LEFT | DT_SINGLELINE);

        std::wstring memStr = GetMemoryString() + L" | " + GetStrings(g_cfg.lang).hotkeyPrefix + g_cfg.hotkeyName;
        RECT memRc = {cw - 280, footerY + 5, cw - 14, ch - 2};
        DrawTextW(hMemDC, memStr.c_str(), -1, &memRc, DT_RIGHT | DT_SINGLELINE);

        BitBlt(hdc, 0, 0, cw, ch, hMemDC, 0, 0, SRCCOPY);

        SelectObject(hMemDC, hOldBmp);
        DeleteObject(hMemBmp);
        DeleteDC(hMemDC);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_CLOSE: {
        if (g_cfg.minimizeToTray && g_cfg.showTrayIcon) {
            ShowWindow(hWnd, SW_HIDE);
            UpdateMemoryWorkingSet();
        } else {
            DestroyWindow(hWnd);
        }
        return 0;
    }

    case WM_DESTROY: {
        Shell_NotifyIconW(NIM_DELETE, &s_nid);
        if (s_hKeyboardHook) {
            UnhookWindowsHookEx(s_hKeyboardHook);
            s_hKeyboardHook = NULL;
        }
        if (s_hCurrentBitmap) {
            DeleteObject(s_hCurrentBitmap);
            s_hCurrentBitmap = NULL;
        }
        if (s_hFontMain) DeleteObject(s_hFontMain);
        if (s_hFontBold) DeleteObject(s_hFontBold);
        if (s_hFontTitle) DeleteObject(s_hFontTitle);
        if (s_hAppIcon) DestroyIcon(s_hAppIcon);
        UnregisterHotKey(hWnd, 100);
        UnregisterHotKey(hWnd, 101);
        UnregisterHotKey(hWnd, 102);
        UnregisterHotKey(hWnd, 103);

        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcW(hWnd, msg, wParam, lParam);
}



int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    if (ShouldRunInstaller(lpCmdLine)) {
        return RunInstaller(hInstance, lpCmdLine);
    }

    // If an existing instance is running, wake it up and bring to foreground
    HWND hExisting = FindWindowW(L"ProstoMainClass", NULL);
    if (hExisting) {
        DWORD existingPid = 0;
        GetWindowThreadProcessId(hExisting, &existingPid);
        if (existingPid != 0) {
            AllowSetForegroundWindow(existingPid);
        }
        DWORD_PTR dwResult = 0;
        LRESULT lr = SendMessageTimeoutW(hExisting, WM_APP_WAKE_UP, 0, 0, SMTO_ABORTIFHUNG, 1000, &dwResult);
        if (lr != 0) {
            return 0;
        }
    }

    // Terminate any old lingering zombie/headless Prosto processes
    DWORD currentPid = GetCurrentProcessId();
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(pe);
        if (Process32FirstW(hSnap, &pe)) {
            do {
                if (_wcsicmp(pe.szExeFile, L"Prosto.exe") == 0 && pe.th32ProcessID != currentPid) {
                    HANDLE hOld = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                    if (hOld) {
                        TerminateProcess(hOld, 0);
                        CloseHandle(hOld);
                    }
                }
            } while (Process32NextW(hSnap, &pe));
        }
        CloseHandle(hSnap);
    }

    HMODULE hUser = GetModuleHandleW(L"user32.dll");
    if (hUser) {
        typedef BOOL (WINAPI *SetDpiProc)(DPI_AWARENESS_CONTEXT);
        SetDpiProc setDpi = (SetDpiProc)GetProcAddress(hUser, "SetProcessDpiAwarenessContext");
        if (setDpi) setDpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icex);

    InitAppDarkMode();

    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    LoadConfig(g_cfg);
    SaveConfig(g_cfg);

    if (g_cfg.runAtStartup) {
        ApplyStartupRegistry(true);
    }

    if (g_cfg.disableWindowsSnipping) {
        ApplyWindowsSnippingOverride(true);
    }

    s_hAppIcon = CreateAppIcon();

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hIcon = s_hAppIcon;
    wc.hIconSm = s_hAppIcon;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"ProstoMainClass";
    RegisterClassExW(&wc);

    int winW = 820, winH = 560;
    int scrW = GetSystemMetrics(SM_CXSCREEN);
    int scrH = GetSystemMetrics(SM_CYSCREEN);
    int posX = (scrW - winW) / 2;
    int posY = (scrH - winH) / 2;

    const Strings& str = GetStrings(g_cfg.lang);
    s_hMainWnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        str.appTitle,
        WS_OVERLAPPEDWINDOW,
        posX, posY, winW, winH,
        NULL, NULL, hInstance, NULL
    );

    s_nid.cbSize = sizeof(NOTIFYICONDATAW);
    s_nid.hWnd = s_hMainWnd;
    s_nid.uID = 1;
    s_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    s_nid.uCallbackMessage = WM_APP_TRAY;
    s_nid.hIcon = s_hAppIcon;
    wcscpy(s_nid.szTip, L"Prosto");
    if (g_cfg.showTrayIcon) {
        Shell_NotifyIconW(NIM_ADD, &s_nid);
    }

    s_hKeyboardHook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, hInstance, 0);
    RegisterHotKey(s_hMainWnd, 100, g_cfg.hotkeyMod | 0x4000, g_cfg.hotkeyVk);
    if (g_cfg.hotkeyMod == 0 && g_cfg.hotkeyVk == VK_SNAPSHOT) {
        RegisterHotKey(s_hMainWnd, 101, MOD_SHIFT | 0x4000, VK_SNAPSHOT);
        RegisterHotKey(s_hMainWnd, 102, MOD_CONTROL | 0x4000, VK_SNAPSHOT);
        RegisterHotKey(s_hMainWnd, 103, MOD_SHIFT | MOD_CONTROL | 0x4000, VK_SNAPSHOT);
    }

    bool isAutostart = (strstr(lpCmdLine, "--autostart") != NULL || strstr(lpCmdLine, "-hidden") != NULL);
    if (isAutostart) {
        ShowWindow(s_hMainWnd, SW_HIDE);
    } else {
        ShowWindow(s_hMainWnd, SW_SHOW);
        ShowWindow(s_hMainWnd, SW_RESTORE);
        SetForegroundWindow(s_hMainWnd);
        UpdateWindow(s_hMainWnd);
    }

    UpdateMemoryWorkingSet();

    MSG msg;
    BOOL bRet;
    while ((bRet = GetMessageW(&msg, NULL, 0, 0)) != 0) {
        if (bRet == -1) break;
        if (msg.message == WM_KEYDOWN) {
            bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
            if (msg.wParam == VK_F2 || (ctrl && (msg.wParam == 'P' || msg.wParam == VK_OEM_COMMA))) {
                SendMessageW(s_hMainWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_SETTINGS, 0), 0);
                continue;
            }
            if (ctrl && msg.wParam == 'N') {
                SendMessageW(s_hMainWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_NEW, 0), 0);
                continue;
            }
            if (ctrl && msg.wParam == 'C') {
                SendMessageW(s_hMainWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_COPY, 0), 0);
                continue;
            }
            if (ctrl && msg.wParam == 'S') {
                SendMessageW(s_hMainWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_SAVE, 0), 0);
                continue;
            }
            if (msg.wParam == VK_DELETE) {
                SendMessageW(s_hMainWnd, WM_COMMAND, MAKEWPARAM(ID_BTN_CLEAR, 0), 0);
                continue;
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return (int)msg.wParam;
}
