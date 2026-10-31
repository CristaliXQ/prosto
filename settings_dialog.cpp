#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "settings_dialog.h"
#include "i18n.h"
#include "theme.h"
#include <commctrl.h>
#include <gdiplus.h>
#include <shobjidl.h>
#include <string>

static AppConfig s_tempCfg;
static bool s_saved = false;
static bool s_recording = false;
static UINT s_recVk = 0;
static UINT s_recMod = 0;
static std::wstring s_recName;

static HWND s_hDlg = NULL;
static HWND s_hLabelLang = NULL;
static HWND s_hComboLang = NULL;
static HWND s_hLabelMode = NULL;
static HWND s_hComboMode = NULL;
static HWND s_hEditHotkey = NULL;
static HWND s_hBtnRecord = NULL;
static HWND s_hChkDisableWinSnip = NULL;
static HWND s_hChkAutoCopy = NULL;
static HWND s_hChkShowWindow = NULL;
static HWND s_hChkPlaySound = NULL;
static HWND s_hChkMinToTray = NULL;
static HWND s_hChkShowTray = NULL;
static HWND s_hChkStartup = NULL;
static HWND s_hChkAutoSave = NULL;
static HWND s_hEditSavePath = NULL;
static HWND s_hBtnBrowseFolder = NULL;
static HWND s_hBtnSave = NULL;
static HWND s_hBtnCancel = NULL;

static HBRUSH s_hBgBrush = NULL;
static HBRUSH s_hEditBrush = NULL;
static HFONT s_hFontMain = NULL;
static HFONT s_hFontBold = NULL;

static void UpdateHotkeyText() {
    std::wstring txt = s_recording ? GetStrings(s_tempCfg.lang).settingsPressKeyPrompt : s_recName;
    SetWindowTextW(s_hEditHotkey, txt.c_str());
    InvalidateRect(s_hBtnRecord, NULL, TRUE);
}

static LRESULT CALLBACK SettingsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        ApplyWindowDarkMode(hWnd);

        s_hFontMain = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        s_hFontBold = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

        const Strings& str = GetStrings(s_tempCfg.lang);
        int x = 24, y = 20, w = 410;

        s_hLabelLang = CreateWindowW(L"STATIC", str.settingsLang, WS_CHILD | WS_VISIBLE, x, y, 190, 20, hWnd, NULL, NULL, NULL);
        s_hLabelMode = CreateWindowW(L"STATIC", str.settingsModeLabel, WS_CHILD | WS_VISIBLE, x + 210, y, 200, 20, hWnd, NULL, NULL, NULL);
        y += 24;
        s_hComboLang = CreateWindowW(L"COMBOBOX", NULL, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP, x, y, 190, 100, hWnd, (HMENU)101, NULL, NULL);
        SendMessageW(s_hComboLang, CB_ADDSTRING, 0, (LPARAM)L"Русский");
        SendMessageW(s_hComboLang, CB_ADDSTRING, 0, (LPARAM)L"English");
        SendMessageW(s_hComboLang, CB_SETCURSEL, (s_tempCfg.lang == Lang::RU) ? 0 : 1, 0);
        SetWindowTheme(s_hComboLang, L"DarkMode_CFD", NULL);

        s_hComboMode = CreateWindowW(L"COMBOBOX", NULL, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP, x + 210, y, 200, 100, hWnd, (HMENU)115, NULL, NULL);
        SendMessageW(s_hComboMode, CB_ADDSTRING, 0, (LPARAM)str.modeRect);
        SendMessageW(s_hComboMode, CB_ADDSTRING, 0, (LPARAM)str.modeFullScreen);
        SendMessageW(s_hComboMode, CB_SETCURSEL, (s_tempCfg.snipMode == 1) ? 1 : 0, 0);
        SetWindowTheme(s_hComboMode, L"DarkMode_CFD", NULL);

        y += 42;
        CreateWindowW(L"STATIC", str.settingsHotkeyLabel, WS_CHILD | WS_VISIBLE, x, y, w, 20, hWnd, NULL, NULL, NULL);
        y += 24;
        s_hEditHotkey = CreateWindowExW(0, L"EDIT", s_tempCfg.hotkeyName.c_str(), WS_CHILD | WS_VISIBLE | ES_READONLY | ES_AUTOHSCROLL, x, y, 220, 30, hWnd, (HMENU)102, NULL, NULL);
        s_hBtnRecord = CreateWindowW(L"BUTTON", str.settingsChangeKey, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP, x + 230, y, 160, 30, hWnd, (HMENU)103, NULL, NULL);

        y += 44;
        s_hChkDisableWinSnip = CreateWindowW(L"BUTTON", str.settingsDisableWinSnipping, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w + 20, 24, hWnd, (HMENU)104, NULL, NULL);
        SendMessageW(s_hChkDisableWinSnip, BM_SETCHECK, s_tempCfg.disableWindowsSnipping ? BST_CHECKED : BST_UNCHECKED, 0);

        y += 28;
        s_hChkAutoCopy = CreateWindowW(L"BUTTON", str.settingsAutoCopy, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w + 20, 24, hWnd, (HMENU)105, NULL, NULL);
        SendMessageW(s_hChkAutoCopy, BM_SETCHECK, s_tempCfg.autoCopy ? BST_CHECKED : BST_UNCHECKED, 0);

        y += 28;
        s_hChkShowWindow = CreateWindowW(L"BUTTON", str.settingsShowWindow, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w + 20, 24, hWnd, (HMENU)106, NULL, NULL);
        SendMessageW(s_hChkShowWindow, BM_SETCHECK, s_tempCfg.showWindowAfterSnip ? BST_CHECKED : BST_UNCHECKED, 0);

        y += 28;
        s_hChkPlaySound = CreateWindowW(L"BUTTON", str.settingsPlaySound, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w + 20, 24, hWnd, (HMENU)107, NULL, NULL);
        SendMessageW(s_hChkPlaySound, BM_SETCHECK, s_tempCfg.playSound ? BST_CHECKED : BST_UNCHECKED, 0);

        y += 28;
        s_hChkMinToTray = CreateWindowW(L"BUTTON", str.settingsMinToTray, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w + 20, 24, hWnd, (HMENU)108, NULL, NULL);
        SendMessageW(s_hChkMinToTray, BM_SETCHECK, s_tempCfg.minimizeToTray ? BST_CHECKED : BST_UNCHECKED, 0);

        y += 28;
        s_hChkShowTray = CreateWindowW(L"BUTTON", str.settingsShowTray, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w + 20, 24, hWnd, (HMENU)109, NULL, NULL);
        SendMessageW(s_hChkShowTray, BM_SETCHECK, s_tempCfg.showTrayIcon ? BST_CHECKED : BST_UNCHECKED, 0);

        y += 28;
        s_hChkStartup = CreateWindowW(L"BUTTON", str.settingsRunStartup, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w + 20, 24, hWnd, (HMENU)110, NULL, NULL);
        SendMessageW(s_hChkStartup, BM_SETCHECK, s_tempCfg.runAtStartup ? BST_CHECKED : BST_UNCHECKED, 0);

        y += 28;
        s_hChkAutoSave = CreateWindowW(L"BUTTON", str.settingsAutoSave, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w + 20, 24, hWnd, (HMENU)111, NULL, NULL);
        SendMessageW(s_hChkAutoSave, BM_SETCHECK, s_tempCfg.autoSave ? BST_CHECKED : BST_UNCHECKED, 0);

        y += 26;
        s_hEditSavePath = CreateWindowExW(0, L"EDIT", s_tempCfg.savePath.c_str(), WS_CHILD | WS_VISIBLE | ES_READONLY | ES_AUTOHSCROLL, x, y, w - 95, 28, hWnd, (HMENU)112, NULL, NULL);
        s_hBtnBrowseFolder = CreateWindowW(L"BUTTON", str.settingsBrowseBtn, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP, x + w - 85, y, 85, 28, hWnd, (HMENU)113, NULL, NULL);

        y += 44;
        s_hBtnSave = CreateWindowW(L"BUTTON", str.settingsSaveBtn, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP, x + 130, y, 130, 34, hWnd, (HMENU)IDOK, NULL, NULL);
        s_hBtnCancel = CreateWindowW(L"BUTTON", str.settingsCancelBtn, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP, x + 270, y, 120, 34, hWnd, (HMENU)IDCANCEL, NULL, NULL);

        HWND chkBoxes[] = {
            s_hChkDisableWinSnip, s_hChkAutoCopy, s_hChkShowWindow,
            s_hChkPlaySound, s_hChkMinToTray, s_hChkShowTray, s_hChkStartup, s_hChkAutoSave
        };
        for (HWND hChk : chkBoxes) {
            SetWindowTheme(hChk, L"DarkMode_Explorer", NULL);
            SendMessageW(hChk, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        }

        SendMessageW(s_hComboLang, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        SendMessageW(s_hComboMode, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        SendMessageW(s_hEditHotkey, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);
        SendMessageW(s_hBtnRecord, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        SendMessageW(s_hEditSavePath, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        SendMessageW(s_hBtnBrowseFolder, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        SendMessageW(s_hBtnSave, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);
        SendMessageW(s_hBtnCancel, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(230, 230, 230));
        SetBkColor(hdcStatic, RGB(28, 28, 28));
        return (INT_PTR)s_hBgBrush;
    }

    case WM_CTLCOLORDLG:
        return (INT_PTR)s_hBgBrush;

    case WM_CTLCOLORBTN: {
        HDC hdcBtn = (HDC)wParam;
        SetTextColor(hdcBtn, RGB(230, 230, 230));
        SetBkColor(hdcBtn, RGB(28, 28, 28));
        return (INT_PTR)s_hBgBrush;
    }

    case WM_CTLCOLOREDIT: {
        HDC hdcEdit = (HDC)wParam;
        SetTextColor(hdcEdit, RGB(255, 255, 255));
        SetBkColor(hdcEdit, RGB(42, 42, 42));
        return (INT_PTR)s_hEditBrush;
    }

    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
        HDC hdc = dis->hDC;
        RECT rc = dis->rcItem;
        bool isPressed = (dis->itemState & ODS_SELECTED) != 0;

        Gdiplus::Graphics g(hdc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

        INT rx = (INT)rc.left;
        INT ry = (INT)rc.top;
        INT rw = (INT)(rc.right - rc.left);
        INT rh = (INT)(rc.bottom - rc.top);

        if (dis->CtlID == IDOK) {
            Gdiplus::Color bgColor = isPressed ? Gdiplus::Color(255, 0, 95, 175) : Gdiplus::Color(255, 0, 120, 215);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            SelectObject(hdc, s_hFontBold);
            DrawTextW(hdc, GetStrings(s_tempCfg.lang).settingsSaveBtn, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else if (dis->CtlID == 103) {
            Gdiplus::Color bgColor = s_recording ? Gdiplus::Color(255, 180, 50, 20) :
                                    isPressed ? Gdiplus::Color(255, 70, 70, 70) :
                                    Gdiplus::Color(255, 48, 48, 48);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);

            Gdiplus::Pen border(s_recording ? Gdiplus::Color(255, 255, 100, 50) : Gdiplus::Color(255, 75, 75, 75));
            g.DrawRectangle(&border, rx, ry, rw - 1, rh - 1);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(240, 240, 240));
            SelectObject(hdc, s_hFontMain);
            const wchar_t* btnTxt = s_recording ? L"Нажмите клавишу..." : GetStrings(s_tempCfg.lang).settingsChangeKey;
            DrawTextW(hdc, btnTxt, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else if (dis->CtlID == 113) {
            Gdiplus::Color bgColor = isPressed ? Gdiplus::Color(255, 65, 65, 65) : Gdiplus::Color(255, 45, 45, 45);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);

            Gdiplus::Pen border(Gdiplus::Color(255, 75, 75, 75));
            g.DrawRectangle(&border, rx, ry, rw - 1, rh - 1);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(230, 230, 230));
            SelectObject(hdc, s_hFontMain);
            DrawTextW(hdc, GetStrings(s_tempCfg.lang).settingsBrowseBtn, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else {
            Gdiplus::Color bgColor = isPressed ? Gdiplus::Color(255, 70, 70, 70) : Gdiplus::Color(255, 48, 48, 48);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);

            Gdiplus::Pen border(Gdiplus::Color(255, 75, 75, 75));
            g.DrawRectangle(&border, rx, ry, rw - 1, rh - 1);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(230, 230, 230));
            SelectObject(hdc, s_hFontMain);
            DrawTextW(hdc, GetStrings(s_tempCfg.lang).settingsCancelBtn, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        return TRUE;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == 101 && HIWORD(wParam) == CBN_SELCHANGE) {
            int sel = (int)SendMessageW(s_hComboLang, CB_GETCURSEL, 0, 0);
            s_tempCfg.lang = (sel == 0) ? Lang::RU : Lang::EN;
            const Strings& str = GetStrings(s_tempCfg.lang);
            SetWindowTextW(hWnd, str.settingsTitle);
            SetWindowTextW(s_hLabelLang, str.settingsLang);
            SetWindowTextW(s_hLabelMode, str.settingsModeLabel);
            int curMode = (int)SendMessageW(s_hComboMode, CB_GETCURSEL, 0, 0);
            SendMessageW(s_hComboMode, CB_RESETCONTENT, 0, 0);
            SendMessageW(s_hComboMode, CB_ADDSTRING, 0, (LPARAM)str.modeRect);
            SendMessageW(s_hComboMode, CB_ADDSTRING, 0, (LPARAM)str.modeFullScreen);
            SendMessageW(s_hComboMode, CB_SETCURSEL, curMode, 0);

            SetWindowTextW(s_hChkDisableWinSnip, str.settingsDisableWinSnipping);
            SetWindowTextW(s_hChkAutoCopy, str.settingsAutoCopy);
            SetWindowTextW(s_hChkShowWindow, str.settingsShowWindow);
            SetWindowTextW(s_hChkPlaySound, str.settingsPlaySound);
            SetWindowTextW(s_hChkMinToTray, str.settingsMinToTray);
            SetWindowTextW(s_hChkShowTray, str.settingsShowTray);
            SetWindowTextW(s_hChkStartup, str.settingsRunStartup);
            SetWindowTextW(s_hChkAutoSave, str.settingsAutoSave);
            SetWindowTextW(s_hBtnBrowseFolder, str.settingsBrowseBtn);
            UpdateHotkeyText();
            InvalidateRect(hWnd, NULL, TRUE);
        } else if (id == 103) {
            s_recording = true;
            UpdateHotkeyText();
            SetFocus(hWnd);
        } else if (id == 113) {
            IFileOpenDialog* pFileOpen = NULL;
            if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen)))) {
                DWORD dwOptions;
                if (SUCCEEDED(pFileOpen->GetOptions(&dwOptions))) {
                    pFileOpen->SetOptions(dwOptions | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
                }
                pFileOpen->SetTitle(GetStrings(s_tempCfg.lang).settingsFolderPrompt);
                if (SUCCEEDED(pFileOpen->Show(hWnd))) {
                    IShellItem* pItem = NULL;
                    if (SUCCEEDED(pFileOpen->GetResult(&pItem))) {
                        PWSTR pszFilePath = NULL;
                        if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath))) {
                            s_tempCfg.savePath = pszFilePath;
                            SetWindowTextW(s_hEditSavePath, pszFilePath);
                            CoTaskMemFree(pszFilePath);
                        }
                        pItem->Release();
                    }
                }
                pFileOpen->Release();
            }
        } else if (id == IDOK) {
            s_tempCfg.snipMode = (int)SendMessageW(s_hComboMode, CB_GETCURSEL, 0, 0);
            s_tempCfg.disableWindowsSnipping = (SendMessageW(s_hChkDisableWinSnip, BM_GETCHECK, 0, 0) == BST_CHECKED);
            s_tempCfg.autoCopy = (SendMessageW(s_hChkAutoCopy, BM_GETCHECK, 0, 0) == BST_CHECKED);
            s_tempCfg.showWindowAfterSnip = (SendMessageW(s_hChkShowWindow, BM_GETCHECK, 0, 0) == BST_CHECKED);
            s_tempCfg.playSound = (SendMessageW(s_hChkPlaySound, BM_GETCHECK, 0, 0) == BST_CHECKED);
            s_tempCfg.minimizeToTray = (SendMessageW(s_hChkMinToTray, BM_GETCHECK, 0, 0) == BST_CHECKED);
            s_tempCfg.showTrayIcon = (SendMessageW(s_hChkShowTray, BM_GETCHECK, 0, 0) == BST_CHECKED);
            s_tempCfg.runAtStartup = (SendMessageW(s_hChkStartup, BM_GETCHECK, 0, 0) == BST_CHECKED);
            s_tempCfg.autoSave = (SendMessageW(s_hChkAutoSave, BM_GETCHECK, 0, 0) == BST_CHECKED);
            s_tempCfg.hotkeyVk = s_recVk;
            s_tempCfg.hotkeyMod = s_recMod;
            s_tempCfg.hotkeyName = s_recName;

            s_saved = true;
            DestroyWindow(hWnd);
        } else if (id == IDCANCEL) {
            s_saved = false;
            DestroyWindow(hWnd);
        }
        return 0;
    }

    case WM_SYSKEYDOWN:
    case WM_KEYDOWN: {
        if (s_recording) {
            UINT vk = (UINT)wParam;
            if (vk == VK_ESCAPE) {
                s_recording = false;
                UpdateHotkeyText();
                return 0;
            }
            if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN) {
                return 0;
            }

            UINT mod = 0;
            if (GetKeyState(VK_CONTROL) & 0x8000) mod |= MOD_CONTROL;
            if (GetKeyState(VK_MENU) & 0x8000) mod |= MOD_ALT;
            if (GetKeyState(VK_SHIFT) & 0x8000) mod |= MOD_SHIFT;
            if ((GetKeyState(VK_LWIN) & 0x8000) || (GetKeyState(VK_RWIN) & 0x8000)) mod |= MOD_WIN;

            s_recVk = vk;
            s_recMod = mod;
            s_recName = FormatHotkeyName(vk, mod);
            s_recording = false;
            UpdateHotkeyText();
            return 0;
        }
        break;
    }

    case WM_CLOSE:
        s_saved = false;
        DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        if (s_hFontMain) { DeleteObject(s_hFontMain); s_hFontMain = NULL; }
        if (s_hFontBold) { DeleteObject(s_hFontBold); s_hFontBold = NULL; }
        s_hDlg = NULL;
        return 0;
    }

    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

bool ShowSettingsDialog(HWND hParent, AppConfig& cfg) {
    s_tempCfg = cfg;
    s_saved = false;
    s_recording = false;
    s_recVk = cfg.hotkeyVk;
    s_recMod = cfg.hotkeyMod;
    s_recName = cfg.hotkeyName;

    if (!s_hBgBrush) s_hBgBrush = CreateSolidBrush(RGB(28, 28, 28));
    if (!s_hEditBrush) s_hEditBrush = CreateSolidBrush(RGB(42, 42, 42));

    static bool s_classRegistered = false;
    static const wchar_t* CLASS_NAME = L"ProstoSettingsClass";

    if (!s_classRegistered) {
        WNDCLASSEXW wc = {0};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = SettingsWndProc;
        wc.hInstance = GetModuleHandleW(NULL);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = s_hBgBrush;
        wc.lpszClassName = CLASS_NAME;
        RegisterClassExW(&wc);
        s_classRegistered = true;
    }

    int dlgW = 470, dlgH = 585;
    RECT rcParent;
    GetWindowRect(hParent, &rcParent);
    int posX = rcParent.left + ((rcParent.right - rcParent.left) - dlgW) / 2;
    int posY = rcParent.top + ((rcParent.bottom - rcParent.top) - dlgH) / 2;

    const Strings& str = GetStrings(cfg.lang);
    s_hDlg = CreateWindowExW(
        0,
        CLASS_NAME,
        str.settingsTitle,
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        posX, posY, dlgW, dlgH,
        hParent, NULL, GetModuleHandleW(NULL), NULL
    );

    ShowWindow(s_hDlg, SW_SHOW);
    SetForegroundWindow(s_hDlg);
    SetFocus(s_hDlg);

    EnableWindow(hParent, FALSE);

    MSG msg;
    while (s_hDlg && GetMessageW(&msg, NULL, 0, 0)) {
        if (s_recording && (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN)) {
            SendMessageW(s_hDlg, msg.message, msg.wParam, msg.lParam);
            continue;
        }
        if (!IsDialogMessageW(s_hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (msg.message == WM_QUIT) {
        PostQuitMessage((int)msg.wParam);
    }

    EnableWindow(hParent, TRUE);
    SetForegroundWindow(hParent);

    if (s_saved) {
        cfg = s_tempCfg;
        return true;
    }
    return false;
}
