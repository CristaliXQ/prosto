#include "capture.h"
#include <gdiplus.h>
#include <vector>
#include <mmsystem.h>

ScreenRect GetVirtualScreenRect() {
    ScreenRect r;
    r.x = GetSystemMetrics(SM_XVIRTUALSCREEN);
    r.y = GetSystemMetrics(SM_YVIRTUALSCREEN);
    r.w = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    r.h = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    return r;
}

HBITMAP CaptureScreen(const ScreenRect& rect) {
    if (rect.w <= 0 || rect.h <= 0) return NULL;

    HDC hScreenDC = GetDC(NULL);
    bool createdDC = false;
    if (!hScreenDC) {
        hScreenDC = CreateDCW(L"DISPLAY", NULL, NULL, NULL);
        createdDC = true;
    }
    if (!hScreenDC) return NULL;

    HDC hMemDC = CreateCompatibleDC(hScreenDC);

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = rect.w;
    bmi.bmiHeader.biHeight = -rect.h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* pBits = NULL;
    HBITMAP hBitmap = CreateDIBSection(hScreenDC, &bmi, DIB_RGB_COLORS, &pBits, NULL, 0);
    if (!hBitmap) {
        hBitmap = CreateCompatibleBitmap(hScreenDC, rect.w, rect.h);
    }

    HBITMAP hOldBmp = (HBITMAP)SelectObject(hMemDC, hBitmap);

    BOOL ok = BitBlt(hMemDC, 0, 0, rect.w, rect.h, hScreenDC, rect.x, rect.y, SRCCOPY | CAPTUREBLT);
    if (!ok) {
        BitBlt(hMemDC, 0, 0, rect.w, rect.h, hScreenDC, rect.x, rect.y, SRCCOPY);
    }
    GdiFlush();

    if (pBits) {
        DWORD* p = (DWORD*)pBits;
        int count = rect.w * rect.h;
        for (int i = 0; i < count; ++i) {
            p[i] |= 0xFF000000;
        }
    }

    SelectObject(hMemDC, hOldBmp);
    DeleteDC(hMemDC);
    if (createdDC) {
        DeleteDC(hScreenDC);
    } else {
        ReleaseDC(NULL, hScreenDC);
    }

    return hBitmap;
}

HBITMAP CropBitmapFromDC(HDC hSrcDC, int x, int y, int w, int h) {
    if (!hSrcDC || w <= 0 || h <= 0) return NULL;

    HDC hScreenDC = GetDC(NULL);
    HDC hDstDC = CreateCompatibleDC(hScreenDC);

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* pBits = NULL;
    HBITMAP hDstBitmap = CreateDIBSection(hScreenDC, &bmi, DIB_RGB_COLORS, &pBits, NULL, 0);
    if (!hDstBitmap) {
        hDstBitmap = CreateCompatibleBitmap(hScreenDC, w, h);
    }

    HBITMAP hOldDst = (HBITMAP)SelectObject(hDstDC, hDstBitmap);

    BitBlt(hDstDC, 0, 0, w, h, hSrcDC, x, y, SRCCOPY);
    GdiFlush();

    if (pBits) {
        DWORD* p = (DWORD*)pBits;
        int count = w * h;
        for (int i = 0; i < count; ++i) {
            p[i] |= 0xFF000000;
        }
    }

    SelectObject(hDstDC, hOldDst);
    DeleteDC(hDstDC);
    ReleaseDC(NULL, hScreenDC);

    return hDstBitmap;
}

HBITMAP CropBitmap(HBITMAP hSrc, int x, int y, int w, int h) {
    if (!hSrc || w <= 0 || h <= 0) return NULL;

    HDC hScreenDC = GetDC(NULL);
    HDC hSrcDC = CreateCompatibleDC(hScreenDC);
    HBITMAP hOldSrc = (HBITMAP)SelectObject(hSrcDC, hSrc);

    HBITMAP hDstBitmap = NULL;
    if (hOldSrc != NULL) {
        hDstBitmap = CropBitmapFromDC(hSrcDC, x, y, w, h);
        SelectObject(hSrcDC, hOldSrc);
    }

    DeleteDC(hSrcDC);
    ReleaseDC(NULL, hScreenDC);

    return hDstBitmap;
}

bool CopyBitmapToClipboard(HWND hWndOwner, HBITMAP hBitmap) {
    if (!hBitmap) return false;

    BITMAP bm;
    GetObject(hBitmap, sizeof(bm), &bm);

    BITMAPINFO bi = {0};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = bm.bmWidth;
    bi.bmiHeader.biHeight = bm.bmHeight;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    DWORD dwSize = bm.bmWidth * bm.bmHeight * 4;
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + dwSize);
    if (!hMem) return false;

    BYTE* pMem = (BYTE*)GlobalLock(hMem);
    memcpy(pMem, &bi.bmiHeader, sizeof(BITMAPINFOHEADER));

    HDC hDC = GetDC(NULL);
    GetDIBits(hDC, hBitmap, 0, bm.bmHeight, pMem + sizeof(BITMAPINFOHEADER), &bi, DIB_RGB_COLORS);
    ReleaseDC(NULL, hDC);

    DWORD* pPixels = (DWORD*)(pMem + sizeof(BITMAPINFOHEADER));
    int pixelCount = bm.bmWidth * bm.bmHeight;
    for (int i = 0; i < pixelCount; ++i) {
        pPixels[i] |= 0xFF000000;
    }

    GlobalUnlock(hMem);

    bool opened = false;
    for (int retry = 0; retry < 5; ++retry) {
        if (OpenClipboard(hWndOwner)) {
            opened = true;
            break;
        }
        Sleep(10);
    }

    if (!opened) {
        GlobalFree(hMem);
        return false;
    }

    EmptyClipboard();
    SetClipboardData(CF_DIB, hMem);
    CloseClipboard();

    return true;
}

static int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;

    std::vector<BYTE> buffer(size);
    Gdiplus::ImageCodecInfo* pImageCodecInfo = (Gdiplus::ImageCodecInfo*)buffer.data();
    Gdiplus::GetImageEncoders(num, size, pImageCodecInfo);

    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid;
            return (int)j;
        }
    }
    return -1;
}

bool SaveBitmapToFile(HBITMAP hBitmap, const std::wstring& filePath) {
    if (!hBitmap) return false;

    Gdiplus::Bitmap bmp(hBitmap, NULL);
    CLSID clsid;

    std::wstring ext = L"";
    size_t dot = filePath.find_last_of(L'.');
    if (dot != std::wstring::npos) {
        ext = filePath.substr(dot);
        for (auto& c : ext) c = towlower(c);
    }

    if (ext == L".jpg" || ext == L".jpeg") {
        if (GetEncoderClsid(L"image/jpeg", &clsid) < 0) return false;
    } else {
        if (GetEncoderClsid(L"image/png", &clsid) < 0) return false;
    }

    Gdiplus::Status status = bmp.Save(filePath.c_str(), &clsid, NULL);
    return (status == Gdiplus::Ok);
}

void PlayCaptureSound() {
    if (!PlaySoundW(L"Camera", NULL, SND_ALIAS | SND_ASYNC | SND_NODEFAULT)) {
        MessageBeep(MB_OK);
    }
}
