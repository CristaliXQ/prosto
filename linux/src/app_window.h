#pragma once
#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QTimer>
#include "config_manager.h"
#include "i18n.h"

class AppWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit AppWindow(AppConfig& cfg, QWidget* parent = nullptr);
    ~AppWindow() override = default;

public slots:
    void triggerSnip(int mode = -1, int delay = -1);
    void showSettings();

protected:
    void closeEvent(QCloseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onNewSnipClicked();
    void onCopyClicked();
    void onSaveClicked();
    void onClearClicked();
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);
    void onDelayTimerTick();
    void onSnipFinished(const QPixmap& cropped, bool canceled, bool saveRequested);

private:
    void setupUi();
    void setupTray();
    void updateUiTexts();
    void updatePreview();
    void setStatus(const QString& msg);

    AppConfig& m_cfg;
    QPixmap m_currentPixmap;

    // UI elements
    QPushButton* m_btnNew = nullptr;
    QPushButton* m_btnMode = nullptr;
    QPushButton* m_btnDelay = nullptr;
    QPushButton* m_btnCopy = nullptr;
    QPushButton* m_btnSave = nullptr;
    QPushButton* m_btnSettings = nullptr;
    QPushButton* m_btnClear = nullptr;

    QLabel* m_lblPreview = nullptr;
    QLabel* m_lblStatus = nullptr;
    QLabel* m_lblHotkey = nullptr;

    QMenu* m_modeMenu = nullptr;
    QMenu* m_delayMenu = nullptr;
    QAction* m_actModeRect = nullptr;
    QAction* m_actModeFull = nullptr;

    QSystemTrayIcon* m_trayIcon = nullptr;
    QMenu* m_trayMenu = nullptr;
    QAction* m_trayActNew = nullptr;
    QAction* m_trayActShow = nullptr;
    QAction* m_trayActSettings = nullptr;
    QAction* m_trayActExit = nullptr;

    QTimer* m_delayTimer = nullptr;
    int m_delayRemaining = 0;
};
