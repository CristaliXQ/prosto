#!/usr/bin/env bash
set -e

echo "=== Prosto Linux Installer ==="

# 1. Install dependencies
if command -v pacman &>/dev/null; then
    echo "[*] Обнаружен Arch / CachyOS. Установка зависимостей через pacman..."
    sudo pacman -S --needed --noconfirm base-devel cmake qt6-base qt6-wayland libcanberra grim wl-clipboard
elif command -v apt-get &>/dev/null; then
    echo "[*] Обнаружен Debian / Ubuntu. Установка зависимостей через apt..."
    sudo apt-get update
    sudo apt-get install -y build-essential cmake qt6-base-dev qt6-wayland libcanberra-gtk3-module libcanberra-gtk-module wl-clipboard
elif command -v dnf &>/dev/null; then
    echo "[*] Обнаружен Fedora. Установка зависимостей через dnf..."
    sudo dnf install -y gcc-c++ cmake qt6-qtbase-devel qt6-qtwayland libcanberra-gtk3 wl-clipboard
fi

# 2. Build
echo "[*] Сборка Prosto..."
mkdir -p build
cd build
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr ..
cmake --build . --parallel $(nproc)

# 3. Install
echo "[*] Установка в систему..."
sudo cmake --install .

# 4. Configure KDE Plasma PrintScreen shortcut if running KDE
if command -v kwriteconfig6 &>/dev/null; then
    echo "[*] Настройка горячей клавиши PrintScreen для KDE Plasma 6..."
    kwriteconfig6 --file kglobalshortcutsrc --group "prosto.desktop" --key "_launch" "Print,Print,Prosto Snipping Tool"
    kwriteconfig6 --file kglobalshortcutsrc --group "prosto.desktop" --key "Snip" "Print,Print,New Snip"
    qdbus org.kde.KWin /KWin reconfigure 2>/dev/null || true
elif command -v kwriteconfig5 &>/dev/null; then
    echo "[*] Настройка горячей клавиши PrintScreen для KDE Plasma 5..."
    kwriteconfig5 --file kglobalshortcutsrc --group "prosto.desktop" --key "_launch" "Print,Print,Prosto Snipping Tool"
    qdbus org.kde.KWin /KWin reconfigure 2>/dev/null || true
fi

echo "=== Установка успешно завершена! ==="
echo "Запустить: prosto"
echo "Создать снимок: prosto --snip"
