#pragma once
#include <QPixmap>
#include <QRect>
#include <QString>
#include "config_manager.h"

class CaptureManager {
public:
    static QRect getVirtualGeometry();
    static QPixmap captureVirtualDesktop();
    static QPixmap cropPixmap(const QPixmap& src, const QRect& rect);
    static bool copyToClipboard(const QPixmap& pixmap);
    static bool saveToFile(const QPixmap& pixmap, const QString& filePath);
    static QString generateAutoSaveFilename(const QString& targetFolder, const QString& format = "png");
    static void playShutterSound();
};
