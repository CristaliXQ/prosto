#pragma once
#include <string>

enum class Lang {
    RU,
    EN
};

struct Strings {
    const wchar_t* appTitle;
    const wchar_t* btnNew;
    const wchar_t* btnCopy;
    const wchar_t* btnSave;
    const wchar_t* btnSettings;
    const wchar_t* btnClear;
    const wchar_t* modeRect;
    const wchar_t* modeFullScreen;
    const wchar_t* delayNone;
    const wchar_t* delay3s;
    const wchar_t* delay5s;
    const wchar_t* delay10s;
    const wchar_t* placeholderTitle;
    const wchar_t* placeholderSub;
    const wchar_t* statusReady;
    const wchar_t* statusCopied;
    const wchar_t* statusSaved;
    const wchar_t* statusCanceled;
    const wchar_t* statusWait;
    const wchar_t* hotkeyPrefix;
    const wchar_t* overlayHint;
    const wchar_t* overlayCopy;
    const wchar_t* overlaySave;
    const wchar_t* overlayCancel;
    const wchar_t* settingsTitle;
    const wchar_t* settingsLang;
    const wchar_t* settingsModeLabel;
    const wchar_t* settingsHotkeyLabel;
    const wchar_t* settingsChangeKey;
    const wchar_t* settingsPressKeyPrompt;
    const wchar_t* settingsDisableWinSnipping;
    const wchar_t* settingsAutoCopy;
    const wchar_t* settingsShowWindow;
    const wchar_t* settingsPlaySound;
    const wchar_t* settingsMinToTray;
    const wchar_t* settingsShowTray;
    const wchar_t* settingsRunStartup;
    const wchar_t* settingsAutoSave;
    const wchar_t* settingsBrowseBtn;
    const wchar_t* settingsFolderPrompt;
    const wchar_t* statusFolderSaved;
    const wchar_t* settingsSaveBtn;
    const wchar_t* settingsCancelBtn;
    const wchar_t* trayNew;
    const wchar_t* trayShow;
    const wchar_t* traySettings;
    const wchar_t* trayExit;
    const wchar_t* filterSave;
};

inline const Strings& GetStrings(Lang lang) {
    static const Strings ru = {
        L"Prosto",
        L"+ Создать",
        L"Копировать",
        L"Сохранить",
        L"Настройки",
        L"Очистить",
        L"Прямоугольник",
        L"Весь экран",
        L"Без задержки",
        L"Задержка 3 сек",
        L"Задержка 5 сек",
        L"Задержка 10 сек",
        L"Создайте снимок экрана",
        L"Нажмите «+ Создать» или горячую клавишу для выделения области",
        L"Готов к работе",
        L"Снимок скопирован в буфер обмена!",
        L"Снимок успешно сохранен!",
        L"Выделение отменено",
        L"Снимок через %d сек...",
        L"Клавиша: ",
        L"Выделите область экрана (Esc — отмена, Enter — подтвердить)",
        L"В буфер",
        L"Сохранить",
        L"Отмена",
        L"Настройки Prosto",
        L"Язык интерфейса:",
        L"Режим снимка:",
        L"Горячая клавиша для создания снимка:",
        L"Назначить клавишу...",
        L"Нажмите клавишу...",
        L"Отключить стандартные Ножницы Windows на PrintScreen",
        L"Автоматически копировать снимок в буфер обмена",
        L"Открывать главное окно после создания снимка",
        L"Звуковой сигнал при захвате",
        L"Сворачивать в системный трей при закрытии",
        L"Отображать значок в системном трее",
        L"Запускать вместе с Windows (автозапуск)",
        L"Автоматически сохранять снимки в папку",
        L"Обзор...",
        L"Выберите папку для сохранения снимков экрана",
        L"Снимок сохранен в папку!",
        L"Сохранить настройки",
        L"Отмена",
        L"Создать снимок",
        L"Показать главное окно",
        L"Настройки...",
        L"Выход",
        L"Изображение PNG (*.png)\0*.png\0Изображение JPEG (*.jpg)\0*.jpg\0Все файлы (*.*)\0*.*\0"
    };

    static const Strings en = {
        L"Prosto",
        L"+ New",
        L"Copy",
        L"Save",
        L"Settings",
        L"Clear",
        L"Rectangle",
        L"Full Screen",
        L"No delay",
        L"3s delay",
        L"5s delay",
        L"10s delay",
        L"Capture your screen",
        L"Click '+ New' or press hotkey to snip an area",
        L"Ready",
        L"Screenshot copied to clipboard!",
        L"Screenshot saved successfully!",
        L"Capture canceled",
        L"Snip in %d seconds...",
        L"Hotkey: ",
        L"Select screen area (Esc to cancel, Enter to confirm)",
        L"Copy",
        L"Save",
        L"Cancel",
        L"Prosto Settings",
        L"Interface Language:",
        L"Capture Mode:",
        L"Global capture hotkey:",
        L"Assign hotkey...",
        L"Press any key...",
        L"Disable default Windows Snipping Tool on PrintScreen",
        L"Automatically copy screenshot to clipboard",
        L"Open main window after capture",
        L"Play sound on capture",
        L"Minimize to system tray on close",
        L"Show icon in system tray",
        L"Launch at Windows startup",
        L"Automatically save screenshots to folder",
        L"Browse...",
        L"Select a folder to save screenshots",
        L"Screenshot saved to folder!",
        L"Save Settings",
        L"Cancel",
        L"New snip",
        L"Show window",
        L"Settings...",
        L"Exit",
        L"PNG Image (*.png)\0*.png\0JPEG Image (*.jpg)\0*.jpg\0All Files (*.*)\0*.*\0"
    };

    return (lang == Lang::RU) ? ru : en;
}
