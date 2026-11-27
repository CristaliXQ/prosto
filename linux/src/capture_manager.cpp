#include "capture_manager.h"
#include <QGuiApplication>
#include <QScreen>
#include <QPainter>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QProcess>
#include <QApplication>
#include <QFile>

QRect CaptureManager::getVirtualGeometry() {
    QRect totalRect;
    const auto screens = QGuiApplication::screens();
    for (QScreen* screen : screens) {
        if (screen) {
            totalRect = totalRect.united(screen->geometry());
        }
    }
    if (totalRect.isEmpty()) {
        QScreen* primary = QGuiApplication::primaryScreen();
        if (primary) totalRect = primary->geometry();
    }
    return totalRect;
}

QPixmap CaptureManager::captureVirtualDesktop() {
    QRect totalRect = getVirtualGeometry();
    if (totalRect.isEmpty()) return QPixmap();

    QPixmap composite(totalRect.size());
    composite.fill(Qt::black);

    bool anyGrabbed = false;
    QPainter painter(&composite);

    const auto screens = QGuiApplication::screens();
    for (QScreen* screen : screens) {
        if (!screen) continue;
        QRect geom = screen->geometry();
        QPixmap screenPix = screen->grabWindow(0);
        if (!screenPix.isNull() && screenPix.width() > 0 && screenPix.height() > 0) {
            // Draw relative to totalRect.topLeft()
            QPoint offset = geom.topLeft() - totalRect.topLeft();
            painter.drawPixmap(offset, screenPix);
            anyGrabbed = true;
        }
    }
    painter.end();

    if (anyGrabbed) {
        return composite;
    }

    // Wayland external fallback grabbers if direct grabWindow is restricted
    QString tempFile = QDir::tempPath() + QString("/prosto_grab_%1.png").arg(QDateTime::currentMSecsSinceEpoch());
    QStringList commands = {
        QString("grim %1").arg(tempFile),
        QString("spectacle -b -n -o %1").arg(tempFile),
        QString("gnome-screenshot -f %1").arg(tempFile),
        QString("import -window root %1").arg(tempFile),
        QString("scrot %1").arg(tempFile)
    };

    for (const QString& cmd : commands) {
        QStringList parts = cmd.split(' ', Qt::SkipEmptyParts);
        QString program = parts.takeFirst();
        int code = QProcess::execute(program, parts);
        if (code == 0 && QFile::exists(tempFile)) {
            QPixmap pix(tempFile);
            QFile::remove(tempFile);
            if (!pix.isNull()) {
                return pix;
            }
        }
    }

    return composite;
}

QPixmap CaptureManager::cropPixmap(const QPixmap& src, const QRect& rect) {
    if (src.isNull() || !rect.isValid()) return QPixmap();
    return src.copy(rect);
}

bool CaptureManager::copyToClipboard(const QPixmap& pixmap) {
    if (pixmap.isNull()) return false;
    QClipboard* cb = QGuiApplication::clipboard();
    cb->setPixmap(pixmap, QClipboard::Clipboard);
    cb->setPixmap(pixmap, QClipboard::Selection);
    return true;
}

bool CaptureManager::saveToFile(const QPixmap& pixmap, const QString& filePath) {
    if (pixmap.isNull() || filePath.isEmpty()) return false;
    QString ext = "PNG";
    if (filePath.endsWith(".jpg", Qt::CaseInsensitive) || filePath.endsWith(".jpeg", Qt::CaseInsensitive)) {
        ext = "JPG";
    }
    return pixmap.save(filePath, ext.toLatin1().constData(), 95);
}

QString CaptureManager::generateAutoSaveFilename(const QString& targetFolder, const QString& format) {
    QDir dir(targetFolder);
    dir.mkpath(".");
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd_hh-mm-ss");
    return dir.filePath(QString("Screenshot_%1.%2").arg(timestamp, format));
}

void CaptureManager::playShutterSound() {
    // 1. Try freedesktop camera-shutter sounds via common command-line players
    const QString soundPath = "/usr/share/sounds/freedesktop/stereo/camera-shutter.oga";
    if (QFile::exists(soundPath)) {
        if (QProcess::startDetached("canberra-gtk-play", QStringList() << "-i" << "camera-shutter")) return;
        if (QProcess::startDetached("paplay", QStringList() << soundPath)) return;
        if (QProcess::startDetached("pw-play", QStringList() << soundPath)) return;
        if (QProcess::startDetached("aplay", QStringList() << soundPath)) return;
    } else {
        if (QProcess::startDetached("canberra-gtk-play", QStringList() << "-i" << "camera-shutter")) return;
    }
    QApplication::beep();
}
