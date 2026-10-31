@echo off
set "BIN=C:\Users\denis\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
set "GXX=%BIN%\g++.exe"
set "WINDRES=%BIN%\windres.exe"
set "OUT_DIR=%~dp0"
set "LOG=%OUT_DIR%build_status.txt"

powershell -NoProfile -Command "Get-Process -Name Prosto,WinSnipper -ErrorAction SilentlyContinue | Stop-Process -Force" >nul 2>&1

reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v "WinSnipper" /f >nul 2>&1
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v "Prosto" /t REG_SZ /d "\"C:\Users\denis\Desktop\Prosto.exe\" --autostart" /f >nul 2>&1

echo COMPILING_RESOURCES > "%LOG%"
"%WINDRES%" -i "%OUT_DIR%app.rc" -o "%OUT_DIR%app_res.o"
if %ERRORLEVEL% NEQ 0 (
    echo RES_ERROR >> "%LOG%"
    exit /b 1
)

echo COMPILING_GXX >> "%LOG%"
"%GXX%" -O3 -mwindows -std=c++17 ^
    "%OUT_DIR%main.cpp" ^
    "%OUT_DIR%config.cpp" ^
    "%OUT_DIR%capture.cpp" ^
    "%OUT_DIR%overlay.cpp" ^
    "%OUT_DIR%settings_dialog.cpp" ^
    "%OUT_DIR%app_res.o" ^
    -o "%OUT_DIR%Prosto.exe" ^
    -static-libgcc -static-libstdc++ -static -lpthread ^
    -ldwmapi -luxtheme -lgdiplus -lgdi32 -luser32 -lshell32 -lcomctl32 -lshlwapi -lpsapi -lwinmm -lole32 -loleaut32 -luuid

if %ERRORLEVEL% NEQ 0 (
    echo GXX_ERROR >> "%LOG%"
    exit /b 1
)

echo COPYING >> "%LOG%"
copy /Y "%OUT_DIR%Prosto.exe" "C:\Users\denis\Desktop\Prosto.exe" >nul 2>&1

if exist "C:\Users\denis\Desktop\WinSnipper.exe" del /F /Q "C:\Users\denis\Desktop\WinSnipper.exe" >nul 2>&1
if exist "%OUT_DIR%WinSnipper.exe" del /F /Q "%OUT_DIR%WinSnipper.exe" >nul 2>&1
if exist "C:\Users\denis\Desktop\prosto_config.json" del /F /Q "C:\Users\denis\Desktop\prosto_config.json" >nul 2>&1
if exist "C:\Users\denis\Desktop\winsnipper_config.json" del /F /Q "C:\Users\denis\Desktop\winsnipper_config.json" >nul 2>&1
if exist "C:\Users\denis\Desktop\prosto_config.txt" del /F /Q "C:\Users\denis\Desktop\prosto_config.txt" >nul 2>&1
if exist "C:\Users\denis\Desktop\winsnipper_config.txt" del /F /Q "C:\Users\denis\Desktop\winsnipper_config.txt" >nul 2>&1

del /F /Q "%OUT_DIR%app_res.o" >nul 2>&1
del /F /Q "%OUT_DIR%test_write.txt" >nul 2>&1
del /F /Q "%OUT_DIR%test.bat" >nul 2>&1
del /F /Q "%OUT_DIR%batch_result.txt" >nul 2>&1
del /F /Q "%OUT_DIR%check_env*.bat" >nul 2>&1
del /F /Q "%OUT_DIR%env_info*.txt" >nul 2>&1
del /F /Q "%OUT_DIR%env_info*.md" >nul 2>&1
del /F /Q "%OUT_DIR%run_env.bat" >nul 2>&1
del /F /Q "%OUT_DIR%test_out.cmd" >nul 2>&1
del /F /Q "%OUT_DIR%query_reg.bat" >nul 2>&1
del /F /Q "%OUT_DIR%reg_vals.txt" >nul 2>&1
del /F /Q "%OUT_DIR%build_log.cmd" >nul 2>&1
del /F /Q "%OUT_DIR%gxx_err.txt" >nul 2>&1
del /F /Q "%OUT_DIR%run_compile.bat" >nul 2>&1

echo SUCCESS >> "%LOG%"
