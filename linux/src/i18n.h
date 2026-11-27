#pragma once
#include <string>

enum class Lang {
    RU,
    EN
};

struct Strings {
    const char* appTitle;
    const char* btnNew;
    const char* btnCopy;
    const char* btnSave;
    const char* btnSettings;
    const char* btnClear;
    const char* modeRect;
    const char* modeFullScreen;
    const char* delayNone;
    const char* delay3s;
    const char* delay5s;
    const char* delay10s;
    const char* placeholderTitle;
    const char* placeholderSub;
    const char* statusReady;
    const char* statusCopied;
    const char* statusSaved;
    const char* statusCanceled;
    const char* statusWait;
    const char* hotkeyPrefix;
    const char* overlayHint;
    const char* overlayCopy;
    const char* overlaySave;
    const char* overlayCancel;
    const char* settingsTitle;
    const char* settingsLang;
    const char* settingsModeLabel;
    const char* settingsHotkeyLabel;
    const char* settingsChangeKey;
    const char* settingsPressKeyPrompt;
    const char* settingsDisableWinSnipping;
    const char* settingsAutoCopy;
    const char* settingsShowWindow;
    const char* settingsPlaySound;
    const char* settingsMinToTray;
    const char* settingsShowTray;
    const char* settingsRunStartup;
    const char* settingsAutoSave;
    const char* settingsBrowseBtn;
    const char* settingsFolderPrompt;
    const char* statusFolderSaved;
    const char* settingsSaveBtn;
    const char* settingsCancelBtn;
    const char* trayNew;
    const char* trayShow;
    const char* traySettings;
    const char* trayExit;
    const char* filterSave;
};

inline const Strings& GetStrings(Lang lang) {
    static const Strings ru = {
        "Prosto",
        "+ Создать",
        "Копировать",
        "Сохранить",
        "Настройки",
        "Очистить",
        "Прямоугольник",
        "Весь экран",
        "Без задержки",
        "Задержка 3 сек",
        "Задержка 5 сек",
        "Задержка 10 сек",
        "Создайте снимок экрана",
        "Нажмите «+ Создать» или горячую клавишу для выделения области",
        "Готов к работе",
        "Снимок скопирован в буфер обмена!",
        "Снимок успешно сохранен!",
        "Выделение отменено",
        "Снимок через %d сек...",
        "Клавиша: ",
        "Выделите область экрана (Esc — отмена, Enter — подтвердить)",
        "В буфер",
        "Сохранить",
        "Отмена",
        "Настройки Prosto",
        "Язык интерфейса:",
        "Режим снимка:",
        "Горячая клавиша для создания снимка:",
        "Назначить клавишу...",
        "Нажмите клавишу...",
        "Перехватывать системный PrintScreen",
        "Автоматически копировать снимок в буфер обмена",
        "Открывать главное окно после создания снимка",
        "Звуковой сигнал при захвате",
        "Сворачивать в системный трей при закрытии",
        "Отображать значок в системном трее",
        "Запускать вместе с системой (автозапуск)",
        "Автоматически сохранять снимки в папку",
        "Обзор...",
        "Выберите папку для сохранения снимков экрана",
        "Снимок сохранен в папку!",
        "Сохранить настройки",
        "Отмена",
        "Создать снимок",
        "Показать главное окно",
        "Настройки...",
        "Выход",
        "Изображения PNG (*.png);;Изображения JPEG (*.jpg);;Все файлы (*.*)"
    };

    static const Strings en = {
        "Prosto",
        "+ New",
        "Copy",
        "Save",
        "Settings",
        "Clear",
        "Rectangle",
        "Full Screen",
        "No delay",
        "3s delay",
        "5s delay",
        "10s delay",
        "Capture your screen",
        "Click '+ New' or press hotkey to snip an area",
        "Ready",
        "Screenshot copied to clipboard!",
        "Screenshot saved successfully!",
        "Capture canceled",
        "Snip in %d seconds...",
        "Hotkey: ",
        "Select screen area (Esc to cancel, Enter to confirm)",
        "Copy",
        "Save",
        "Cancel",
        "Prosto Settings",
        "Interface Language:",
        "Capture Mode:",
        "Global capture hotkey:",
        "Assign hotkey...",
        "Press any key...",
        "Intercept system PrintScreen",
        "Automatically copy screenshot to clipboard",
        "Open main window after capture",
        "Play sound on capture",
        "Minimize to system tray on close",
        "Show icon in system tray",
        "Launch at system startup",
        "Automatically save screenshots to folder",
        "Browse...",
        "Select a folder to save screenshots",
        "Screenshot saved to folder!",
        "Save Settings",
        "Cancel",
        "New snip",
        "Show window",
        "Settings...",
        "Exit",
        "PNG Image (*.png);;JPEG Image (*.jpg);;All Files (*.*)"
    };

    return (lang == Lang::RU) ? ru : en;
}
