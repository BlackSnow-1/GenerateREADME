#include "backupsettingsdialog.h"

BackupSettingsDialog::BackupSettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QString::fromUtf8("备份设置"));
    setMinimumWidth(400);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    setupUI();
    loadSettings();
}

BackupSettingsDialog::~BackupSettingsDialog()
{
}

void BackupSettingsDialog::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // 标题
    QLabel* titleLabel = new QLabel(QString::fromUtf8("⚙️ 备份参数设置"), this);
    titleLabel->setStyleSheet("font-size: 14pt; font-weight: bold;");
    mainLayout->addWidget(titleLabel);

    // 设置组
    QGroupBox* settingsGroup = new QGroupBox(QString::fromUtf8("版本管理设置"), this);
    QFormLayout* settingsLayout = new QFormLayout(settingsGroup);

    // 最大版本数
    m_maxVersionsSpinBox = new QSpinBox(this);
    m_maxVersionsSpinBox->setMinimum(1);
    m_maxVersionsSpinBox->setMaximum(100);
    m_maxVersionsSpinBox->setValue(20);
    m_maxVersionsSpinBox->setSuffix(QString::fromUtf8(" 个版本"));
    m_maxVersionsSpinBox->setToolTip(QString::fromUtf8("超过此数量的备份版本将被自动清理（保护版本除外）"));

    settingsLayout->addRow(QString::fromUtf8("最大保留版本数:"), m_maxVersionsSpinBox);

    // 自动备份
    m_autoBackupCheckBox = new QCheckBox(QString::fromUtf8("导入时自动创建备份"), this);
    m_autoBackupCheckBox->setChecked(true);
    m_autoBackupCheckBox->setToolTip(QString::fromUtf8("勾选后，在Kafka模块导入配置时将自动创建备份"));

    settingsLayout->addRow(QString::fromUtf8("自动备份:"), m_autoBackupCheckBox);

    mainLayout->addWidget(settingsGroup);

    // 说明
    QLabel* hintLabel = new QLabel(
        QString::fromUtf8("💡 说明:\n"
            "• 每次创建新备份时，如果版本数超过最大保留数，最早的非保护版本将被自动删除\n"
            "• 保护版本不会被自动清理，但可以手动删除\n"
            "• 导入时自动备份可以防止误操作导致的数据丢失"),
        this);
    hintLabel->setStyleSheet("color: gray; background-color: #f5f5f5; padding: 10px; border-radius: 5px;");
    hintLabel->setWordWrap(true);
    mainLayout->addWidget(hintLabel);

    // 按钮
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    m_cancelButton = new QPushButton(QString::fromUtf8("取消"), this);
    m_cancelButton->setMinimumWidth(100);
    connect(m_cancelButton, &QPushButton::clicked, this, &BackupSettingsDialog::onCancelClicked);

    m_saveButton = new QPushButton(QString::fromUtf8("保存"), this);
    m_saveButton->setMinimumWidth(100);
    m_saveButton->setDefault(true);
    m_saveButton->setStyleSheet("background-color: #4CAF50; color: white;");
    connect(m_saveButton, &QPushButton::clicked, this, &BackupSettingsDialog::onSaveClicked);

    buttonLayout->addWidget(m_cancelButton);
    buttonLayout->addWidget(m_saveButton);

    mainLayout->addLayout(buttonLayout);
}

void BackupSettingsDialog::loadSettings()
{
    DatabaseManager* db = DatabaseManager::instance();
    m_maxVersionsSpinBox->setValue(db->getMaxBackupVersions());
    m_autoBackupCheckBox->setChecked(db->isAutoBackupEnabled());
}

void BackupSettingsDialog::onSaveClicked()
{
    int maxVersions = m_maxVersionsSpinBox->value();
    bool autoBackup = m_autoBackupCheckBox->isChecked();

    DatabaseManager* db = DatabaseManager::instance();
    db->setMaxBackupVersions(maxVersions);
    db->setAutoBackupEnabled(autoBackup);

    QMessageBox::information(this,
        QString::fromUtf8("保存成功"),
        QString::fromUtf8("备份设置已保存。\n\n最大保留版本数: %1\n自动备份: %2")
            .arg(maxVersions)
            .arg(autoBackup ? QString::fromUtf8("启用") : QString::fromUtf8("禁用")));

    accept();
}

void BackupSettingsDialog::onCancelClicked()
{
    reject();
}
