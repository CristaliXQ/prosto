#pragma once
#include <windows.h>
#include <string>

struct ScreenRect {
    int x;
    int y;
    int w;
    int h;
};

ScreenRect GetVirtualScreenRect();
HBITMAP CaptureScreen(const ScreenRect& rect);
HBITMAP CropBitmap(HBITMAP hSrc, int x, int y, int w, int h);
HBITMAP CropBitmapFromDC(HDC hSrcDC, int x, int y, int w, int h);
bool CopyBitmapToClipboard(HWND hWndOwner, HBITMAP hBitmap);
bool SaveBitmapToFile(HBITMAP hBitmap, const std::wstring& filePath);
void PlayCaptureSound();
