#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "overlay.h"
#include "capture.h"
#include "i18n.h"
#include "theme.h"
#include <windowsx.h>
#include <string>
#include <algorithm>

static HWND s_hOverlayWnd = NULL;
static ScreenRect s_vrect = {0};
static POINT s_ptStart = {0};
static POINT s_ptCurrent = {0};
static bool s_isSelecting = false;
static bool s_hasSelection = false;
static RECT s_selectionRect = {0};
static OverlayCompleteCallback s_callback = NULL;
static AppConfig s_cfg;

static HDC s_hdcScreen = NULL;
static HDC s_hdcFrozenMem = NULL;
static HBITMAP s_hFrozenBmp = NULL;
static HBITMAP s_hOldFrozen = NULL;

static HDC s_hdcBackMem = NULL;
static HBITMAP s_hBackBmp = NULL;
static HBITMAP s_hOldBack = NULL;

static HFONT s_hOverlayFont = NULL;
static HFONT s_hBadgeFont = NULL;

static void InitOverlayBuffers(int w, int h, HBITMAP hFrozen) {
    s_hdcScreen = GetDC(NULL);

    s_hFrozenBmp = hFrozen;
    s_hdcFrozenMem = CreateCompatibleDC(s_hdcScreen);
    s_hOldFrozen = (HBITMAP)SelectObject(s_hdcFrozenMem, s_hFrozenBmp);

    s_hdcBackMem = CreateCompatibleDC(s_hdcScreen);
    s_hBackBmp = CreateCompatibleBitmap(s_hdcScreen, w, h);
    s_hOldBack = (HBITMAP)SelectObject(s_hdcBackMem, s_hBackBmp);

    s_hOverlayFont = CreateFontW(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    s_hBadgeFont = CreateFontW(14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

static void CleanupOverlayBuffers() {
    if (s_hOverlayFont) {
        DeleteObject(s_hOverlayFont);
        s_hOverlayFont = NULL;
    }
    if (s_hBadgeFont) {
        DeleteObject(s_hBadgeFont);
        s_hBadgeFont = NULL;
    }
    if (s_hdcBackMem) {
        if (s_hOldBack) SelectObject(s_hdcBackMem, s_hOldBack);
        DeleteDC(s_hdcBackMem);
        s_hdcBackMem = NULL;
        s_hOldBack = NULL;
    }
    if (s_hBackBmp) {
        DeleteObject(s_hBackBmp);
        s_hBackBmp = NULL;
    }
    if (s_hdcFrozenMem) {
        if (s_hOldFrozen) SelectObject(s_hdcFrozenMem, s_hOldFrozen);
        DeleteDC(s_hdcFrozenMem);
        s_hdcFrozenMem = NULL;
        s_hOldFrozen = NULL;
    }
    if (s_hFrozenBmp) {
        DeleteObject(s_hFrozenBmp);
        s_hFrozenBmp = NULL;
    }
    if (s_hdcScreen) {
        ReleaseDC(NULL, s_hdcScreen);
        s_hdcScreen = NULL;
    }
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

static RECT NormalizeRect(POINT p1, POINT p2) {
    RECT r;
    r.left = std::min(p1.x, p2.x);
    r.top = std::min(p1.y, p2.y);
    r.right = std::max(p1.x, p2.x);
    r.bottom = std::max(p1.y, p2.y);

    r.left = std::max(0L, std::min(r.left, (LONG)s_vrect.w));
    r.top = std::max(0L, std::min(r.top, (LONG)s_vrect.h));
    r.right = std::max(0L, std::min(r.right, (LONG)s_vrect.w));
    r.bottom = std::max(0L, std::min(r.bottom, (LONG)s_vrect.h));
    return r;
}

static void PaintOverlay(HDC hdcTarget) {
    if (!s_hdcBackMem || !s_hdcFrozenMem) return;

    int w = s_vrect.w;
    int h = s_vrect.h;

    BitBlt(s_hdcBackMem, 0, 0, w, h, s_hdcFrozenMem, 0, 0, SRCCOPY);

    if (s_isSelecting || s_hasSelection) {
        RECT sel = s_selectionRect;
        int selW = sel.right - sel.left;
        int selH = sel.bottom - sel.top;

        if (selW > 0 && selH > 0) {
            HPEN hPenCyan = CreatePen(PS_SOLID, 2, RGB(0, 160, 255));
            HPEN hOldPen = (HPEN)SelectObject(s_hdcBackMem, hPenCyan);
            HBRUSH hOldBrush = (HBRUSH)SelectObject(s_hdcBackMem, GetStockObject(NULL_BRUSH));

            Rectangle(s_hdcBackMem, sel.left, sel.top, sel.right, sel.bottom);

            if (selW > 4 && selH > 4) {
                HPEN hPenWhite = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
                SelectObject(s_hdcBackMem, hPenWhite);
                Rectangle(s_hdcBackMem, sel.left + 1, sel.top + 1, sel.right - 1, sel.bottom - 1);
                DeleteObject(hPenWhite);
            }

            SelectObject(s_hdcBackMem, hOldPen);
            SelectObject(s_hdcBackMem, hOldBrush);
            DeleteObject(hPenCyan);

            std::wstring dimText = std::to_wstring(selW) + L" × " + std::to_wstring(selH);
            HFONT hOldFont = (HFONT)SelectObject(s_hdcBackMem, s_hBadgeFont);

            SIZE textSize;
            GetTextExtentPoint32W(s_hdcBackMem, dimText.c_str(), (int)dimText.length(), &textSize);

            int badgeW = textSize.cx + 16;
            int badgeH = textSize.cy + 8;
            int badgeX = sel.left;
            int badgeY = sel.top - badgeH - 6;
            if (badgeY < 8) badgeY = sel.bottom + 6;
            if (badgeX + badgeW > w - 10) badgeX = w - badgeW - 10;
            if (badgeX < 10) badgeX = 10;

            RECT badgeRc = { badgeX, badgeY, badgeX + badgeW, badgeY + badgeH };
            HBRUSH hBadgeBg = CreateSolidBrush(RGB(22, 22, 22));
            FillRect(s_hdcBackMem, &badgeRc, hBadgeBg);
            DeleteObject(hBadgeBg);

            HPEN hBadgePen = CreatePen(PS_SOLID, 1, RGB(0, 160, 255));
            SelectObject(s_hdcBackMem, hBadgePen);
            SelectObject(s_hdcBackMem, GetStockObject(NULL_BRUSH));
            Rectangle(s_hdcBackMem, badgeRc.left, badgeRc.top, badgeRc.right, badgeRc.bottom);
            DeleteObject(hBadgePen);

            SetBkMode(s_hdcBackMem, TRANSPARENT);
            SetTextColor(s_hdcBackMem, RGB(255, 255, 255));
            DrawTextW(s_hdcBackMem, dimText.c_str(), -1, &badgeRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            SelectObject(s_hdcBackMem, hOldFont);
        }
    } else {
        const Strings& str = GetStrings(s_cfg.lang);
        HFONT hOldFont = (HFONT)SelectObject(s_hdcBackMem, s_hOverlayFont);

        SIZE textSize;
        GetTextExtentPoint32W(s_hdcBackMem, str.overlayHint, (int)wcslen(str.overlayHint), &textSize);

        int bannerW = textSize.cx + 36;
        int bannerH = textSize.cy + 16;
        int bannerX = (w - bannerW) / 2;
        int bannerY = 36;

        RECT bannerRc = { bannerX, bannerY, bannerX + bannerW, bannerY + bannerH };
        HBRUSH hBannerBg = CreateSolidBrush(RGB(24, 24, 24));
        FillRect(s_hdcBackMem, &bannerRc, hBannerBg);
        DeleteObject(hBannerBg);

        HPEN hBannerPen = CreatePen(PS_SOLID, 1, RGB(0, 160, 255));
        SelectObject(s_hdcBackMem, hBannerPen);
        SelectObject(s_hdcBackMem, GetStockObject(NULL_BRUSH));
        Rectangle(s_hdcBackMem, bannerRc.left, bannerRc.top, bannerRc.right, bannerRc.bottom);
        DeleteObject(hBannerPen);

        SetBkMode(s_hdcBackMem, TRANSPARENT);
        SetTextColor(s_hdcBackMem, RGB(245, 245, 245));
        DrawTextW(s_hdcBackMem, str.overlayHint, -1, &bannerRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(s_hdcBackMem, hOldFont);
    }

    BitBlt(hdcTarget, 0, 0, w, h, s_hdcBackMem, 0, 0, SRCCOPY);
}

static void FinishCapture(bool canceled) {
    if (!s_hOverlayWnd) return;

    HWND hWnd = s_hOverlayWnd;
    s_hOverlayWnd = NULL;

    int w = s_selectionRect.right - s_selectionRect.left;
    int h = s_selectionRect.bottom - s_selectionRect.top;

    HBITMAP hResult = NULL;
    if (!canceled && s_hasSelection && w > 2 && h > 2 && s_hdcFrozenMem) {
        hResult = CropBitmapFromDC(s_hdcFrozenMem, s_selectionRect.left, s_selectionRect.top, w, h);
    } else {
        canceled = true;
    }

    ShowWindow(hWnd, SW_HIDE);
    DestroyWindow(hWnd);

    MSG msg;
    while (PeekMessageW(&msg, hWnd, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CleanupOverlayBuffers();

    s_isSelecting = false;
    s_hasSelection = false;

    if (s_callback) {
        OverlayCompleteCallback cb = s_callback;
        s_callback = NULL;
        cb(hResult, canceled);
    }
}

bool IsOverlayActive() {
    return (s_hOverlayWnd != NULL);
}

void CancelOverlaySnipping() {
    FinishCapture(true);
}

void ConfirmOverlaySnipping() {
    FinishCapture(false);
}

static LRESULT CALLBACK OverlayWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        PaintOverlay(hdc);
        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        s_ptStart.x = GET_X_LPARAM(lParam);
        s_ptStart.y = GET_Y_LPARAM(lParam);
        s_ptCurrent = s_ptStart;
        s_isSelecting = true;
        s_hasSelection = false;
        SetCapture(hWnd);
        HDC hdc = GetDC(hWnd);
        PaintOverlay(hdc);
        ReleaseDC(hWnd, hdc);
        return 0;
    }

    case WM_MOUSEMOVE: {
        s_ptCurrent.x = GET_X_LPARAM(lParam);
        s_ptCurrent.y = GET_Y_LPARAM(lParam);

        if (s_isSelecting) {
            s_selectionRect = NormalizeRect(s_ptStart, s_ptCurrent);
            s_hasSelection = true;
            HDC hdc = GetDC(hWnd);
            PaintOverlay(hdc);
            ReleaseDC(hWnd, hdc);
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        if (s_isSelecting) {
            ReleaseCapture();
            s_isSelecting = false;
            s_ptCurrent.x = GET_X_LPARAM(lParam);
            s_ptCurrent.y = GET_Y_LPARAM(lParam);
            s_selectionRect = NormalizeRect(s_ptStart, s_ptCurrent);
            int w = s_selectionRect.right - s_selectionRect.left;
            int h = s_selectionRect.bottom - s_selectionRect.top;
            if (w > 5 && h > 5) {
                s_hasSelection = true;
                FinishCapture(false);
            } else {
                s_hasSelection = false;
                HDC hdc = GetDC(hWnd);
                PaintOverlay(hdc);
                ReleaseDC(hWnd, hdc);
            }
        }
        return 0;
    }

    case WM_RBUTTONUP:
        FinishCapture(true);
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE || wParam == VK_SNAPSHOT) {
            FinishCapture(true);
        } else if (wParam == VK_RETURN && s_hasSelection) {
            FinishCapture(false);
        }
        return 0;

    case WM_SETCURSOR:
        SetCursor(LoadCursor(NULL, IDC_CROSS));
        return TRUE;
    }

    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void StartOverlaySnipping(HWND hMainWnd, const AppConfig& cfg, OverlayCompleteCallback callback, HBITMAP hFrozenBmp) {
    if (s_hOverlayWnd) {
        HWND old = s_hOverlayWnd;
        s_hOverlayWnd = NULL;
        ShowWindow(old, SW_HIDE);
        DestroyWindow(old);
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    s_cfg = cfg;
    s_callback = callback;
    s_isSelecting = false;
    s_hasSelection = false;

    HWND hFore = GetForegroundWindow();
    DWORD foreThread = hFore ? GetWindowThreadProcessId(hFore, NULL) : 0;
    DWORD curThread = GetCurrentThreadId();
    if (foreThread && foreThread != curThread) {
        AttachThreadInput(curThread, foreThread, TRUE);
    }

    ClipCursor(NULL);
    ReleaseCapture();
    while (ShowCursor(TRUE) < 0);
    SetCursor(LoadCursor(NULL, IDC_CROSS));

    s_vrect = GetVirtualScreenRect();
    InitOverlayBuffers(s_vrect.w, s_vrect.h, hFrozenBmp);

    static bool s_classRegistered = false;
    static const wchar_t* CLASS_NAME = L"ProstoOverlayClass";

    if (!s_classRegistered) {
        WNDCLASSEXW wc = {0};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = OverlayWndProc;
        wc.hInstance = GetModuleHandleW(NULL);
        wc.hCursor = LoadCursor(NULL, IDC_CROSS);
        wc.hbrBackground = NULL;
        wc.lpszClassName = CLASS_NAME;
        RegisterClassExW(&wc);
        s_classRegistered = true;
    }

    s_hOverlayWnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        CLASS_NAME,
        L"Prosto Overlay",
        WS_POPUP | WS_VISIBLE,
        s_vrect.x, s_vrect.y, s_vrect.w, s_vrect.h,
        NULL, NULL, GetModuleHandleW(NULL), NULL
    );

    ApplyWindowDarkMode(s_hOverlayWnd);

    SetWindowPos(s_hOverlayWnd, HWND_TOPMOST, s_vrect.x, s_vrect.y, s_vrect.w, s_vrect.h, SWP_SHOWWINDOW);
    BringWindowToTop(s_hOverlayWnd);
    SetForegroundWindow(s_hOverlayWnd);
    SetActiveWindow(s_hOverlayWnd);
    SetFocus(s_hOverlayWnd);

    if (foreThread && foreThread != curThread) {
        AttachThreadInput(curThread, foreThread, FALSE);
    }

    HDC hdc = GetDC(s_hOverlayWnd);
    PaintOverlay(hdc);
    ReleaseDC(s_hOverlayWnd, hdc);
}
