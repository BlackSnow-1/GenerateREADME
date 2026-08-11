#include "versionmanagerdialog.h"
#include <QDebug>
#include <QDateTime>
#include <QFileInfo>
#include <QHeaderView>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include "ConfigWidgets/configstylehelper.h"

VersionManagerDialog::VersionManagerDialog(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(QString::fromUtf8("版本历史管理"));
    setWindowIcon(QIcon(":/res/Icon/Note.ico"));
    setMinimumSize(1000, 520);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    setupUI();
    loadVersions();
}

VersionManagerDialog::~VersionManagerDialog() {
}

void VersionManagerDialog::setRealTimeDataClient(const QPointer<RealTimeDataClient> &client) {
    m_realTimeClient = client;
}


QString VersionManagerDialog::formatFileSize(int size) const {
    if (size <= 0) {
        return QString::fromUtf8("（未知）");
    }
    if (size > 1024 * 1024) {
        return QString::number(size / (1024.0 * 1024.0), 'f', 2) + " MB";
    }
    if (size > 1024) {
        return QString::number(size / 1024.0, 'f', 2) + " KB";
    }
    return QString::number(size) + " B";
}

void VersionManagerDialog::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(16, 16, 16, 12);

    // 标题行
    QHBoxLayout *titleLayout = new QHBoxLayout();
    QLabel *titleLabel = new QLabel(QString::fromUtf8("配置版本历史"), this);
    titleLabel->setStyleSheet("font-size: 13pt; font-weight: bold;");
    titleLabel->setMinimumHeight(28);
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();
    mainLayout->addLayout(titleLayout);

    // 版本列表表格
    m_tableWidget = new QTableWidget(this);
    m_tableWidget->setColumnCount(7);
    m_tableWidget->setHorizontalHeaderLabels(QStringList()
                                             << QString::fromUtf8("ID")
                                             << QString::fromUtf8("备份时间")
                                             << QString::fromUtf8("描述")
                                             << QString::fromUtf8("文件路径")
                                             << QString::fromUtf8("大小")
                                             << QString::fromUtf8("状态")
                                             << QString::fromUtf8("创建者"));

    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableWidget->setAlternatingRowColors(true);
    m_tableWidget->setShowGrid(true);
    m_tableWidget->verticalHeader()->setVisible(false);

    // 应用表格样式
    m_tableWidget->setStyleSheet(ConfigStyleHelper::tableStyle());

    // 列宽策略 - 调整列宽确保所有列可见
    m_tableWidget->setColumnWidth(0, 50); // ID
    m_tableWidget->setColumnWidth(1, 150); // 备份时间
    m_tableWidget->setColumnWidth(2, 150); // 描述
    m_tableWidget->setColumnWidth(3, 300); // 文件路径
    m_tableWidget->setColumnWidth(4, 80); // 大小
    m_tableWidget->setColumnWidth(5, 90); // 状态
    m_tableWidget->setColumnWidth(6, 80); // 创建者

    // 最后一列不自动拉伸，允许手动调整
    m_tableWidget->horizontalHeader()->setStretchLastSection(false);

    // 列宽可拖动调整
    m_tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);

    connect(m_tableWidget, &QTableWidget::itemSelectionChanged,
            this, &VersionManagerDialog::onTableSelectionChanged);

    mainLayout->addWidget(m_tableWidget, 1);

    // 状态栏
    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet(
        "background: #f0f0f0; border: 1px solid #ccc; border-radius: 4px; "
        "padding: 4px 10px; font-size: 9pt; color: #333;");
    mainLayout->addWidget(m_statusLabel);

    // 按钮行
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(8);

    m_rollbackButton = new QPushButton(QString::fromUtf8("回滚"), this);
    m_rollbackButton->setMinimumSize(90, 28);
    m_rollbackButton->setEnabled(false);
    m_rollbackButton->setStyleSheet(ConfigStyleHelper::buttonStyle());
    connect(m_rollbackButton, &QPushButton::clicked, this, &VersionManagerDialog::onRollbackClicked);

    m_protectButton = new QPushButton(QString::fromUtf8("保护"), this);
    m_protectButton->setMinimumSize(90, 28);
    m_protectButton->setEnabled(false);
    m_protectButton->setStyleSheet(ConfigStyleHelper::buttonStyle());
    connect(m_protectButton, &QPushButton::clicked, this, &VersionManagerDialog::onProtectClicked);

    m_deleteButton = new QPushButton(QString::fromUtf8("删除"), this);
    m_deleteButton->setMinimumSize(90, 28);
    m_deleteButton->setEnabled(false);
    m_deleteButton->setStyleSheet(ConfigStyleHelper::buttonStyle());
    connect(m_deleteButton, &QPushButton::clicked, this, &VersionManagerDialog::onDeleteClicked);

    buttonLayout->addWidget(m_rollbackButton);
    buttonLayout->addWidget(m_protectButton);
    buttonLayout->addWidget(m_deleteButton);
    buttonLayout->addStretch();

    m_closeButton = new QPushButton(QString::fromUtf8("关闭"), this);
    m_closeButton->setMinimumSize(80, 28);
    m_closeButton->setStyleSheet(ConfigStyleHelper::buttonStyle());
    connect(m_closeButton, &QPushButton::clicked, this, &VersionManagerDialog::onCloseClicked);
    buttonLayout->addWidget(m_closeButton);

    mainLayout->addLayout(buttonLayout);
}

void VersionManagerDialog::loadVersions() {
    m_tableWidget->setRowCount(0);

    DatabaseManager *db = DatabaseManager::instance();
    QList<DatabaseManager::BackupVersionInfo> versions = db->getAllBackupVersions();

    m_tableWidget->setRowCount(versions.size());

    for (int i = 0; i < versions.size(); ++i) {
        const DatabaseManager::BackupVersionInfo &info = versions[i];

        // ID
        QTableWidgetItem *idItem = new QTableWidgetItem(QString::number(info.id));
        idItem->setData(Qt::UserRole, info.id);
        idItem->setTextAlignment(Qt::AlignCenter);
        m_tableWidget->setItem(i, 0, idItem);

        // 备份时间
        QDateTime dateTime = QDateTime::fromString(info.backupTime, Qt::ISODate);
        QString timeStr = dateTime.isValid()
                              ? dateTime.toString(QString::fromUtf8("yyyy-MM-dd  hh:mm:ss"))
                              : info.backupTime;
        m_tableWidget->setItem(i, 1, new QTableWidgetItem(timeStr));

        // 描述
        QString desc = info.description.isEmpty()
                           ? QString::fromUtf8("（无）")
                           : info.description;
        m_tableWidget->setItem(i, 2, new QTableWidgetItem(desc));

        // 文件路径
        QTableWidgetItem *pathItem = new QTableWidgetItem(info.filePath);
        pathItem->setForeground(Qt::darkGray);
        pathItem->setToolTip(info.filePath);
        m_tableWidget->setItem(i, 3, pathItem);

        // 文件大小
        m_tableWidget->setItem(i, 4, new QTableWidgetItem(formatFileSize(info.fileSize)));

        // 保护状态
        QString protectStr = info.isProtected
                                 ? QString::fromUtf8("已保护")
                                 : QString::fromUtf8("未保护");
        QTableWidgetItem *protectItem = new QTableWidgetItem(protectStr);
        protectItem->setForeground(info.isProtected ? QColor("#1976D2") : Qt::gray);
        protectItem->setTextAlignment(Qt::AlignCenter);
        m_tableWidget->setItem(i, 5, protectItem);

        // 创建者
        QString creator = info.createdBy.isEmpty()
                              ? QString::fromUtf8("系统")
                              : info.createdBy;
        m_tableWidget->setItem(i, 6, new QTableWidgetItem(creator));
    }

    m_statusLabel->setText(QString::fromUtf8("共 %1 个版本 | 选择一行后即可进行回滚，保护或删除操作")
        .arg(versions.size()));

    if (versions.size() > 0) {
        m_tableWidget->selectRow(0);
    }

    updateButtonStates();
}

void VersionManagerDialog::updateButtonStates() {
    bool hasSelection = (m_selectedVersionId > 0);

    m_rollbackButton->setEnabled(hasSelection);
    m_protectButton->setEnabled(hasSelection);
    m_deleteButton->setEnabled(false);

    if (hasSelection) {
        DatabaseManager *db = DatabaseManager::instance();
        DatabaseManager::BackupVersionInfo info = db->getBackupVersionInfo(m_selectedVersionId);

        m_deleteButton->setEnabled(!info.isProtected);

        if (info.isProtected) {
            m_protectButton->setText(QString::fromUtf8("取消保护"));
        } else {
            m_protectButton->setText(QString::fromUtf8("保护"));
        }
    }
}

void VersionManagerDialog::showPreviewForCurrentRow() {
    if (m_selectedVersionId <= 0) return;

    DatabaseManager *db = DatabaseManager::instance();
    DatabaseManager::BackupVersionInfo info = db->getBackupVersionInfo(m_selectedVersionId);

    QDateTime dateTime = QDateTime::fromString(info.backupTime, Qt::ISODate);
    QString timeStr = dateTime.isValid()
                          ? dateTime.toString(QString::fromUtf8("yyyy年MM月dd日  hh:mm:ss"))
                          : info.backupTime;

    QString protectStatus = info.isProtected
                                ? QString::fromUtf8("已保护")
                                : QString::fromUtf8("未保护");

    QString msg = QString::fromUtf8(
                "━━━━━━━━━━━━━━━\n"
                "  版本详情\n"
                "━━━━━━━━━━━━━━━\n\n"
                "版本 ID:  %1\n"
                "━━━━━━━━━━━━━━━\n"
                "备份时间:  %2\n"
                "━━━━━━━━━━━━━━━\n"
                "版本描述:  %3\n"
                "━━━━━━━━━━━━━━━\n"
                "文件路径:  %4\n"
                "━━━━━━━━━━━━━━━\n"
                "文件大小:  %5\n"
                "━━━━━━━━━━━━━━━\n"
                "保护状态:  %6\n"
                "━━━━━━━━━━━━━━━\n"
                "创建者:    %7\n"
                "━━━━━━━━━━━━━━━")
            .arg(info.id)
            .arg(timeStr)
            .arg(info.description.isEmpty() ? QString::fromUtf8("（无）") : info.description)
            .arg(info.filePath.isEmpty() ? QString::fromUtf8("（无）") : info.filePath)
            .arg(formatFileSize(info.fileSize))
            .arg(protectStatus)
            .arg(info.createdBy.isEmpty() ? QString::fromUtf8("系统") : info.createdBy);

    QMessageBox::information(this, QString::fromUtf8("版本详情"), msg);
}

void VersionManagerDialog::mouseDoubleClickEvent(QMouseEvent *event) {
    QTableWidgetItem *item = m_tableWidget->itemAt(event->pos());
    if (item) {
        showPreviewForCurrentRow();
        return;
    }
    QDialog::mouseDoubleClickEvent(event);
}

void VersionManagerDialog::sendRollbackNotification() const {
    if (!m_realTimeClient) {
        qDebug() << "[VersionManager] WebSocketManager not set, skipping notification";
        return;
    }

    QJsonObject msg;
    msg["type"] = "judgment_config_updated";
    msg["source_table"] = "BackupVersionTable";
    msg["timestamp"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    msg["db_path"] = "system_recorder.db";
    msg["action"] = "rollback";

    QString json = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    m_realTimeClient->sendCommand(msg);

    qDebug() << "[VersionManager] Sent rollback notification via WebSocket";
}

void VersionManagerDialog::onRollbackClicked() {
    if (m_selectedVersionId <= 0) return;

    DatabaseManager *db = DatabaseManager::instance();
    DatabaseManager::BackupVersionInfo info = db->getBackupVersionInfo(m_selectedVersionId);

    QDateTime dateTime = QDateTime::fromString(info.backupTime, Qt::ISODate);
    QString timeStr = dateTime.isValid()
                          ? dateTime.toString(QString::fromUtf8("yyyy年MM月dd日  hh:mm:ss"))
                          : info.backupTime;

    QString protectNote = info.isProtected
                              ? QString::fromUtf8("（该版本已保护）")
                              : QString::fromUtf8("（该版本未保护）");

    QString message = QString::fromUtf8(
                "确定要将配置回滚到版本 %1 吗？\n\n"
                "━━━━━━━━━━━━━━━\n"
                "备份时间:  %2\n"
                "━━━━━━━━━━━━━━━\n"
                "版本描述:  %3\n"
                "━━━━━━━━━━━━━━━\n"
                "%4\n\n"
                "警告：当前配置将被完全替换！\n"
                "回滚前会自动创建当前状态的紧急备份。")
            .arg(m_selectedVersionId)
            .arg(timeStr)
            .arg(info.description.isEmpty() ? QString::fromUtf8("（无）") : info.description)
            .arg(protectNote);

    QMessageBox::StandardButton reply = QMessageBox::warning(this,
                                                             QString::fromUtf8("确认回滚"),
                                                             message,
                                                             QMessageBox::Yes | QMessageBox::No,
                                                             QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        setCursor(Qt::WaitCursor);

        bool success = db->rollbackToVersion(m_selectedVersionId);

        setCursor(Qt::ArrowCursor);

        if (success) {
            emit g_Signals->configRolledBack();

            // 发送 WebSocket 通知
            sendRollbackNotification();

            QMessageBox::information(this,
                                     QString::fromUtf8("回滚成功"),
                                     QString::fromUtf8("配置已成功回滚到版本 %1！\n\n"
                                         "所有配置模块将自动刷新。").arg(m_selectedVersionId));

            loadVersions();
        } else {
            QMessageBox::critical(this,
                                  QString::fromUtf8("回滚失败"),
                                  QString::fromUtf8("回滚操作失败，请检查备份文件是否存在。\n\n"
                                      "提示：备份文件可能被移动或删除。"));
        }
    }
}

void VersionManagerDialog::onProtectClicked() {
    if (m_selectedVersionId <= 0) return;

    DatabaseManager *db = DatabaseManager::instance();
    DatabaseManager::BackupVersionInfo info = db->getBackupVersionInfo(m_selectedVersionId);

    if (info.isProtected) {
        QString message = QString::fromUtf8(
            "确定要取消版本 %1 的保护吗？\n\n"
            "取消后，该版本可以在版本历史中被手动删除。").arg(m_selectedVersionId);

        QMessageBox::StandardButton reply = QMessageBox::question(this,
                                                                  QString::fromUtf8("取消保护"),
                                                                  message,
                                                                  QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            if (db->setVersionProtected(m_selectedVersionId, false)) {
                QMessageBox::information(this,
                                         QString::fromUtf8("操作成功"),
                                         QString::fromUtf8("已取消版本 %1 的保护。").arg(m_selectedVersionId));
                loadVersions();
            } else {
                QMessageBox::critical(this,
                                      QString::fromUtf8("操作失败"),
                                      QString::fromUtf8("设置失败，请重试。"));
            }
        }
    } else {
        QString message = QString::fromUtf8(
            "确定要保护版本 %1 吗？\n\n"
            "保护后，该版本不能直接删除，可用于防止误删。").arg(m_selectedVersionId);

        QMessageBox::StandardButton reply = QMessageBox::question(this,
                                                                  QString::fromUtf8("设置保护"),
                                                                  message,
                                                                  QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            if (db->setVersionProtected(m_selectedVersionId, true)) {
                QMessageBox::information(this,
                                         QString::fromUtf8("操作成功"),
                                         QString::fromUtf8("版本 %1 已设置为保护状态。").arg(m_selectedVersionId));
                loadVersions();
            } else {
                QMessageBox::critical(this,
                                      QString::fromUtf8("操作失败"),
                                      QString::fromUtf8("设置失败，请重试。"));
            }
        }
    }
}

void VersionManagerDialog::onDeleteClicked() {
    if (m_selectedVersionId <= 0) return;

    DatabaseManager *db = DatabaseManager::instance();
    DatabaseManager::BackupVersionInfo info = db->getBackupVersionInfo(m_selectedVersionId);

    if (info.isProtected) {
        QMessageBox::warning(this,
                             QString::fromUtf8("无法删除"),
                             QString::fromUtf8("无法删除受保护的版本。\n\n"
                                 "请先取消保护，然后再删除。"));
        return;
    }

    QString message = QString::fromUtf8(
                "确定要删除版本 %1 吗？\n\n"
                "━━━━━━━━━━━━━━━\n"
                "描述: %2\n"
                "━━━━━━━━━━━━━━━\n"
                "此操作不可恢复！\n"
                "备份文件也将从磁盘删除。").arg(m_selectedVersionId)
            .arg(info.description.isEmpty() ? QString::fromUtf8("（无）") : info.description);

    QMessageBox::StandardButton reply = QMessageBox::warning(this,
                                                             QString::fromUtf8("确认删除"),
                                                             message,
                                                             QMessageBox::Yes | QMessageBox::No,
                                                             QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        if (db->deleteBackupVersion(m_selectedVersionId)) {
            QMessageBox::information(this,
                                     QString::fromUtf8("删除成功"),
                                     QString::fromUtf8("版本 %1 已成功删除。").arg(m_selectedVersionId));
            m_selectedVersionId = -1;
            loadVersions();
        } else {
            QMessageBox::critical(this,
                                  QString::fromUtf8("删除失败"),
                                  QString::fromUtf8("删除版本失败，请重试。"));
        }
    }
}

void VersionManagerDialog::onTableSelectionChanged() {
    int currentRow = m_tableWidget->currentRow();
    if (currentRow >= 0) {
        QTableWidgetItem *item = m_tableWidget->item(currentRow, 0);
        if (item) {
            m_selectedVersionId = item->data(Qt::UserRole).toInt();
        }
    } else {
        m_selectedVersionId = -1;
    }

    updateButtonStates();
}

void VersionManagerDialog::onCloseClicked() {
    accept();
}
