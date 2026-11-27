# Prosto для Linux (CachyOS / Arch / Ubuntu)

Нативная адаптация легковесных ножниц **Prosto** для Linux под Wayland и X11 на базе Qt6.

## Возможности
- Захват прямоугольной области или полного экрана.
- Заморозка экрана с затемнением и лупой (пиксельная сетка + отображение HEX/RGB).
- Отображение размеров выделения (`W × H`).
- Плавающая панель действий: `В буфер`, `Сохранить`, `Отмена`.
- Автоматическое копирование в системный буфер обмена (`wl-copy` / `xclip` / Qt).
- Автоматическое сохранение в папку снимков (`~/Pictures/Screenshots`).
- Звуковой эффект затвора камеры.
- Системный трей с быстрым меню.
- Поддержка одиночного процесса (Single Instance IPC): вызов `prosto --snip` мгновенно активирует оверлей без задержки запуска.
- Поддержка русского и английского языков (RU / EN).

## Установка на CachyOS / Arch Linux

### Вариант 1: Сборка через PKGBUILD (Рекомендуется)
```bash
cd linux
makepkg -si
```

### Вариант 2: Автоматический скрипт установки
```bash
cd linux
chmod +x install.sh
./install.sh
```

### Вариант 3: Ручная сборка через CMake
```bash
sudo pacman -S cmake qt6-base qt6-wayland libcanberra
cd linux
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr ..
cmake --build . -j$(nproc)
sudo cmake --install .
```

## Настройка горячей клавиши (PrintScreen)
В настройках вашей рабочей среды (KDE Plasma, GNOME, Hyprland):
- **Команда:** `prosto --snip`
- **Клавиша:** `PrintScreen` (или любое желаемое сочетание)
