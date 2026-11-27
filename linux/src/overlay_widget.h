#pragma once
#include <QWidget>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include "config_manager.h"
#include "i18n.h"

class OverlayWidget : public QWidget {
    Q_OBJECT
public:
    explicit OverlayWidget(const QPixmap& frozenScreen, const AppConfig& cfg, QWidget* parent = nullptr);
    ~OverlayWidget() override = default;

signals:
    void snipCompleted(const QPixmap& cropped, bool canceled, bool saveRequested);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void finishSelection(bool copyToClipboard, bool saveToFile);
    QRect getNormalizedSelection() const;
    QRect getButtonsBarRect() const;
    void drawLoupe(QPainter& painter, const QPoint& pos);
    void drawButtonsBar(QPainter& painter, const QRect& barRect);

    QPixmap m_frozenScreen;
    AppConfig m_cfg;
    QPoint m_startPoint;
    QPoint m_currentPoint;
    bool m_isSelecting = false;
    bool m_hasSelection = false;

    // Button hitboxes in bar
    QRect m_btnCopyRect;
    QRect m_btnSaveRect;
    QRect m_btnCancelRect;
};
