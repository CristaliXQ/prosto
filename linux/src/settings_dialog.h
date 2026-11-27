#pragma once
#include <QDialog>
#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include "config_manager.h"
#include "i18n.h"

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(AppConfig& cfg, QWidget* parent = nullptr);
    ~SettingsDialog() override = default;

private slots:
    void onBrowseFolder();
    void onSaveClicked();
    void onCancelClicked();
    void updateUiTexts();

private:
    void setupUi();

    AppConfig& m_cfg;
    AppConfig m_tempCfg;

    QComboBox* m_comboLang = nullptr;
    QComboBox* m_comboMode = nullptr;
    QLineEdit* m_editHotkey = nullptr;
    QCheckBox* m_chkInterceptPrint = nullptr;
    QCheckBox* m_chkAutoCopy = nullptr;
    QCheckBox* m_chkShowWindow = nullptr;
    QCheckBox* m_chkPlaySound = nullptr;
    QCheckBox* m_chkMinToTray = nullptr;
    QCheckBox* m_chkShowTray = nullptr;
    QCheckBox* m_chkRunStartup = nullptr;
    QCheckBox* m_chkAutoSave = nullptr;
    QLineEdit* m_editSavePath = nullptr;
    QPushButton* m_btnBrowse = nullptr;
    QPushButton* m_btnSave = nullptr;
    QPushButton* m_btnCancel = nullptr;
};
