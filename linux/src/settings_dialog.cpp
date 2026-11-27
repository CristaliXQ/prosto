#include "settings_dialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QLabel>
#include <QGroupBox>

SettingsDialog::SettingsDialog(AppConfig& cfg, QWidget* parent)
    : QDialog(parent), m_cfg(cfg), m_tempCfg(cfg) {
    setupUi();
    updateUiTexts();
}

void SettingsDialog::setupUi() {
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setFixedSize(540, 560);
    setStyleSheet(R"(
        QDialog {
            background-color: #18181b;
            color: #f4f4f5;
            font-family: 'Segoe UI', system-ui, sans-serif;
        }
        QLabel {
            color: #d4d4d8;
            font-size: 13px;
        }
        QGroupBox {
            color: #00a0ff;
            font-weight: bold;
            font-size: 12px;
            border: 1px solid #3f3f46;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 4px;
        }
        QComboBox, QLineEdit {
            background-color: #27272a;
            color: #fafafa;
            border: 1px solid #3f3f46;
            border-radius: 4px;
            padding: 5px 8px;
            font-size: 13px;
        }
        QComboBox::drop-down {
            border: none;
            width: 20px;
        }
        QCheckBox {
            color: #f4f4f5;
            font-size: 13px;
            spacing: 8px;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border: 1px solid #52525b;
            border-radius: 3px;
            background-color: #27272a;
        }
        QCheckBox::indicator:checked {
            background-color: #0078d4;
            border-color: #0078d4;
        }
        QPushButton {
            background-color: #27272a;
            color: #f4f4f5;
            border: 1px solid #3f3f46;
            border-radius: 4px;
            padding: 6px 14px;
            font-size: 13px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #3f3f46;
        }
        QPushButton#btnSave {
            background-color: #0078d4;
            border-color: #0078d4;
            color: white;
            font-weight: bold;
        }
        QPushButton#btnSave:hover {
            background-color: #0063b1;
        }
    )");

    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 20, 20, 20);
    rootLayout->setSpacing(14);

    // General settings
    QGroupBox* grpGeneral = new QGroupBox(this);
    QFormLayout* formGeneral = new QFormLayout(grpGeneral);
    formGeneral->setContentsMargins(12, 16, 12, 12);
    formGeneral->setSpacing(10);

    m_comboLang = new QComboBox(this);
    m_comboLang->addItem("Русский (RU)");
    m_comboLang->addItem("English (EN)");
    m_comboLang->setCurrentIndex(m_tempCfg.lang == Lang::RU ? 0 : 1);
    connect(m_comboLang, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int idx) {
        m_tempCfg.lang = (idx == 0) ? Lang::RU : Lang::EN;
        updateUiTexts();
    });
    formGeneral->addRow("Язык:", m_comboLang);

    m_comboMode = new QComboBox(this);
    m_comboMode->addItem("Прямоугольник");
    m_comboMode->addItem("Весь экран");
    m_comboMode->setCurrentIndex(m_tempCfg.snipMode);
    formGeneral->addRow("Режим:", m_comboMode);

    m_editHotkey = new QLineEdit(this);
    m_editHotkey->setText(m_tempCfg.hotkey);
    formGeneral->addRow("Горячая клавиша:", m_editHotkey);

    rootLayout->addWidget(grpGeneral);

    // Options group
    QGroupBox* grpOptions = new QGroupBox(this);
    QVBoxLayout* vboxOptions = new QVBoxLayout(grpOptions);
    vboxOptions->setContentsMargins(12, 16, 12, 12);
    vboxOptions->setSpacing(8);

    m_chkInterceptPrint = new QCheckBox(this);
    m_chkInterceptPrint->setChecked(m_tempCfg.interceptPrintScreen);
    vboxOptions->addWidget(m_chkInterceptPrint);

    m_chkAutoCopy = new QCheckBox(this);
    m_chkAutoCopy->setChecked(m_tempCfg.autoCopy);
    vboxOptions->addWidget(m_chkAutoCopy);

    m_chkShowWindow = new QCheckBox(this);
    m_chkShowWindow->setChecked(m_tempCfg.showWindowAfterSnip);
    vboxOptions->addWidget(m_chkShowWindow);

    m_chkPlaySound = new QCheckBox(this);
    m_chkPlaySound->setChecked(m_tempCfg.playSound);
    vboxOptions->addWidget(m_chkPlaySound);

    m_chkMinToTray = new QCheckBox(this);
    m_chkMinToTray->setChecked(m_tempCfg.minimizeToTray);
    vboxOptions->addWidget(m_chkMinToTray);

    m_chkShowTray = new QCheckBox(this);
    m_chkShowTray->setChecked(m_tempCfg.showTrayIcon);
    vboxOptions->addWidget(m_chkShowTray);

    m_chkRunStartup = new QCheckBox(this);
    m_chkRunStartup->setChecked(m_tempCfg.runAtStartup);
    vboxOptions->addWidget(m_chkRunStartup);

    m_chkAutoSave = new QCheckBox(this);
    m_chkAutoSave->setChecked(m_tempCfg.autoSave);
    vboxOptions->addWidget(m_chkAutoSave);

    QHBoxLayout* savePathLayout = new QHBoxLayout();
    m_editSavePath = new QLineEdit(this);
    m_editSavePath->setText(m_tempCfg.savePath);
    m_btnBrowse = new QPushButton(this);
    connect(m_btnBrowse, &QPushButton::clicked, this, &SettingsDialog::onBrowseFolder);
    savePathLayout->addWidget(m_editSavePath);
    savePathLayout->addWidget(m_btnBrowse);
    vboxOptions->addLayout(savePathLayout);

    rootLayout->addWidget(grpOptions);

    // Bottom action buttons
    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch();

    m_btnCancel = new QPushButton(this);
    connect(m_btnCancel, &QPushButton::clicked, this, &SettingsDialog::onCancelClicked);
    bottomLayout->addWidget(m_btnCancel);

    m_btnSave = new QPushButton(this);
    m_btnSave->setObjectName("btnSave");
    connect(m_btnSave, &QPushButton::clicked, this, &SettingsDialog::onSaveClicked);
    bottomLayout->addWidget(m_btnSave);

    rootLayout->addLayout(bottomLayout);
}

void SettingsDialog::updateUiTexts() {
    const auto& s = GetStrings(m_tempCfg.lang);
    setWindowTitle(QString::fromUtf8(s.settingsTitle));

    m_chkInterceptPrint->setText(QString::fromUtf8(s.settingsDisableWinSnipping));
    m_chkAutoCopy->setText(QString::fromUtf8(s.settingsAutoCopy));
    m_chkShowWindow->setText(QString::fromUtf8(s.settingsShowWindow));
    m_chkPlaySound->setText(QString::fromUtf8(s.settingsPlaySound));
    m_chkMinToTray->setText(QString::fromUtf8(s.settingsMinToTray));
    m_chkShowTray->setText(QString::fromUtf8(s.settingsShowTray));
    m_chkRunStartup->setText(QString::fromUtf8(s.settingsRunStartup));
    m_chkAutoSave->setText(QString::fromUtf8(s.settingsAutoSave));

    m_btnBrowse->setText(QString::fromUtf8(s.settingsBrowseBtn));
    m_btnSave->setText(QString::fromUtf8(s.settingsSaveBtn));
    m_btnCancel->setText(QString::fromUtf8(s.settingsCancelBtn));
}

void SettingsDialog::onBrowseFolder() {
    const auto& s = GetStrings(m_tempCfg.lang);
    QString dir = QFileDialog::getExistingDirectory(
        this,
        QString::fromUtf8(s.settingsFolderPrompt),
        m_editSavePath->text()
    );
    if (!dir.isEmpty()) {
        m_editSavePath->setText(dir);
    }
}

void SettingsDialog::onSaveClicked() {
    m_cfg.lang = (m_comboLang->currentIndex() == 0) ? Lang::RU : Lang::EN;
    m_cfg.snipMode = m_comboMode->currentIndex();
    m_cfg.hotkey = m_editHotkey->text().trimmed();
    m_cfg.interceptPrintScreen = m_chkInterceptPrint->isChecked();
    m_cfg.autoCopy = m_chkAutoCopy->isChecked();
    m_cfg.showWindowAfterSnip = m_chkShowWindow->isChecked();
    m_cfg.playSound = m_chkPlaySound->isChecked();
    m_cfg.minimizeToTray = m_chkMinToTray->isChecked();
    m_cfg.showTrayIcon = m_chkShowTray->isChecked();
    m_cfg.runAtStartup = m_chkRunStartup->isChecked();
    m_cfg.autoSave = m_chkAutoSave->isChecked();
    m_cfg.savePath = m_editSavePath->text().trimmed();

    ConfigManager::saveConfig(m_cfg);
    accept();
}

void SettingsDialog::onCancelClicked() {
    reject();
}
