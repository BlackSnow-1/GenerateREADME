#include "createbackupdialog.h"
#include <QHeaderView>
#include <QTableWidget>
#include <QFont>
#include <QApplication>
#include <QDateTime>
#include <QIcon>

CreateBackupDialog::CreateBackupDialog(QWidget* parent)
    : QDialog(parent)
    , m_createdVersionId(-1)
{
    setWindowTitle(QString::fromUtf8("创建备份版本"));
    setWindowIcon(QIcon(":/res/Icon/Insert.ico"));
    setMinimumWidth(500);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    setupUI();
    loadCurrentStats();
}

CreateBackupDialog::~CreateBackupDialog()
{
}

void CreateBackupDialog::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // 标题
    QLabel* titleLabel = new QLabel(QString::fromUtf8("📦 当前配置快照"), this);
    titleLabel->setStyleSheet("font-size: 14pt; font-weight: bold;");
    mainLayout->addWidget(titleLabel);

    // 配置统计信息组
    QGroupBox* statsGroup = new QGroupBox(QString::fromUtf8("配置统计"), this);
    QFormLayout* statsLayout = new QFormLayout(statsGroup);

    m_timeLabel = new QLabel(this);
    m_tableCountLabel = new QLabel(this);
    m_rowCountLabel = new QLabel(this);

    statsLayout->addRow(QString::fromUtf8("备份时间:"), m_timeLabel);
    statsLayout->addRow(QString::fromUtf8("包含表数:"), m_tableCountLabel);
    statsLayout->addRow(QString::fromUtf8("包含记录:"), m_rowCountLabel);

    mainLayout->addWidget(statsGroup);

    // 描述输入
    QGroupBox* descGroup = new QGroupBox(QString::fromUtf8("备份信息"), this);
    QVBoxLayout* descLayout = new QVBoxLayout(descGroup);

    QLabel* descLabel = new QLabel(QString::fromUtf8("描述（可选）:"), this);
    m_descriptionEdit = new QLineEdit(this);
    m_descriptionEdit->setPlaceholderText(QString::fromUtf8("例如：批量调整判据前的稳定版本"));

    descLayout->addWidget(descLabel);
    descLayout->addWidget(m_descriptionEdit);

    // 保护选项
    m_protectedCheckBox = new QCheckBox(QString::fromUtf8("设置为保护版本（防止误删）"), this);
    m_protectedCheckBox->setToolTip(QString::fromUtf8("保护版本不能直接删除，需要先在版本历史中取消保护"));
    descLayout->addWidget(m_protectedCheckBox);

    mainLayout->addWidget(descGroup);

    // 按钮
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    m_cancelButton = new QPushButton(QString::fromUtf8("取消"), this);
    m_cancelButton->setMinimumWidth(100);
    connect(m_cancelButton, &QPushButton::clicked, this, &CreateBackupDialog::onCancelClicked);

    m_createButton = new QPushButton(QString::fromUtf8("创建备份"), this);
    m_createButton->setMinimumWidth(100);
    m_createButton->setDefault(true);
    m_createButton->setStyleSheet("background-color: #4CAF50; color: white;");
    connect(m_createButton, &QPushButton::clicked, this, &CreateBackupDialog::onCreateClicked);

    buttonLayout->addWidget(m_cancelButton);
    buttonLayout->addWidget(m_createButton);

    mainLayout->addLayout(buttonLayout);
}

void CreateBackupDialog::loadCurrentStats()
{
    QDateTime now = QDateTime::currentDateTime();
    m_timeLabel->setText(now.toString(QString::fromUtf8("yyyy-MM-dd hh:mm:ss")));

    DatabaseManager* db = DatabaseManager::instance();
    QMap<QString, int> stats = db->getCurrentConfigStats();

    int tableCount = stats.size();
    int rowCount = 0;
    for (int count : stats.values()) {
        rowCount += count;
    }

    m_tableCountLabel->setText(QString::number(tableCount));
    m_rowCountLabel->setText(QString::fromUtf8("%1 条").arg(rowCount));
}

void CreateBackupDialog::onCreateClicked()
{
    QString description = m_descriptionEdit->text().trimmed();
    bool isProtected = m_protectedCheckBox->isChecked();

    m_createButton->setEnabled(false);
    m_cancelButton->setEnabled(false);
    setCursor(Qt::WaitCursor);

    DatabaseManager* db = DatabaseManager::instance();
    int versionId = db->createFullBackup(description, isProtected);

    setCursor(Qt::ArrowCursor);

    if (versionId > 0) {
        m_createdVersionId = versionId;

        // 发送备份创建完成信号
        emit g_Signals->backupCreated(versionId);

        QMessageBox::information(this,
            QString::fromUtf8("备份成功"),
            QString::fromUtf8("备份版本创建成功！\n版本ID: %1\n描述: %2")
                .arg(versionId)
                .arg(description.isEmpty() ? QString::fromUtf8("（无）") : description));

        accept();
    } else {
        m_createButton->setEnabled(true);
        m_cancelButton->setEnabled(true);

        QMessageBox::critical(this,
            QString::fromUtf8("备份失败"),
            QString::fromUtf8("创建备份失败，请重试。\n错误信息: %1").arg(
                tr("Database error occurred")));
    }
}

void CreateBackupDialog::onCancelClicked()
{
    reject();
}
