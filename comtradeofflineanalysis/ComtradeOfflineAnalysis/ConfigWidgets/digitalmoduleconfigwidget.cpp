#include "../Database/databasemanager.h"
#include "GlobalSignals.h"
#include "kafkamodulecsvimporthelper.h"
#include "digitalmoduleconfigwidget.h"
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QDebug>
#include <QLabel>
#include <QCheckBox>
#include <QGroupBox>
#include <QGridLayout>
#include <QRegularExpression>
#include <QSet>
#include <QHash>

DigitalModuleConfigWidget::DigitalModuleConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadConfigs();
}

void DigitalModuleConfigWidget::refreshData()
{
    loadConfigs();
}

void DigitalModuleConfigWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    m_tableView = new QTableView(this);
    m_model = new QStandardItemModel(this);

    // 表头增加"设备内通道号"列
    QStringList headers;
    headers << "全局ID" << "设备内通道号" << "通道名称" << "通道类型" << "相别"
            << "Kafka Topic通道名称" << "Kafka Topic通道号";
    m_model->setHorizontalHeaderLabels(headers);

    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableView->setAlternatingRowColors(true);

    // 表头样式 - 文字加粗，与电压电流模块保持一致
    m_tableView->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );

    // 列宽优化 - Interactive模式允许手动调节
    m_tableView->horizontalHeader()->setStretchLastSection(false);
    m_tableView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);  // 全局ID - 可拖动
    m_tableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);  // 设备内通道号 - 可拖动
    m_tableView->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);  // 通道名称 - 可拖动
    m_tableView->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);  // 通道类型 - 可拖动
    m_tableView->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Interactive);  // 相别 - 可拖动
    m_tableView->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Interactive);  // Kafka Topic名称 - 可拖动
    m_tableView->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Interactive);  // Kafka Topic通道号 - 可拖动

    // 设置列宽 - 保证所有列的文字都能完整显示
    m_tableView->setColumnWidth(0, 70);   // 全局ID
    m_tableView->setColumnWidth(1, 110);   // 设备内通道号
    m_tableView->setColumnWidth(2, 240);   // 通道名称
    m_tableView->setColumnWidth(3, 80);    // 通道类型
    m_tableView->setColumnWidth(4, 50);    // 相别
    m_tableView->setColumnWidth(5, 150);   // Kafka Topic通道名称
    m_tableView->setColumnWidth(6, 130);   // Kafka Topic通道号

    // 按钮组
    QWidget *buttonWidget = new QWidget(this);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 0, 0, 0);

    m_addButton = new QPushButton("添加", this);
    m_editButton = new QPushButton("编辑", this);
    m_deleteButton = new QPushButton("删除", this);
    m_exportButton = new QPushButton("导出", this);
    m_importButton = new QPushButton("导入", this);

    buttonLayout->addStretch();
    buttonLayout->addWidget(m_addButton);
    buttonLayout->addWidget(m_editButton);
    buttonLayout->addWidget(m_deleteButton);
    buttonLayout->addWidget(m_exportButton);
    buttonLayout->addWidget(m_importButton);

    connect(m_addButton, &QPushButton::clicked, this, &DigitalModuleConfigWidget::onAddClicked);
    connect(m_editButton, &QPushButton::clicked, this, &DigitalModuleConfigWidget::onEditClicked);
    connect(m_deleteButton, &QPushButton::clicked, this, &DigitalModuleConfigWidget::onDeleteClicked);
    connect(m_exportButton, &QPushButton::clicked, this, &DigitalModuleConfigWidget::onExportClicked);
    connect(m_importButton, &QPushButton::clicked, this, &DigitalModuleConfigWidget::onImportClicked);
    connect(m_tableView, &QTableView::doubleClicked, this, &DigitalModuleConfigWidget::onTableDoubleClicked);
    connect(m_tableView, &QTableView::customContextMenuRequested, this, &DigitalModuleConfigWidget::onContextMenuRequested);
    m_tableView->setContextMenuPolicy(Qt::CustomContextMenu);

    mainLayout->addWidget(m_tableView);
    mainLayout->addWidget(buttonWidget);
}

void DigitalModuleConfigWidget::loadConfigs()
{
    m_model->removeRows(0, m_model->rowCount());

    QList<DigitalModuleChannelConfig> configs = DatabaseManager::instance()->getAllDigitalModuleChannelConfigs();

    for (const auto& config : configs) {
        QList<QStandardItem*> rowItems;

        rowItems << new QStandardItem(QString::number(config.id));
        rowItems << new QStandardItem(QString::number(config.deviceChannelNumber));
        rowItems << new QStandardItem(config.channelName);
        rowItems << new QStandardItem(config.channelType);
        rowItems << new QStandardItem(config.phase);
        rowItems << new QStandardItem(config.kafkaTopicName);
        rowItems << new QStandardItem(QString::number(config.kafkaChannelNumber));

        m_model->appendRow(rowItems);
    }
}

void DigitalModuleConfigWidget::onAddClicked()
{
    showEditDialog();
}

void DigitalModuleConfigWidget::onEditClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::warning(this, "警告", "请选择要编辑的记录！");
        return;
    }

    int row = selected.first().row();
    int id = m_model->item(row, 0)->text().toInt();

    DigitalModuleChannelConfig config = DatabaseManager::instance()->loadDigitalModuleChannelConfig(id);
    showEditDialog(config);
}

void DigitalModuleConfigWidget::onDeleteClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::warning(this, "警告", "请选择要删除的记录！");
        return;
    }

    int row = selected.first().row();
    int id = m_model->item(row, 0)->text().toInt();
    QString channelName = m_model->item(row, 2)->text();

    // 先检查是否有开关量判据引用该通道
    QList<ChannelReference> references = DatabaseManager::instance()->getDigitalModuleChannelReferences(id);

    if (!references.isEmpty()) {
        // 构建引用详情字符串
        QStringList refDetails;
        QSet<int> uniqueRecordIds;
        for (const auto& ref : references) {
            if (!uniqueRecordIds.contains(ref.recordId)) {
                uniqueRecordIds.insert(ref.recordId);
                refDetails << QString("• %1 - %2").arg(ref.channelName).arg(ref.judgmentType);
            }
        }

        QString message = QString("该通道 '%1' 正被以下判据配置使用：\n\n%2\n\n"
                               "删除后将同时删除相关判据配置！\n是否继续？")
                       .arg(channelName)
                       .arg(refDetails.join("\n"));

        int result = QMessageBox::question(this, "确认删除",
            message,
            QMessageBox::Yes | QMessageBox::No);

        if (result == QMessageBox::No) {
            return;
        }

        // 收集所有需要删除的判据配置ID
        QList<int> channelConfigIds;
        for (const auto& ref : references) {
            if (!channelConfigIds.contains(ref.recordId)) {
                channelConfigIds.append(ref.recordId);
            }
        }

        // 使用新的删除方法，同时删除通道和关联的判据配置
        if (DatabaseManager::instance()->deleteDigitalModuleChannelWithReferences(id, channelConfigIds)) {
            QMessageBox::information(this, "提示", "删除成功！相关判据配置已一并删除。");
            loadConfigs();
        } else {
            QMessageBox::warning(this, "警告", "删除失败！");
        }
    } else {
        // 没有引用，直接删除
        int result = QMessageBox::question(this, "确认删除",
            QString("确定要删除通道 '%1' 吗？").arg(channelName),
            QMessageBox::Yes | QMessageBox::No);

        if (result == QMessageBox::Yes) {
            if (DatabaseManager::instance()->deleteDigitalModuleChannelConfig(id)) {
                QMessageBox::information(this, "提示", "删除成功！");
                loadConfigs();
            } else {
                QMessageBox::warning(this, "警告", "删除失败！");
            }
        }
    }
}

void DigitalModuleConfigWidget::onTableDoubleClicked(const QModelIndex &index)
{
    onEditClicked();
}

void DigitalModuleConfigWidget::onContextMenuRequested(const QPoint &pos)
{
    QMenu menu(this);

    // 创建图标
    QPixmap addPix(24, 24); addPix.fill(Qt::transparent);
    QPainter addP(&addPix); addP.setRenderHint(QPainter::Antialiasing);
    addP.setPen(QPen(QColor("#4CAF50"), 2));
    addP.drawLine(12, 4, 12, 20); addP.drawLine(4, 12, 20, 12);

    QPixmap editPix(24, 24); editPix.fill(Qt::transparent);
    QPainter editP(&editPix); editP.setRenderHint(QPainter::Antialiasing);
    editP.setPen(QPen(QColor("#2196F3"), 2));
    editP.drawRect(4, 8, 12, 8); editP.drawLine(8, 4, 16, 4); editP.drawLine(16, 4, 16, 8); editP.drawLine(16, 8, 20, 12); editP.drawLine(20, 12, 16, 16);

    QPixmap deletePix(24, 24); deletePix.fill(Qt::transparent);
    QPainter delP(&deletePix); delP.setRenderHint(QPainter::Antialiasing);
    delP.setPen(QPen(QColor("#F44336"), 2));
    delP.drawLine(6, 6, 18, 18); delP.drawLine(18, 6, 6, 18);

    QPixmap importPix(24, 24); importPix.fill(Qt::transparent);
    QPainter impP(&importPix); impP.setRenderHint(QPainter::Antialiasing);
    impP.setPen(QPen(QColor("#FF9800"), 2));
    impP.drawLine(12, 4, 12, 14); impP.drawLine(8, 10, 12, 14); impP.drawLine(16, 10, 12, 14);
    impP.drawRect(4, 16, 16, 4);

    QPixmap exportPix(24, 24); exportPix.fill(Qt::transparent);
    QPainter expP(&exportPix); expP.setRenderHint(QPainter::Antialiasing);
    expP.setPen(QPen(QColor("#9C27B0"), 2));
    expP.drawLine(12, 20, 12, 10); expP.drawLine(8, 14, 12, 10); expP.drawLine(16, 14, 12, 10);
    expP.drawRect(4, 4, 16, 4);

    QAction *addAction = menu.addAction(QIcon(addPix), "添加");
    QAction *editAction = menu.addAction(QIcon(editPix), "编辑");
    QAction *deleteAction = menu.addAction(QIcon(deletePix), "删除");
    menu.addSeparator();
    QAction *importAction = menu.addAction(QIcon(importPix), "导入");
    QAction *exportAction = menu.addAction(QIcon(exportPix), "导出");

    QAction *selectedAction = menu.exec(m_tableView->viewport()->mapToGlobal(pos));

    if (selectedAction == addAction) {
        onAddClicked();
    } else if (selectedAction == editAction) {
        onEditClicked();
    } else if (selectedAction == deleteAction) {
        onDeleteClicked();
    } else if (selectedAction == importAction) {
        onImportClicked();
    } else if (selectedAction == exportAction) {
        onExportClicked();
    }
}

void DigitalModuleConfigWidget::showEditDialog(const DigitalModuleChannelConfig& config)
{
    QDialog dialog(this);
    dialog.setWindowTitle(config.id <= 0 ? "添加开关量通道配置" : "编辑开关量通道配置");
    dialog.setMinimumWidth(400);

    QFormLayout *formLayout = new QFormLayout(&dialog);

    QSpinBox *deviceChannelSpin = new QSpinBox(&dialog);
    deviceChannelSpin->setRange(0, 9999);
    deviceChannelSpin->setValue(config.deviceChannelNumber);
    deviceChannelSpin->setAttribute(Qt::WA_InputMethodEnabled, false);
    formLayout->addRow("设备内通道号:", deviceChannelSpin);

    QLineEdit *channelNameEdit = new QLineEdit(&dialog);
    channelNameEdit->setText(config.channelName);
    channelNameEdit->setPlaceholderText("例如: 1#线路断路器状态");
    channelNameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    formLayout->addRow("通道名称:", channelNameEdit);

    QComboBox *phaseComboBox = new QComboBox(&dialog);
    phaseComboBox->addItems({"", "A", "B", "C", "N"});
    phaseComboBox->setAttribute(Qt::WA_InputMethodEnabled, false);
    if (!config.phase.isEmpty()) {
        phaseComboBox->setCurrentText(config.phase);
    }
    formLayout->addRow("相别:", phaseComboBox);

    QLineEdit *topicNameEdit = new QLineEdit(&dialog);
    topicNameEdit->setText(config.kafkaTopicName);
    topicNameEdit->setPlaceholderText("例如: Ssu001");
    topicNameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    formLayout->addRow("Kafka Topic名称:", topicNameEdit);

    QSpinBox *channelNumberSpin = new QSpinBox(&dialog);
    channelNumberSpin->setRange(1, 999);
    channelNumberSpin->setValue(config.kafkaChannelNumber > 0 ? config.kafkaChannelNumber : 1);
    channelNumberSpin->setAttribute(Qt::WA_InputMethodEnabled, false);
    formLayout->addRow("Kafka通道号:", channelNumberSpin);

    dialog.setAttribute(Qt::WA_InputMethodEnabled, true);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    QPushButton *okButton = buttonBox->button(QDialogButtonBox::Ok);
    okButton->setText("保存");

    disconnect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(okButton, &QPushButton::clicked, &dialog, [&]() {
        DigitalModuleChannelConfig tempConfig = config;
        tempConfig.deviceChannelNumber = deviceChannelSpin->value();
        tempConfig.channelName = channelNameEdit->text().trimmed();
        tempConfig.phase = phaseComboBox->currentText();
        tempConfig.kafkaTopicName = topicNameEdit->text().trimmed();
        tempConfig.kafkaChannelNumber = channelNumberSpin->value();

        if (validateConfig(tempConfig)) {
            dialog.setResult(QDialog::Accepted);
            dialog.accept();
        }
    });

    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    formLayout->addRow(buttonBox);

    if (dialog.exec() == QDialog::Accepted) {
        DigitalModuleChannelConfig newConfig = config;
        newConfig.deviceChannelNumber = deviceChannelSpin->value();
        newConfig.channelName = channelNameEdit->text().trimmed();
        newConfig.phase = phaseComboBox->currentText();
        newConfig.kafkaTopicName = topicNameEdit->text().trimmed();
        newConfig.kafkaChannelNumber = channelNumberSpin->value();

        if (DatabaseManager::instance()->saveDigitalModuleChannelConfig(newConfig)) {
            QMessageBox::information(this, "提示",
                config.id <= 0 ? "添加成功！" : "修改成功！");
            loadConfigs();
        } else {
            QMessageBox::warning(this, "警告", "保存失败！可能存在重复的配置。");
        }
    }
}

bool DigitalModuleConfigWidget::validateConfig(const DigitalModuleChannelConfig& config)
{
    if (config.channelName.isEmpty()) {
        QMessageBox::warning(this, "警告", "通道名称不能为空！");
        return false;
    }

    if (config.kafkaTopicName.isEmpty()) {
        QMessageBox::warning(this, "警告", "Kafka Topic名称不能为空！");
        return false;
    }

    if (config.kafkaChannelNumber <= 0) {
        QMessageBox::warning(this, "警告", "Kafka通道号必须大于0！");
        return false;
    }

    return true;
}

void DigitalModuleConfigWidget::onExportClicked()
{
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "导出开关量模块通道配置",
        QCoreApplication::applicationDirPath() + "/digital_module_config.csv",
        "CSV Files (*.csv);;All Files (*)"
    );

    if (filePath.isEmpty()) {
        return;
    }

    if (exportToCSV(filePath)) {
        QMessageBox::information(this, "提示", QString("导出成功！\n文件保存至: %1").arg(filePath));
    } else {
        QMessageBox::warning(this, "错误", "导出失败！");
    }
}

bool DigitalModuleConfigWidget::exportToCSV(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    // 写入UTF-8 BOM
    file.write("\xEF\xBB\xBF");

    // 直接使用UTF-8字节写入
    QByteArray utf8Data;

    // 表头
    utf8Data.append("全局ID,设备内通道号,通道名称,相别,Kafka Topic名称,Kafka Topic通道号\n");

    // 数据行
    QList<DigitalModuleChannelConfig> configs = DatabaseManager::instance()->getAllDigitalModuleChannelConfigs();
    for (const auto& config : configs) {
        QString line = QString("%1,%2,%3,%4,%5,%6\n")
               .arg(config.id)
               .arg(config.deviceChannelNumber)
               .arg(escapeCSV(config.channelName))
               .arg(config.phase)
               .arg(escapeCSV(config.kafkaTopicName))
               .arg(config.kafkaChannelNumber);
        utf8Data.append(line.toUtf8());
    }

    file.write(utf8Data);
    file.close();
    return true;
}

void DigitalModuleConfigWidget::onImportClicked()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "导入开关量模块通道配置",
        QCoreApplication::applicationDirPath(),
        "CSV Files (*.csv);;All Files (*)"
    );

    if (filePath.isEmpty()) {
        return;
    }

    // 检查是否启用自动备份
    if (DatabaseManager::instance()->isAutoBackupEnabled()) {
        int versionId = DatabaseManager::instance()->createFullBackup(
            QString::fromUtf8("开关量模块导入前备份"), false);
        if (versionId <= 0) {
            QMessageBox::StandardButton reply = QMessageBox::question(this,
                QString::fromUtf8("备份失败"),
                QString::fromUtf8("创建自动备份失败，是否继续导入？\n（继续导入可能会在出错时无法恢复）"),
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);
            if (reply != QMessageBox::Yes) {
                return;
            }
        }
    }

    QString errorMsg;
    if (!importFromCSV(filePath, errorMsg)) {
        if (!errorMsg.isEmpty()) {
            QMessageBox::warning(this, QString::fromUtf8("导入失败"), errorMsg);
        }
        return;
    }

    loadConfigs();
    QMessageBox::information(this, QString::fromUtf8("提示"), errorMsg);
}

bool DigitalModuleConfigWidget::importFromCSV(const QString& filePath, QString& errorMsg)
{
    auto parseRow = [](const QStringList& fields, bool hasId, int lineNumber,
                       DigitalModuleChannelConfig& config, QString& error) -> bool {
        int index = 0;
        if (hasId) {
            bool idOk = true;
            QString idText = fields[index++].trimmed();
            if (!idText.isEmpty()) {
                config.id = idText.toInt(&idOk);
            }
            if (!idOk || config.id < 0) {
                error = QString::fromUtf8("第%1行：全局ID格式不正确。").arg(lineNumber);
                return false;
            }
        }

        bool ok = true;
        config.deviceChannelNumber = fields[index++].trimmed().toInt(&ok);
        if (!ok || config.deviceChannelNumber < 0) {
            error = QString::fromUtf8("第%1行：设备内通道号格式不正确，应为非负整数。").arg(lineNumber);
            return false;
        }

        config.channelName = fields[index++].trimmed();
        config.phase = fields[index++].trimmed();
        config.kafkaTopicName = fields[index++].trimmed();
        config.kafkaChannelNumber = fields[index++].trimmed().toInt(&ok);
        if (!ok || config.kafkaChannelNumber < 0) {
            error = QString::fromUtf8("第%1行：Kafka Topic通道号格式不正确，应为非负整数。").arg(lineNumber);
            return false;
        }

        if (config.channelName.isEmpty() || config.kafkaTopicName.isEmpty()) {
            error = QString::fromUtf8("第%1行：通道名称和Kafka Topic名称不能为空。").arg(lineNumber);
            return false;
        }

        config.channelType = QString::fromUtf8("开关量");
        return true;
    };

    auto syncAfterImport = [](QString& warning) -> bool {
        if (!DatabaseManager::instance()->syncDigitalChannelsFromModuleConfig()) {
            warning = QString::fromUtf8("开关量基础通道同步失败，请手动刷新开关量通道配置。");
            return false;
        }
        if (!DatabaseManager::instance()->syncJudgmentConfigs("DigitalChannelConfigTable")) {
            warning = QString::fromUtf8("开关量判据定义同步失败，请在开关量通道配置中重新保存判据。");
            return false;
        }
        return true;
    };

    return KafkaModuleCsvImport::safeImport<DigitalModuleChannelConfig>(
        this,
        filePath,
        errorMsg,
        QString::fromUtf8("Kafka 开关量模块通道配置"),
        "DigitalModuleChannelConfigTable",
        5,
        DatabaseManager::instance()->getAllDigitalModuleChannelConfigs(),
        parseRow,
        [](const DigitalModuleChannelConfig& config) { return DatabaseManager::instance()->saveDigitalModuleChannelConfig(config); },
        [](int id) { return DatabaseManager::instance()->deleteDigitalModuleChannelConfig(id); },
        syncAfterImport);

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        errorMsg = "无法打开文件！";
        return false;
    }

    QByteArray rawData = file.readAll();
    file.close();

    // 检测BOM并移除
    QByteArray data = rawData;
    if (data.startsWith("\xEF\xBB\xBF")) {
        data = data.mid(3);
    } else if (data.startsWith("\xFF\xFE") || data.startsWith("\xFE\xFF")) {
        errorMsg = "文件编码不正确，请确保文件为UTF-8编码！";
        return false;
    }

    // 转换为QString
    QString content = QString::fromUtf8(data);
    QStringList lines = content.split('\n');

    if (lines.isEmpty()) {
        errorMsg = "文件中没有数据！";
        return false;
    }

    // 解析表头
    QString firstLine = lines.first().trimmed();

    // 查找数据开始的行
    int dataStartRow = 0;

    // 检查第一行是否是表头
    if (firstLine.contains("通道") || firstLine.contains("设备内") || firstLine.contains("Topic")) {
        dataStartRow = 1;

        // 验证表头包含必需字段
        if (!firstLine.contains("设备内通道号") && !firstLine.contains("通道号")) {
            errorMsg = "CSV文件格式不正确！\n缺少'设备内通道号'列。\n当前表头：" + firstLine;
            return false;
        }
    }

    // 解析数据行
    QList<QStringList> allRows;
    for (int i = dataStartRow; i < lines.size(); ++i) {
        QString line = lines[i].trimmed();
        if (line.isEmpty()) {
            continue;
        }

        QStringList fields = parseCSVLine(line);
        if (fields.size() < 5) {
            errorMsg = QString("第%1行：字段数量不足，期望5个字段，实际%2个\n行内容：%3")
                          .arg(i + 1).arg(fields.size()).arg(line.left(100));
            return false;
        }
        allRows.append(fields);
    }

    if (allRows.isEmpty()) {
        errorMsg = "文件中没有有效数据行！";
        return false;
    }

    // 验证导入数据
    if (!validateImportData(allRows, errorMsg)) {
        return false;
    }

    // 先删除所有现有配置（替换模式），并重置AUTOINCREMENT计数器
    QList<DigitalModuleChannelConfig> existingConfigs = DatabaseManager::instance()->getAllDigitalModuleChannelConfigs();
    for (const auto& cfg : existingConfigs) {
        DatabaseManager::instance()->deleteDigitalModuleChannelConfig(cfg.id);
    }
    
    // 重置AUTOINCREMENT计数器
    DatabaseManager::instance()->resetAutoIncrement("DigitalModuleChannelConfigTable");

    // 导入新配置
    int successCount = 0;
    int failCount = 0;
    QSet<QString> usedChannelNames;
    for (const auto& fields : allRows) {
        DigitalModuleChannelConfig config;
        config.deviceChannelNumber = fields[0].toInt();
        config.channelName = fields[1];
        config.phase = fields[2];
        config.kafkaTopicName = fields[3];
        config.kafkaChannelNumber = fields[4].toInt();
        config.channelType = "开关量";

        QString baseName = config.channelName;
        int suffix = 1;
        while (usedChannelNames.contains(config.channelName)) {
            config.channelName = QString("%1_%2").arg(baseName).arg(suffix++);
        }
        usedChannelNames.insert(config.channelName);

        if (DatabaseManager::instance()->saveDigitalModuleChannelConfig(config)) {
            successCount++;
        } else {
            failCount++;
        }
    }

    if (failCount > 0) {
        errorMsg = QString("导入完成！成功 %1 条，失败 %2 条").arg(successCount).arg(failCount);
        return false;
    }

    return true;
}

bool DigitalModuleConfigWidget::validateImportData(const QList<QStringList>& data, QString& errorMsg)
{
    for (int i = 0; i < data.size(); ++i) {
        const QStringList& fields = data[i];
        int rowNum = i + 2;

        // 验证设备内通道号
        bool ok;
        fields[0].toInt(&ok);
        if (!ok || fields[0].toInt() < 0) {
            errorMsg = QString("第%1行：设备内通道号 '%2' 格式不正确，应为非负整数").arg(rowNum).arg(fields[0]);
            return false;
        }

        // 验证通道名称
        if (fields[1].trimmed().isEmpty()) {
            errorMsg = QString("第%1行：通道名称不能为空").arg(rowNum);
            return false;
        }

        // 验证Kafka Topic名称
        if (fields[3].trimmed().isEmpty()) {
            errorMsg = QString("第%1行：Kafka Topic名称不能为空").arg(rowNum);
            return false;
        }

        // 验证Kafka Topic通道号
        fields[4].toInt(&ok);
        if (!ok || fields[4].toInt() < 0) {
            errorMsg = QString("第%1行：Kafka Topic通道号 '%2' 格式不正确，应为非负整数").arg(rowNum).arg(fields[4]);
            return false;
        }

        // 检查同一批次内重复
        for (int j = i + 1; j < data.size(); ++j) {
            if (fields[3] == data[j][3] && fields[4] == data[j][4]) {
                errorMsg = QString("第%1行与第%2行：Kafka Topic '%3' + 通道号 %4 重复")
                              .arg(rowNum).arg(j + 2).arg(fields[3]).arg(fields[4]);
                return false;
            }
        }
    }

    return true;
}

QString DigitalModuleConfigWidget::escapeCSV(const QString& value)
{
    QString val = value;
    if (val.contains(",") || val.contains("\"") || val.contains("\n")) {
        return "\"" + val.replace("\"", "\"\"") + "\"";
    }
    return val;
}

QStringList DigitalModuleConfigWidget::parseCSVLine(const QString& line)
{
    QStringList result;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.length(); ++i) {
        QChar c = line[i];

        if (c == '"') {
            if (inQuotes) {
                if (i + 1 < line.length() && line[i + 1] == '"') {
                    current += '"';
                    i++;
                } else {
                    inQuotes = false;
                }
            } else {
                inQuotes = true;
            }
        } else if (c == ',' && !inQuotes) {
            result.append(current);
            current.clear();
        } else {
            current += c;
        }
    }
    result.append(current);

    return result;
}
