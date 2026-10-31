#pragma once
#include <windows.h>
#include "config.h"

typedef void (*OverlayCompleteCallback)(HBITMAP hCropped, bool canceled);

void StartOverlaySnipping(HWND hMainWnd, const AppConfig& cfg, OverlayCompleteCallback callback, HBITMAP hFrozenBmp = NULL);
bool IsOverlayActive();
void CancelOverlaySnipping();
void ConfirmOverlaySnipping();
