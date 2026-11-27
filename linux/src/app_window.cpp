#include "app_window.h"
#include "overlay_widget.h"
#include "settings_dialog.h"
#include "capture_manager.h"
#include "icon_helper.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QCloseEvent>
#include <QApplication>
#include <QDateTime>

AppWindow::AppWindow(AppConfig& cfg, QWidget* parent)
    : QMainWindow(parent), m_cfg(cfg) {
    setWindowIcon(IconHelper::createAppIcon(64));
    setupUi();
    setupTray();
    updateUiTexts();
    setStatus(QString::fromUtf8(GetStrings(m_cfg.lang).statusReady));

    m_delayTimer = new QTimer(this);
    connect(m_delayTimer, &QTimer::timeout, this, &AppWindow::onDelayTimerTick);
}

void AppWindow::setupUi() {
    resize(820, 540);
    setMinimumSize(640, 420);
    setStyleSheet(R"(
        QMainWindow {
            background-color: #121214;
            color: #f4f4f5;
            font-family: 'Segoe UI', system-ui, sans-serif;
        }
        QWidget#centralWidget {
            background-color: #121214;
        }
        QWidget#topBar {
            background-color: #18181b;
            border-bottom: 1px solid #27272a;
        }
        QPushButton {
            background-color: #27272a;
            color: #f4f4f5;
            border: 1px solid #3f3f46;
            border-radius: 5px;
            padding: 6px 14px;
            font-size: 13px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #3f3f46;
        }
        QPushButton:pressed {
            background-color: #52525b;
        }
        QPushButton#btnNew {
            background-color: #0078d4;
            border-color: #0078d4;
            color: white;
            font-weight: bold;
        }
        QPushButton#btnNew:hover {
            background-color: #0063b1;
        }
        QMenu {
            background-color: #18181b;
            color: #f4f4f5;
            border: 1px solid #3f3f46;
            border-radius: 6px;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #0078d4;
            color: white;
        }
        QWidget#bottomBar {
            background-color: #18181b;
            border-top: 1px solid #27272a;
        }
        QLabel#lblStatus {
            color: #a1a1aa;
            font-size: 12px;
        }
        QLabel#lblHotkey {
            color: #71717a;
            font-size: 12px;
        }
    )");

    QWidget* central = new QWidget(this);
    central->setObjectName("centralWidget");
    setCentralWidget(central);

    QVBoxLayout* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Top Action Bar
    QWidget* topBar = new QWidget(central);
    topBar->setObjectName("topBar");
    QHBoxLayout* topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(12, 10, 12, 10);
    topLayout->setSpacing(8);

    m_btnNew = new QPushButton(topBar);
    m_btnNew->setObjectName("btnNew");
    connect(m_btnNew, &QPushButton::clicked, this, &AppWindow::onNewSnipClicked);
    topLayout->addWidget(m_btnNew);

    m_btnMode = new QPushButton(topBar);
    m_modeMenu = new QMenu(this);
    m_actModeRect = m_modeMenu->addAction("Прямоугольник", [this]() {
        m_cfg.snipMode = 0;
        updateUiTexts();
    });
    m_actModeFull = m_modeMenu->addAction("Весь экран", [this]() {
        m_cfg.snipMode = 1;
        updateUiTexts();
    });
    m_btnMode->setMenu(m_modeMenu);
    topLayout->addWidget(m_btnMode);

    m_btnDelay = new QPushButton(topBar);
    m_delayMenu = new QMenu(this);
    m_delayMenu->addAction("Без задержки", [this]() { m_cfg.snipDelay = 0; updateUiTexts(); });
    m_delayMenu->addAction("Задержка 3 сек", [this]() { m_cfg.snipDelay = 3; updateUiTexts(); });
    m_delayMenu->addAction("Задержка 5 сек", [this]() { m_cfg.snipDelay = 5; updateUiTexts(); });
    m_delayMenu->addAction("Задержка 10 сек", [this]() { m_cfg.snipDelay = 10; updateUiTexts(); });
    m_btnDelay->setMenu(m_delayMenu);
    topLayout->addWidget(m_btnDelay);

    topLayout->addSpacing(12);

    m_btnCopy = new QPushButton(topBar);
    connect(m_btnCopy, &QPushButton::clicked, this, &AppWindow::onCopyClicked);
    topLayout->addWidget(m_btnCopy);

    m_btnSave = new QPushButton(topBar);
    connect(m_btnSave, &QPushButton::clicked, this, &AppWindow::onSaveClicked);
    topLayout->addWidget(m_btnSave);

    m_btnClear = new QPushButton(topBar);
    connect(m_btnClear, &QPushButton::clicked, this, &AppWindow::onClearClicked);
    topLayout->addWidget(m_btnClear);

    topLayout->addStretch();

    m_btnSettings = new QPushButton(topBar);
    connect(m_btnSettings, &QPushButton::clicked, this, &AppWindow::showSettings);
    topLayout->addWidget(m_btnSettings);

    rootLayout->addWidget(topBar);

    // Center Preview Area
    m_lblPreview = new QLabel(central);
    m_lblPreview->setAlignment(Qt::AlignCenter);
    m_lblPreview->setStyleSheet("padding: 16px;");
    rootLayout->addWidget(m_lblPreview, 1);

    // Bottom Status Bar
    QWidget* bottomBar = new QWidget(central);
    bottomBar->setObjectName("bottomBar");
    QHBoxLayout* bottomLayout = new QHBoxLayout(bottomBar);
    bottomLayout->setContentsMargins(16, 6, 16, 6);

    m_lblStatus = new QLabel(bottomBar);
    m_lblStatus->setObjectName("lblStatus");
    bottomLayout->addWidget(m_lblStatus);

    bottomLayout->addStretch();

    m_lblHotkey = new QLabel(bottomBar);
    m_lblHotkey->setObjectName("lblHotkey");
    bottomLayout->addWidget(m_lblHotkey);

    rootLayout->addWidget(bottomBar);

    updatePreview();
}

void AppWindow::setupTray() {
    m_trayIcon = new QSystemTrayIcon(IconHelper::createAppIcon(32), this);
    m_trayMenu = new QMenu(this);

    m_trayActNew = m_trayMenu->addAction("", [this]() { triggerSnip(); });
    m_trayActShow = m_trayMenu->addAction("", [this]() {
        show();
        raise();
        activateWindow();
    });
    m_trayActSettings = m_trayMenu->addAction("", [this]() { showSettings(); });
    m_trayMenu->addSeparator();
    m_trayActExit = m_trayMenu->addAction("", [this]() {
        m_cfg.minimizeToTray = false;
        qApp->quit();
    });

    m_trayIcon->setContextMenu(m_trayMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &AppWindow::onTrayActivated);

    if (m_cfg.showTrayIcon) {
        m_trayIcon->show();
    }
}

void AppWindow::updateUiTexts() {
    const auto& s = GetStrings(m_cfg.lang);
    setWindowTitle(QString::fromUtf8(s.appTitle));

    m_btnNew->setText(QString::fromUtf8(s.btnNew));
    m_btnCopy->setText(QString::fromUtf8(s.btnCopy));
    m_btnSave->setText(QString::fromUtf8(s.btnSave));
    m_btnSettings->setText(QString::fromUtf8(s.btnSettings));
    m_btnClear->setText(QString::fromUtf8(s.btnClear));

    // Mode button label
    QString modeName = (m_cfg.snipMode == 1) ? QString::fromUtf8(s.modeFullScreen) : QString::fromUtf8(s.modeRect);
    m_btnMode->setText(QString("Режим: %1").arg(modeName));

    // Delay button label
    QString delayName = QString::fromUtf8(s.delayNone);
    if (m_cfg.snipDelay == 3) delayName = QString::fromUtf8(s.delay3s);
    else if (m_cfg.snipDelay == 5) delayName = QString::fromUtf8(s.delay5s);
    else if (m_cfg.snipDelay == 10) delayName = QString::fromUtf8(s.delay10s);
    m_btnDelay->setText(delayName);

    m_lblHotkey->setText(QString("%1%2").arg(QString::fromUtf8(s.hotkeyPrefix), m_cfg.hotkey));

    // Tray items
    m_trayActNew->setText(QString::fromUtf8(s.trayNew));
    m_trayActShow->setText(QString::fromUtf8(s.trayShow));
    m_trayActSettings->setText(QString::fromUtf8(s.traySettings));
    m_trayActExit->setText(QString::fromUtf8(s.trayExit));

    updatePreview();
}

void AppWindow::updatePreview() {
    if (m_currentPixmap.isNull()) {
        const auto& s = GetStrings(m_cfg.lang);
        QString placeholderHtml = QString(
            "<div style='text-align: center; color: #71717a;'>"
            "<div style='font-size: 48px; margin-bottom: 12px;'>✂</div>"
            "<div style='font-size: 18px; font-weight: bold; color: #a1a1aa; margin-bottom: 6px;'>%1</div>"
            "<div style='font-size: 13px;'>%2</div>"
            "</div>"
        ).arg(QString::fromUtf8(s.placeholderTitle), QString::fromUtf8(s.placeholderSub));
        m_lblPreview->setText(placeholderHtml);
        m_btnCopy->setEnabled(false);
        m_btnSave->setEnabled(false);
        m_btnClear->setEnabled(false);
    } else {
        QPixmap scaled = m_currentPixmap.scaled(
            m_lblPreview->size() - QSize(32, 32),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
        );
        m_lblPreview->setPixmap(scaled);
        m_btnCopy->setEnabled(true);
        m_btnSave->setEnabled(true);
        m_btnClear->setEnabled(true);
    }
}

void AppWindow::setStatus(const QString& msg) {
    m_lblStatus->setText(msg);
}

void AppWindow::onNewSnipClicked() {
    triggerSnip();
}

void AppWindow::triggerSnip(int modeOverride, int delayOverride) {
    int delay = (delayOverride >= 0) ? delayOverride : m_cfg.snipDelay;
    if (delay > 0) {
        m_delayRemaining = delay;
        const auto& s = GetStrings(m_cfg.lang);
        setStatus(QString(s.statusWait).arg(m_delayRemaining));
        m_delayTimer->start(1000);
        return;
    }

    int mode = (modeOverride >= 0) ? modeOverride : m_cfg.snipMode;

    // Hide main window so it's not captured
    hide();
    qApp->processEvents();

    QTimer::singleShot(150, [this, mode]() {
        QPixmap frozen = CaptureManager::captureVirtualDesktop();
        if (frozen.isNull()) {
            show();
            setStatus("Ошибка захвата экрана");
            return;
        }

        if (mode == 1) {
            // Full screen mode directly
            onSnipFinished(frozen, false, false);
        } else {
            // Rectangular overlay mode
            OverlayWidget* overlay = new OverlayWidget(frozen, m_cfg);
            connect(overlay, &OverlayWidget::snipCompleted, this, &AppWindow::onSnipFinished);
            overlay->showFullScreen();
            overlay->raise();
            overlay->activateWindow();
        }
    });
}

void AppWindow::onDelayTimerTick() {
    m_delayRemaining -= 1;
    if (m_delayRemaining > 0) {
        const auto& s = GetStrings(m_cfg.lang);
        setStatus(QString(s.statusWait).arg(m_delayRemaining));
    } else {
        m_delayTimer->stop();
        triggerSnip(-1, 0);
    }
}

void AppWindow::onSnipFinished(const QPixmap& cropped, bool canceled, bool saveRequested) {
    const auto& s = GetStrings(m_cfg.lang);

    if (canceled || cropped.isNull()) {
        setStatus(QString::fromUtf8(s.statusCanceled));
        if (m_cfg.showWindowAfterSnip) {
            show();
            raise();
            activateWindow();
        }
        return;
    }

    m_currentPixmap = cropped;
    updatePreview();

    // 1. Auto-copy
    if (m_cfg.autoCopy) {
        CaptureManager::copyToClipboard(cropped);
        setStatus(QString::fromUtf8(s.statusCopied));
    }

    // 2. Auto-save or requested save
    if (saveRequested) {
        onSaveClicked();
    } else if (m_cfg.autoSave) {
        QString autoPath = CaptureManager::generateAutoSaveFilename(m_cfg.savePath, "png");
        if (CaptureManager::saveToFile(cropped, autoPath)) {
            setStatus(QString::fromUtf8(s.statusFolderSaved));
        }
    }

    // 3. Audio feedback
    if (m_cfg.playSound) {
        CaptureManager::playShutterSound();
    }

    // 4. Restore window if configured
    if (m_cfg.showWindowAfterSnip) {
        show();
        raise();
        activateWindow();
    }
}

void AppWindow::onCopyClicked() {
    if (!m_currentPixmap.isNull()) {
        CaptureManager::copyToClipboard(m_currentPixmap);
        setStatus(QString::fromUtf8(GetStrings(m_cfg.lang).statusCopied));
    }
}

void AppWindow::onSaveClicked() {
    if (m_currentPixmap.isNull()) return;

    const auto& s = GetStrings(m_cfg.lang);
    QString defaultFilename = CaptureManager::generateAutoSaveFilename(m_cfg.savePath, "png");
    QString selectedFilter;
    QString filePath = QFileDialog::getSaveFileName(
        this,
        QString::fromUtf8(s.overlaySave),
        defaultFilename,
        QString::fromUtf8(s.filterSave),
        &selectedFilter
    );

    if (!filePath.isEmpty()) {
        if (CaptureManager::saveToFile(m_currentPixmap, filePath)) {
            setStatus(QString::fromUtf8(s.statusSaved));
        }
    }
}

void AppWindow::onClearClicked() {
    m_currentPixmap = QPixmap();
    updatePreview();
    setStatus(QString::fromUtf8(GetStrings(m_cfg.lang).statusReady));
}

void AppWindow::showSettings() {
    SettingsDialog dlg(m_cfg, this);
    if (dlg.exec() == QDialog::Accepted) {
        updateUiTexts();
        if (m_cfg.showTrayIcon) m_trayIcon->show();
        else m_trayIcon->hide();
    }
}

void AppWindow::onTrayActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        if (isVisible()) {
            hide();
        } else {
            show();
            raise();
            activateWindow();
        }
    }
}

void AppWindow::closeEvent(QCloseEvent* event) {
    if (m_cfg.minimizeToTray && m_trayIcon->isVisible()) {
        event->ignore();
        hide();
    } else {
        event->accept();
    }
}

void AppWindow::resizeEvent(QResizeEvent* /*event*/) {
    updatePreview();
}
