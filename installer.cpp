#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "installer.h"
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <gdiplus.h>
#include <string>
#include <vector>

#define ID_BTN_INSTALL  1001
#define ID_BTN_CANCEL   1002
#define ID_BTN_BROWSE   1003
#define ID_CHK_DESKTOP  1004
#define ID_CHK_START    1005
#define ID_CHK_RUN      1006
#define ID_CHK_LAUNCH   1007
#define ID_EDIT_PATH    1008

static HWND s_hWnd = NULL;
static HWND s_hEditPath = NULL;
static HWND s_hBtnBrowse = NULL;
static HWND s_hChkDesktop = NULL;
static HWND s_hChkStart = NULL;
static HWND s_hChkRun = NULL;
static HWND s_hChkLaunch = NULL;
static HWND s_hBtnInstall = NULL;
static HWND s_hBtnCancel = NULL;

static HFONT s_hFontMain = NULL;
static HFONT s_hFontBold = NULL;
static HFONT s_hFontTitle = NULL;
static HFONT s_hFontSub = NULL;
static HBRUSH s_hBgBrush = NULL;
static HBRUSH s_hEditBrush = NULL;

static std::wstring s_installPath;
static bool s_installed = false;

static std::wstring GetCurrentExePath() {
    wchar_t buf[MAX_PATH] = {0};
    GetModuleFileNameW(NULL, buf, MAX_PATH);
    return std::wstring(buf);
}

static std::wstring GetDefaultInstallDir() {
    wchar_t localAppData[MAX_PATH] = {0};
    if (SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, localAppData) == S_OK) {
        return std::wstring(localAppData) + L"\\Programs\\Prosto";
    }
    return L"C:\\Program Files\\Prosto";
}

static std::wstring GetInstalledExePathFromRegistry() {
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Prosto", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t buf[MAX_PATH] = {0};
        DWORD sz = sizeof(buf);
        if (RegQueryValueExW(hKey, L"InstallLocation", NULL, NULL, (BYTE*)buf, &sz) == ERROR_SUCCESS) {
            RegCloseKey(hKey);
            return std::wstring(buf) + L"\\Prosto.exe";
        }
        RegCloseKey(hKey);
    }
    return L"";
}

bool ShouldRunInstaller(LPSTR lpCmdLine) {
    if (strstr(lpCmdLine, "--uninstall") != NULL || strstr(lpCmdLine, "/uninstall") != NULL) {
        return true;
    }
    if (strstr(lpCmdLine, "--install") != NULL || strstr(lpCmdLine, "--setup") != NULL) {
        return true;
    }
    if (strstr(lpCmdLine, "--portable") != NULL || strstr(lpCmdLine, "--app") != NULL || strstr(lpCmdLine, "--autostart") != NULL) {
        return false;
    }

    std::wstring currentExe = GetCurrentExePath();
    std::wstring regExe = GetInstalledExePathFromRegistry();
    std::wstring defaultExe = GetDefaultInstallDir() + L"\\Prosto.exe";

    if (!regExe.empty() && _wcsicmp(currentExe.c_str(), regExe.c_str()) == 0) {
        return false;
    }
    if (_wcsicmp(currentExe.c_str(), defaultExe.c_str()) == 0) {
        return false;
    }

    bool isInstalledOnMachine = false;
    if (!regExe.empty() && GetFileAttributesW(regExe.c_str()) != INVALID_FILE_ATTRIBUTES) {
        isInstalledOnMachine = true;
    } else if (GetFileAttributesW(defaultExe.c_str()) != INVALID_FILE_ATTRIBUTES) {
        isInstalledOnMachine = true;
    }

    if (!isInstalledOnMachine) {
        return true;
    }

    return false;
}

static void ApplyDarkMode(HWND hWnd) {
    BOOL dark = TRUE;
    DwmSetWindowAttribute(hWnd, 20, &dark, sizeof(dark));
    DwmSetWindowAttribute(hWnd, 19, &dark, sizeof(dark));
    BOOL disableTransitions = TRUE;
    DwmSetWindowAttribute(hWnd, DWMWA_TRANSITIONS_FORCEDISABLED, &disableTransitions, sizeof(disableTransitions));
    SetWindowTheme(hWnd, L"DarkMode_Explorer", NULL);
}

static HRESULT CreateShortcut(const std::wstring& targetPath, const std::wstring& shortcutPath, const std::wstring& description, const std::wstring& iconPath) {
    IShellLinkW* psl = NULL;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&psl);
    if (SUCCEEDED(hr)) {
        psl->SetPath(targetPath.c_str());
        psl->SetDescription(description.c_str());
        std::wstring workDir = targetPath;
        size_t lastSlash = workDir.find_last_of(L"\\/");
        if (lastSlash != std::wstring::npos) {
            workDir = workDir.substr(0, lastSlash);
            psl->SetWorkingDirectory(workDir.c_str());
        }
        if (!iconPath.empty()) {
            psl->SetIconLocation(iconPath.c_str(), 0);
        }
        IPersistFile* ppf = NULL;
        hr = psl->QueryInterface(IID_IPersistFile, (void**)&ppf);
        if (SUCCEEDED(hr)) {
            hr = ppf->Save(shortcutPath.c_str(), TRUE);
            ppf->Release();
        }
        psl->Release();
    }
    return hr;
}

#include <tlhelp32.h>

static void KillOtherProstoProcesses() {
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
}

static bool DoInstall(bool silent = false) {
    if (s_hEditPath) {
        wchar_t pathBuf[MAX_PATH] = {0};
        GetWindowTextW(s_hEditPath, pathBuf, MAX_PATH);
        s_installPath = pathBuf;
    }
    if (s_installPath.empty()) {
        s_installPath = GetDefaultInstallDir();
    }

    KillOtherProstoProcesses();
    Sleep(200);

    if (SHCreateDirectoryExW(NULL, s_installPath.c_str(), NULL) != ERROR_SUCCESS) {
        DWORD err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS && err != ERROR_FILE_EXISTS) {
            if (!silent && s_hWnd) {
                MessageBoxW(s_hWnd, L"Не удалось создать папку для установки. Проверьте права доступа.", L"Ошибка", MB_OK | MB_ICONERROR);
            }
            return false;
        }
    }

    std::wstring currentExe = GetCurrentExePath();
    std::wstring targetExe = s_installPath + L"\\Prosto.exe";
    std::wstring targetUninstaller = s_installPath + L"\\uninstall.exe";

    if (_wcsicmp(currentExe.c_str(), targetExe.c_str()) != 0) {
        if (!CopyFileW(currentExe.c_str(), targetExe.c_str(), FALSE)) {
            if (!silent && s_hWnd) {
                MessageBoxW(s_hWnd, L"Не удалось скопировать файл приложения.", L"Ошибка", MB_OK | MB_ICONERROR);
            }
            return false;
        }
    }

    CopyFileW(currentExe.c_str(), targetUninstaller.c_str(), FALSE);

    bool createStart = (!s_hChkStart || SendMessageW(s_hChkStart, BM_GETCHECK, 0, 0) == BST_CHECKED);
    if (createStart) {
        wchar_t startMenuPath[MAX_PATH] = {0};
        if (SHGetFolderPathW(NULL, CSIDL_PROGRAMS, NULL, 0, startMenuPath) == S_OK) {
            std::wstring shortcut = std::wstring(startMenuPath) + L"\\Prosto.lnk";
            CreateShortcut(targetExe, shortcut, L"Ножницы Prosto", targetExe);
        }
    }

    bool createDesktop = (!s_hChkDesktop || SendMessageW(s_hChkDesktop, BM_GETCHECK, 0, 0) == BST_CHECKED);
    if (createDesktop) {
        wchar_t desktopPath[MAX_PATH] = {0};
        if (SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desktopPath) == S_OK) {
            std::wstring shortcut = std::wstring(desktopPath) + L"\\Prosto.lnk";
            std::wstring desktopExe = std::wstring(desktopPath) + L"\\Prosto.exe";
            if (GetFileAttributesW(desktopExe.c_str()) != INVALID_FILE_ATTRIBUTES) {
                DeleteFileW(shortcut.c_str());
            } else {
                CreateShortcut(targetExe, shortcut, L"Ножницы Prosto", targetExe);
            }
        }
    }

    bool autoRun = (!s_hChkRun || SendMessageW(s_hChkRun, BM_GETCHECK, 0, 0) == BST_CHECKED);
    HKEY hRunKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hRunKey) == ERROR_SUCCESS) {
        if (autoRun) {
            std::wstring val = L"\"" + targetExe + L"\" --autostart";
            RegSetValueExW(hRunKey, L"Prosto", 0, REG_SZ, (const BYTE*)val.c_str(), (DWORD)((val.length() + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(hRunKey, L"Prosto");
        }
        RegCloseKey(hRunKey);
    }

    HKEY hUninstKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Prosto", 0, NULL, 0, KEY_SET_VALUE, NULL, &hUninstKey, NULL) == ERROR_SUCCESS) {
        std::wstring dispName = L"Prosto";
        std::wstring dispVer = L"1.0.0";
        std::wstring pub = L"Prosto Team";
        std::wstring uninstCmd = L"\"" + targetUninstaller + L"\" --uninstall";
        std::wstring icon = L"\"" + targetExe + L"\",0";

        RegSetValueExW(hUninstKey, L"DisplayName", 0, REG_SZ, (const BYTE*)dispName.c_str(), (DWORD)((dispName.length() + 1) * sizeof(wchar_t)));
        RegSetValueExW(hUninstKey, L"DisplayVersion", 0, REG_SZ, (const BYTE*)dispVer.c_str(), (DWORD)((dispVer.length() + 1) * sizeof(wchar_t)));
        RegSetValueExW(hUninstKey, L"Publisher", 0, REG_SZ, (const BYTE*)pub.c_str(), (DWORD)((pub.length() + 1) * sizeof(wchar_t)));
        RegSetValueExW(hUninstKey, L"UninstallString", 0, REG_SZ, (const BYTE*)uninstCmd.c_str(), (DWORD)((uninstCmd.length() + 1) * sizeof(wchar_t)));
        RegSetValueExW(hUninstKey, L"DisplayIcon", 0, REG_SZ, (const BYTE*)icon.c_str(), (DWORD)((icon.length() + 1) * sizeof(wchar_t)));
        RegSetValueExW(hUninstKey, L"InstallLocation", 0, REG_SZ, (const BYTE*)s_installPath.c_str(), (DWORD)((s_installPath.length() + 1) * sizeof(wchar_t)));

        DWORD dOne = 1;
        RegSetValueExW(hUninstKey, L"NoModify", 0, REG_DWORD, (const BYTE*)&dOne, sizeof(dOne));
        RegSetValueExW(hUninstKey, L"NoRepair", 0, REG_DWORD, (const BYTE*)&dOne, sizeof(dOne));

        DWORD estSize = 2500;
        RegSetValueExW(hUninstKey, L"EstimatedSize", 0, REG_DWORD, (const BYTE*)&estSize, sizeof(estSize));

        RegCloseKey(hUninstKey);
    }

    bool launchNow = (!s_hChkLaunch || SendMessageW(s_hChkLaunch, BM_GETCHECK, 0, 0) == BST_CHECKED);
    if (launchNow) {
        STARTUPINFOW si = {0};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {0};
        if (CreateProcessW(targetExe.c_str(), NULL, NULL, NULL, FALSE, 0, NULL, s_installPath.c_str(), &si, &pi)) {
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        }
    }

    return true;
}

static void DoUninstall() {
    int res = MessageBoxW(NULL, L"Вы действительно хотите удалить Prosto с компьютера?", L"Удаление Prosto", MB_YESNO | MB_ICONQUESTION);
    if (res != IDYES) return;

    KillOtherProstoProcesses();
    Sleep(200);

    wchar_t startMenuPath[MAX_PATH] = {0};
    if (SHGetFolderPathW(NULL, CSIDL_PROGRAMS, NULL, 0, startMenuPath) == S_OK) {
        std::wstring shortcut = std::wstring(startMenuPath) + L"\\Prosto.lnk";
        DeleteFileW(shortcut.c_str());
    }

    wchar_t desktopPath[MAX_PATH] = {0};
    if (SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desktopPath) == S_OK) {
        std::wstring shortcut = std::wstring(desktopPath) + L"\\Prosto.lnk";
        DeleteFileW(shortcut.c_str());
    }

    HKEY hRunKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hRunKey) == ERROR_SUCCESS) {
        RegDeleteValueW(hRunKey, L"Prosto");
        RegCloseKey(hRunKey);
    }

    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Prosto");

    wchar_t moduleFile[MAX_PATH] = {0};
    GetModuleFileNameW(NULL, moduleFile, MAX_PATH);
    std::wstring appDir = moduleFile;
    size_t lastSlash = appDir.find_last_of(L"\\/");
    if (lastSlash != std::wstring::npos) {
        appDir = appDir.substr(0, lastSlash);
        std::wstring exe = appDir + L"\\Prosto.exe";
        DeleteFileW(exe.c_str());

        wchar_t cmd[MAX_PATH * 2];
        swprintf(cmd, MAX_PATH * 2, L"cmd.exe /C ping 127.0.0.1 -n 2 > nul & del /Q \"%s\" & rmdir /Q \"%s\"", moduleFile, appDir.c_str());
        STARTUPINFOW si = {0};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {0};
        CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
        if (pi.hProcess) CloseHandle(pi.hProcess);
        if (pi.hThread) CloseHandle(pi.hThread);
    }

    MessageBoxW(NULL, L"Prosto успешно удален с компьютера.", L"Удаление завершено", MB_OK | MB_ICONINFORMATION);
}

static LRESULT CALLBACK InstallerWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        ApplyDarkMode(hWnd);

        s_hFontMain = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        s_hFontBold = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        s_hFontTitle = CreateFontW(22, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        s_hFontSub = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

        s_hBgBrush = CreateSolidBrush(RGB(28, 28, 28));
        s_hEditBrush = CreateSolidBrush(RGB(40, 40, 40));

        int x = 28, y = 100, w = 480;

        s_installPath = GetDefaultInstallDir();

        CreateWindowW(L"STATIC", L"Папка для установки:", WS_CHILD | WS_VISIBLE, x, y, w, 20, hWnd, NULL, NULL, NULL);
        y += 26;

        s_hEditPath = CreateWindowExW(0, L"EDIT", s_installPath.c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x, y, w - 95, 30, hWnd, (HMENU)ID_EDIT_PATH, NULL, NULL);
        s_hBtnBrowse = CreateWindowW(L"BUTTON", L"Обзор...", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP, x + w - 85, y, 85, 30, hWnd, (HMENU)ID_BTN_BROWSE, NULL, NULL);
        y += 44;

        s_hChkDesktop = CreateWindowW(L"BUTTON", L"Создать ярлык на Рабочем столе", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, 24, hWnd, (HMENU)ID_CHK_DESKTOP, NULL, NULL);
        SendMessageW(s_hChkDesktop, BM_SETCHECK, BST_CHECKED, 0);
        y += 28;

        s_hChkStart = CreateWindowW(L"BUTTON", L"Создать ярлык в меню «Пуск»", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, 24, hWnd, (HMENU)ID_CHK_START, NULL, NULL);
        SendMessageW(s_hChkStart, BM_SETCHECK, BST_CHECKED, 0);
        y += 28;

        s_hChkRun = CreateWindowW(L"BUTTON", L"Запускать Prosto при входе в Windows", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, 24, hWnd, (HMENU)ID_CHK_RUN, NULL, NULL);
        SendMessageW(s_hChkRun, BM_SETCHECK, BST_CHECKED, 0);
        y += 28;

        s_hChkLaunch = CreateWindowW(L"BUTTON", L"Запустить Prosto после завершения установки", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, 24, hWnd, (HMENU)ID_CHK_LAUNCH, NULL, NULL);
        SendMessageW(s_hChkLaunch, BM_SETCHECK, BST_CHECKED, 0);
        y += 44;

        s_hBtnInstall = CreateWindowW(L"BUTTON", L"Установить", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP, x + w - 245, y, 140, 36, hWnd, (HMENU)ID_BTN_INSTALL, NULL, NULL);
        s_hBtnCancel = CreateWindowW(L"BUTTON", L"Отмена", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP, x + w - 95, y, 95, 36, hWnd, (HMENU)ID_BTN_CANCEL, NULL, NULL);

        HWND chks[] = { s_hChkDesktop, s_hChkStart, s_hChkRun, s_hChkLaunch };
        for (HWND h : chks) {
            SetWindowTheme(h, L"DarkMode_Explorer", NULL);
            SendMessageW(h, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        }

        SendMessageW(s_hEditPath, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        SendMessageW(s_hBtnBrowse, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);
        SendMessageW(s_hBtnInstall, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);
        SendMessageW(s_hBtnCancel, WM_SETFONT, (WPARAM)s_hFontMain, TRUE);

        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(225, 225, 225));
        SetBkColor(hdcStatic, RGB(28, 28, 28));
        return (INT_PTR)s_hBgBrush;
    }

    case WM_CTLCOLORDLG:
        return (INT_PTR)s_hBgBrush;

    case WM_CTLCOLOREDIT: {
        HDC hdcEdit = (HDC)wParam;
        SetTextColor(hdcEdit, RGB(255, 255, 255));
        SetBkColor(hdcEdit, RGB(40, 40, 40));
        return (INT_PTR)s_hEditBrush;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT clientRc;
        GetClientRect(hWnd, &clientRc);
        int cw = clientRc.right - clientRc.left;

        HBRUSH hHeaderBg = CreateSolidBrush(RGB(22, 22, 22));
        RECT headerRc = { 0, 0, cw, 82 };
        FillRect(hdc, &headerRc, hHeaderBg);
        DeleteObject(hHeaderBg);

        HPEN hLinePen = CreatePen(PS_SOLID, 1, RGB(45, 45, 45));
        HPEN hOld = (HPEN)SelectObject(hdc, hLinePen);
        MoveToEx(hdc, 0, 82, NULL);
        LineTo(hdc, cw, 82);
        SelectObject(hdc, hOld);
        DeleteObject(hLinePen);

        SetBkMode(hdc, TRANSPARENT);

        HBRUSH hIconBg = CreateSolidBrush(RGB(0, 120, 215));
        HBRUSH hOldBr = (HBRUSH)SelectObject(hdc, hIconBg);
        HPEN hNullPen = (HPEN)SelectObject(hdc, GetStockObject(NULL_PEN));
        Ellipse(hdc, 28, 18, 72, 62);
        SelectObject(hdc, hOldBr);
        SelectObject(hdc, hNullPen);
        DeleteObject(hIconBg);

        HPEN hWhitePen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        SelectObject(hdc, hWhitePen);
        MoveToEx(hdc, 39, 29, NULL); LineTo(hdc, 61, 51);
        MoveToEx(hdc, 61, 29, NULL); LineTo(hdc, 39, 51);
        Ellipse(hdc, 37, 45, 47, 55);
        Ellipse(hdc, 53, 45, 63, 55);
        DeleteObject(hWhitePen);

        SelectObject(hdc, s_hFontTitle);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutW(hdc, 84, 18, L"Установка Prosto", 16);

        SelectObject(hdc, s_hFontSub);
        SetTextColor(hdc, RGB(160, 160, 160));
        TextOutW(hdc, 84, 48, L"Быстрые и стабильные ножницы для Windows 10/11 и игр", 52);

        EndPaint(hWnd, &ps);
        return 0;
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

        if (dis->CtlID == ID_BTN_INSTALL) {
            Gdiplus::Color bgColor = isPressed ? Gdiplus::Color(255, 0, 95, 175) : Gdiplus::Color(255, 0, 120, 215);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            SelectObject(hdc, s_hFontBold);

            const wchar_t* btnTxt = s_installed ? L"Завершить" : L"Установить";
            DrawTextW(hdc, btnTxt, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else {
            Gdiplus::Color bgColor = isPressed ? Gdiplus::Color(255, 65, 65, 65) : Gdiplus::Color(255, 45, 45, 45);
            Gdiplus::SolidBrush br(bgColor);
            g.FillRectangle(&br, rx, ry, rw, rh);

            Gdiplus::Pen border(Gdiplus::Color(255, 75, 75, 75));
            g.DrawRectangle(&border, rx, ry, rw - 1, rh - 1);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(230, 230, 230));
            SelectObject(hdc, s_hFontMain);

            wchar_t btnTxt[64] = {0};
            GetWindowTextW(dis->hwndItem, btnTxt, 64);
            DrawTextW(hdc, btnTxt, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        return TRUE;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_BTN_BROWSE) {
            IFileOpenDialog* pFileOpen = NULL;
            if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen)))) {
                DWORD dwOptions;
                if (SUCCEEDED(pFileOpen->GetOptions(&dwOptions))) {
                    pFileOpen->SetOptions(dwOptions | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
                }
                pFileOpen->SetTitle(L"Выберите папку для установки Prosto");
                if (SUCCEEDED(pFileOpen->Show(hWnd))) {
                    IShellItem* pItem = NULL;
                    if (SUCCEEDED(pFileOpen->GetResult(&pItem))) {
                        PWSTR pszFilePath = NULL;
                        if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath))) {
                            s_installPath = pszFilePath;
                            SetWindowTextW(s_hEditPath, pszFilePath);
                            CoTaskMemFree(pszFilePath);
                        }
                        pItem->Release();
                    }
                }
                pFileOpen->Release();
            }
        } else if (id == ID_BTN_INSTALL) {
            if (s_installed) {
                DestroyWindow(hWnd);
                return 0;
            }
            EnableWindow(s_hBtnInstall, FALSE);
            if (DoInstall(false)) {
                s_installed = true;
                EnableWindow(s_hBtnInstall, TRUE);
                ShowWindow(s_hBtnCancel, SW_HIDE);
                MessageBoxW(hWnd, L"Prosto успешно установлен в систему!\n\nГорячая клавиша: PrintScreen.\nРаботает стабильно везде, включая Minecraft.", L"Установка завершена", MB_OK | MB_ICONINFORMATION);
                DestroyWindow(hWnd);
            } else {
                EnableWindow(s_hBtnInstall, TRUE);
            }
        } else if (id == ID_BTN_CANCEL) {
            DestroyWindow(hWnd);
        }
        return 0;
    }

    case WM_DESTROY: {
        if (s_hFontMain) DeleteObject(s_hFontMain);
        if (s_hFontBold) DeleteObject(s_hFontBold);
        if (s_hFontTitle) DeleteObject(s_hFontTitle);
        if (s_hFontSub) DeleteObject(s_hFontSub);
        if (s_hBgBrush) DeleteObject(s_hBgBrush);
        if (s_hEditBrush) DeleteObject(s_hEditBrush);
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int RunInstaller(HINSTANCE hInstance, LPSTR lpCmdLine) {
    if (strstr(lpCmdLine, "--uninstall") != NULL || strstr(lpCmdLine, "/uninstall") != NULL) {
        DoUninstall();
        return 0;
    }

    if (strstr(lpCmdLine, "--silent") != NULL || strstr(lpCmdLine, "/S") != NULL || strstr(lpCmdLine, "-s") != NULL) {
        CoInitialize(NULL);
        bool ok = DoInstall(true);
        CoUninitialize();
        return ok ? 0 : 1;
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

    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = InstallerWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(28, 28, 28));
    wc.lpszClassName = L"ProstoSetupClass";
    RegisterClassExW(&wc);

    int winW = 540, winH = 430;
    int scrW = GetSystemMetrics(SM_CXSCREEN);
    int scrH = GetSystemMetrics(SM_CYSCREEN);
    int posX = (scrW - winW) / 2;
    int posY = (scrH - winH) / 2;

    s_hWnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"Установка Prosto",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        posX, posY, winW, winH,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(s_hWnd, SW_SHOW);
    UpdateWindow(s_hWnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return (int)msg.wParam;
}
