#include "overlay_widget.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QGuiApplication>
#include <QScreen>
#include <algorithm>

OverlayWidget::OverlayWidget(const QPixmap& frozenScreen, const AppConfig& cfg, QWidget* parent)
    : QWidget(parent), m_frozenScreen(frozenScreen), m_cfg(cfg) {
    setWindowFlags(Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint | Qt::Tool);
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAttribute(Qt::WA_NoSystemBackground);
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);

    // Cover full virtual desktop
    QRect totalRect;
    for (QScreen* s : QGuiApplication::screens()) {
        totalRect = totalRect.united(s->geometry());
    }
    setGeometry(totalRect);
}

QRect OverlayWidget::getNormalizedSelection() const {
    int x1 = std::min(m_startPoint.x(), m_currentPoint.x());
    int y1 = std::min(m_startPoint.y(), m_currentPoint.y());
    int x2 = std::max(m_startPoint.x(), m_currentPoint.x());
    int y2 = std::max(m_startPoint.y(), m_currentPoint.y());

    // Clamp inside window geometry
    x1 = std::max(0, std::min(x1, width()));
    y1 = std::max(0, std::min(y1, height()));
    x2 = std::max(0, std::min(x2, width()));
    y2 = std::max(0, std::min(y2, height()));

    return QRect(QPoint(x1, y1), QPoint(x2, y2));
}

void OverlayWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // 1. Draw base frozen screenshot
    p.drawPixmap(0, 0, m_frozenScreen);

    // 2. Dimmed mask overlay
    QRect sel = (m_isSelecting || m_hasSelection) ? getNormalizedSelection() : QRect();
    QColor dimColor(0, 0, 0, 110);

    if (sel.isValid() && sel.width() > 1 && sel.height() > 1) {
        // Draw 4 dimmed rectangles around the selection
        p.fillRect(0, 0, width(), sel.top(), dimColor);
        p.fillRect(0, sel.bottom() + 1, width(), height() - sel.bottom() - 1, dimColor);
        p.fillRect(0, sel.top(), sel.left(), sel.height() + 1, dimColor);
        p.fillRect(sel.right() + 1, sel.top(), width() - sel.right() - 1, sel.height() + 1, dimColor);

        // 3. Selection border: cyan 2px + inner white 1px
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setPen(QPen(QColor(0, 160, 255), 2));
        p.setBrush(Qt::NoBrush);
        p.drawRect(sel);

        if (sel.width() > 4 && sel.height() > 4) {
            p.setPen(QPen(Qt::white, 1));
            p.drawRect(sel.adjusted(1, 1, -1, -1));
        }

        p.setRenderHint(QPainter::Antialiasing, true);

        // 4. Dimension badge (W × H)
        QString dimText = QString("%1 × %2").arg(sel.width()).arg(sel.height());
        QFont font("Segoe UI", 9, QFont::DemiBold);
        p.setFont(font);
        QFontMetrics fm(font);
        int tw = fm.horizontalAdvance(dimText);
        int th = fm.height();

        int bw = tw + 16;
        int bh = th + 8;
        int bx = sel.left();
        int by = sel.top() - bh - 6;
        if (by < 8) by = sel.bottom() + 6;
        if (bx + bw > width() - 8) bx = width() - bw - 8;
        if (bx < 8) bx = 8;

        QRect badgeRect(bx, by, bw, bh);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(22, 22, 22, 220));
        p.drawRoundedRect(badgeRect, 4, 4);

        p.setPen(Qt::white);
        p.drawText(badgeRect, Qt::AlignCenter, dimText);

        // 5. Action buttons bar (when not actively dragging)
        if (m_hasSelection && !m_isSelecting) {
            QRect barRect = getButtonsBarRect();
            drawButtonsBar(p, barRect);
        }
    } else {
        // Full screen dimmed if no selection yet
        p.fillRect(rect(), dimColor);

        // Center hint text
        const auto& s = GetStrings(m_cfg.lang);
        QString hint = QString::fromUtf8(s.overlayHint);
        QFont hintFont("Segoe UI", 12, QFont::Normal);
        p.setFont(hintFont);
        p.setPen(QColor(240, 240, 240));
        p.drawText(rect(), Qt::AlignCenter, hint);
    }

    // 6. Draw magnifier loupe when actively dragging
    if (m_isSelecting) {
        drawLoupe(p, m_currentPoint);
    }
}

QRect OverlayWidget::getButtonsBarRect() const {
    QRect sel = getNormalizedSelection();
    int barW = 260;
    int barH = 34;

    int bx = sel.right() - barW;
    int by = sel.bottom() + 8;

    if (by + barH > height() - 8) {
        by = sel.bottom() - barH - 8;
    }
    if (bx < 8) bx = 8;
    if (bx + barW > width() - 8) bx = width() - barW - 8;

    return QRect(bx, by, barW, barH);
}

void OverlayWidget::drawButtonsBar(QPainter& p, const QRect& barRect) {
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor(60, 60, 65), 1));
    p.setBrush(QColor(26, 26, 30, 235));
    p.drawRoundedRect(barRect, 6, 6);

    const auto& s = GetStrings(m_cfg.lang);
    int btnW = (barRect.width() - 16) / 3;
    int btnH = barRect.height() - 8;
    int y = barRect.top() + 4;

    m_btnCopyRect = QRect(barRect.left() + 4, y, btnW, btnH);
    m_btnSaveRect = QRect(barRect.left() + 8 + btnW, y, btnW, btnH);
    m_btnCancelRect = QRect(barRect.left() + 12 + btnW * 2, y, btnW, btnH);

    QFont font("Segoe UI", 8, QFont::DemiBold);
    p.setFont(font);

    // Copy button (Accent)
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 120, 215));
    p.drawRoundedRect(m_btnCopyRect, 4, 4);
    p.setPen(Qt::white);
    p.drawText(m_btnCopyRect, Qt::AlignCenter, QString::fromUtf8(s.overlayCopy));

    // Save button (Secondary)
    p.setPen(QPen(QColor(70, 70, 75), 1));
    p.setBrush(QColor(45, 45, 50));
    p.drawRoundedRect(m_btnSaveRect, 4, 4);
    p.setPen(QColor(230, 230, 230));
    p.drawText(m_btnSaveRect, Qt::AlignCenter, QString::fromUtf8(s.overlaySave));

    // Cancel button
    p.drawRoundedRect(m_btnCancelRect, 4, 4);
    p.setPen(QColor(200, 200, 200));
    p.drawText(m_btnCancelRect, Qt::AlignCenter, QString::fromUtf8(s.overlayCancel));
}

void OverlayWidget::drawLoupe(QPainter& p, const QPoint& pos) {
    const int sampleSize = 15; // 15x15 pixels around cursor
    const int zoom = 8;
    const int loupeW = sampleSize * zoom;
    const int loupeH = sampleSize * zoom;

    int lx = pos.x() + 24;
    int ly = pos.y() + 24;
    if (lx + loupeW + 16 > width()) lx = pos.x() - loupeW - 24;
    if (ly + loupeH + 36 > height()) ly = pos.y() - loupeH - 36;

    QRect sampleRect(pos.x() - sampleSize / 2, pos.y() - sampleSize / 2, sampleSize, sampleSize);
    QPixmap sample = m_frozenScreen.copy(sampleRect);

    // Draw frame
    QRect frameRect(lx, ly, loupeW, loupeH + 28);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor(0, 160, 255), 2));
    p.setBrush(QColor(20, 20, 24));
    p.drawRoundedRect(frameRect, 6, 6);

    // Draw magnified image pixels
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    p.drawPixmap(QRect(lx, ly, loupeW, loupeH), sample);

    // Draw pixel grid
    p.setPen(QColor(255, 255, 255, 30));
    for (int i = 0; i <= sampleSize; ++i) {
        p.drawLine(lx + i * zoom, ly, lx + i * zoom, ly + loupeH);
        p.drawLine(lx, ly + i * zoom, lx + loupeW, ly + i * zoom);
    }

    // Center pixel highlight
    int cx = lx + (sampleSize / 2) * zoom;
    int cy = ly + (sampleSize / 2) * zoom;
    p.setPen(QPen(QColor(0, 160, 255), 2));
    p.setBrush(Qt::NoBrush);
    p.drawRect(cx, cy, zoom, zoom);

    // Color string indicator (RGB / HEX)
    QImage img = m_frozenScreen.toImage();
    QColor pixelColor = (pos.x() >= 0 && pos.x() < img.width() && pos.y() >= 0 && pos.y() < img.height())
        ? img.pixelColor(pos) : QColor(0, 0, 0);

    QString colorStr = QString("%1 (%2,%3,%4)")
        .arg(pixelColor.name().toUpper())
        .arg(pixelColor.red())
        .arg(pixelColor.green())
        .arg(pixelColor.blue());

    QRect textRect(lx + 4, ly + loupeH + 2, loupeW - 8, 24);
    p.setFont(QFont("Monospace", 7, QFont::DemiBold));
    p.setPen(Qt::white);
    p.drawText(textRect, Qt::AlignCenter, colorStr);
}

void OverlayWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        if (m_hasSelection && !m_isSelecting) {
            // Check if clicked inside buttons bar
            if (m_btnCopyRect.contains(event->pos())) {
                finishSelection(true, false);
                return;
            }
            if (m_btnSaveRect.contains(event->pos())) {
                finishSelection(false, true);
                return;
            }
            if (m_btnCancelRect.contains(event->pos())) {
                emit snipCompleted(QPixmap(), true, false);
                close();
                return;
            }
        }

        m_startPoint = event->pos();
        m_currentPoint = event->pos();
        m_isSelecting = true;
        m_hasSelection = false;
        update();
    } else if (event->button() == Qt::RightButton) {
        emit snipCompleted(QPixmap(), true, false);
        close();
    }
}

void OverlayWidget::mouseMoveEvent(QMouseEvent* event) {
    m_currentPoint = event->pos();
    update();
}

void OverlayWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && m_isSelecting) {
        m_isSelecting = false;
        QRect sel = getNormalizedSelection();
        if (sel.width() > 3 && sel.height() > 3) {
            m_hasSelection = true;
        } else {
            m_hasSelection = false;
        }
        update();
    }
}

void OverlayWidget::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        emit snipCompleted(QPixmap(), true, false);
        close();
    } else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        finishSelection(true, false);
    } else if (event->matches(QKeySequence::Copy)) {
        finishSelection(true, false);
    } else if (event->matches(QKeySequence::Save)) {
        finishSelection(false, true);
    }
}

void OverlayWidget::finishSelection(bool copyToClipboard, bool saveToFile) {
    QRect sel = getNormalizedSelection();
    if (!sel.isValid() || sel.width() <= 2 || sel.height() <= 2) {
        emit snipCompleted(QPixmap(), true, false);
        close();
        return;
    }

    QPixmap cropped = m_frozenScreen.copy(sel);
    emit snipCompleted(cropped, false, saveToFile);
    close();
}
