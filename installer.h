#pragma once
#include <windows.h>

bool ShouldRunInstaller(LPSTR lpCmdLine);
int RunInstaller(HINSTANCE hInstance, LPSTR lpCmdLine);
