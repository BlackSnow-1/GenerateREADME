#include "../Database/databasemanager.h"
#include "voltagemoduleconfigwidget.h"
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QDebug>
#include <QLabel>
#include <QCheckBox>
#include <QGroupBox>
#include <QRegularExpression>
#include <QSet>

VoltageModuleConfigWidget::VoltageModuleConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadConfigs();
}

void VoltageModuleConfigWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    m_tableView = new QTableView(this);
    m_model = new QStandardItemModel(this);

    // 表头增加"设备内通道号"列
    QStringList headers;
    headers << "全局ID" << "设备内通道号" << "通道名称" << "通道类型" << "相别"
            << "Kafka Topic通道名称" << "Kafka Topic通道号" << "二次值转换系数";
    m_model->setHorizontalHeaderLabels(headers);

    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableView->setAlternatingRowColors(true);

    // 表头样式 - 文字加粗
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
    m_tableView->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Interactive);  // 转换系数 - 可拖动

    // 设置列宽 - 保证所有列的文字都能完整显示
    m_tableView->setColumnWidth(0, 70);   // 全局ID
    m_tableView->setColumnWidth(1, 110);   // 设备内通道号
    m_tableView->setColumnWidth(2, 240);   // 通道名称
    m_tableView->setColumnWidth(3, 80);    // 通道类型
    m_tableView->setColumnWidth(4, 50);    // 相别
    m_tableView->setColumnWidth(5, 150);   // Kafka Topic通道名称
    m_tableView->setColumnWidth(6, 130);   // Kafka Topic通道号
    m_tableView->setColumnWidth(7, 120);   // 二次值转换系数

    // 按钮组
    QWidget *buttonWidget = new QWidget(this);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 0, 0, 0);

    m_addButton = new QPushButton("添加", this);
    m_batchAddButton = new QPushButton("批量增加", this);
    m_editButton = new QPushButton("编辑", this);
    m_deleteButton = new QPushButton("删除", this);
    m_refreshButton = new QPushButton("刷新", this);
    m_exportButton = new QPushButton("导出", this);
    m_importButton = new QPushButton("导入", this);

    buttonLayout->addStretch();
    buttonLayout->addWidget(m_addButton);
    buttonLayout->addWidget(m_batchAddButton);
    buttonLayout->addWidget(m_editButton);
    buttonLayout->addWidget(m_deleteButton);
    buttonLayout->addWidget(m_refreshButton);
    buttonLayout->addWidget(m_exportButton);
    buttonLayout->addWidget(m_importButton);

    connect(m_addButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onAddClicked);
    connect(m_batchAddButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onBatchAddClicked);
    connect(m_editButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onEditClicked);
    connect(m_deleteButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onDeleteClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onRefreshClicked);
    connect(m_exportButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onExportClicked);
    connect(m_importButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onImportClicked);
    connect(m_tableView, &QTableView::doubleClicked, this, &VoltageModuleConfigWidget::onTableDoubleClicked);

    mainLayout->addWidget(m_tableView);
    mainLayout->addWidget(buttonWidget);
}

void VoltageModuleConfigWidget::loadConfigs()
{
    m_model->removeRows(0, m_model->rowCount());

    QList<VoltageModuleChannelConfig> configs = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();

    for (const auto& config : configs) {
        QList<QStandardItem*> rowItems;

        rowItems << new QStandardItem(QString::number(config.id));
        rowItems << new QStandardItem(QString::number(config.deviceChannelNumber));
        rowItems << new QStandardItem(config.channelName);
        rowItems << new QStandardItem(config.channelType);
        rowItems << new QStandardItem(config.phase);
        rowItems << new QStandardItem(config.kafkaTopicName);
        rowItems << new QStandardItem(QString::number(config.kafkaChannelNumber));
        rowItems << new QStandardItem(QString::number(config.conversionCoefficient, 'f', 7));

        m_model->appendRow(rowItems);
    }
}

void VoltageModuleConfigWidget::onAddClicked()
{
    showEditDialog();
}

void VoltageModuleConfigWidget::onBatchAddClicked()
{
    showBatchAddDialog();
}

void VoltageModuleConfigWidget::showBatchAddDialog()
{
    QDialog dialog(this);
    dialog.setWindowTitle("批量增加电压通道配置");
    dialog.setMinimumWidth(500);
    dialog.setAttribute(Qt::WA_InputMethodEnabled, true);

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);

    // 第一行：公共参数
    QGroupBox *commonGroup = new QGroupBox("公共参数", &dialog);
    QFormLayout *commonLayout = new QFormLayout(commonGroup);

    QLineEdit *topicNameEdit = new QLineEdit(&dialog);
    topicNameEdit->setPlaceholderText("例如: Ssu001");
    commonLayout->addRow("Kafka Topic名称:", topicNameEdit);

    QSpinBox *startChannelSpin = new QSpinBox(&dialog);
    startChannelSpin->setRange(1, 999);
    startChannelSpin->setValue(1);
    startChannelSpin->setPrefix("起始通道号: ");
    commonLayout->addRow("", startChannelSpin);

    QSpinBox *countSpin = new QSpinBox(&dialog);
    countSpin->setRange(1, 100);
    countSpin->setValue(10);
    countSpin->setPrefix("增加数量: ");
    commonLayout->addRow("", countSpin);

    QDoubleSpinBox *coefficientSpin = new QDoubleSpinBox(&dialog);
    coefficientSpin->setRange(0.0000001, 999999.0);
    coefficientSpin->setDecimals(7);
    coefficientSpin->setSingleStep(0.0000001);
    coefficientSpin->setValue(0.0007782);
    coefficientSpin->setPrefix("二次值转换系数: ");
    commonLayout->addRow("", coefficientSpin);

    mainLayout->addWidget(commonGroup);

    // 第二部分：相别设置
    QGroupBox *phaseGroup = new QGroupBox("相别配置（勾选要添加的相别）", &dialog);
    QGridLayout *phaseLayout = new QGridLayout(phaseGroup);

    QMap<QString, QCheckBox*> phaseCheckboxes;
    QStringList phases = {"A", "B", "C", "N", "Uab", "Ubc", "Uca"};
    for (int i = 0; i < phases.size(); ++i) {
        QCheckBox *checkBox = new QCheckBox(phases[i], &dialog);
        checkBox->setChecked(true);
        phaseCheckboxes[phases[i]] = checkBox;
        phaseLayout->addWidget(checkBox);
    }

    mainLayout->addWidget(phaseGroup);

    // 第三部分：通道名称模板
    QGroupBox *nameGroup = new QGroupBox("通道名称模板", &dialog);
    QFormLayout *nameLayout = new QFormLayout(nameGroup);

    QLineEdit *nameTemplateEdit = new QLineEdit(&dialog);
    nameTemplateEdit->setPlaceholderText("例如: %1线路%2相电压 (%1=线路号,%2=相别)");
    nameLayout->addRow("名称格式:", nameTemplateEdit);

    QSpinBox *lineNumSpin = new QSpinBox(&dialog);
    lineNumSpin->setRange(1, 999);
    lineNumSpin->setValue(1);
    lineNumSpin->setPrefix("线路编号: ");
    nameLayout->addRow("", lineNumSpin);

    mainLayout->addWidget(nameGroup);

    // 按钮
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    // 获取公共参数
    QString topicName = topicNameEdit->text().trimmed();
    int startChannel = startChannelSpin->value();
    int addCount = countSpin->value();
    double coefficient = coefficientSpin->value();
    int lineNum = lineNumSpin->value();
    QString nameTemplate = nameTemplateEdit->text().trimmed();

    if (topicName.isEmpty()) {
        QMessageBox::warning(this, "警告", "Kafka Topic名称不能为空！");
        return;
    }

    // 收集选中的相别
    QStringList selectedPhases;
    for (auto it = phaseCheckboxes.begin(); it != phaseCheckboxes.end(); ++it) {
        if (it.value()->isChecked()) {
            selectedPhases.append(it.key());
        }
    }

    if (selectedPhases.isEmpty()) {
        QMessageBox::warning(this, "警告", "请至少选择一个相别！");
        return;
    }

    // 生成配置列表
    QList<VoltageModuleChannelConfig> configs;
    int channelNumber = startChannel;
    int deviceChannel = 0;

    for (int i = 0; i < addCount; ++i) {
        for (const QString& phase : selectedPhases) {
            VoltageModuleChannelConfig config;
            config.channelType = "电压";

            // 通道名称：优先使用模板，否则使用默认格式
            if (!nameTemplate.isEmpty()) {
                config.channelName = nameTemplate.arg(lineNum).arg(phase);
            } else {
                config.channelName = QString("%1#线路%2相电压").arg(lineNum).arg(phase);
            }

            config.phase = phase;
            config.kafkaTopicName = topicName;
            config.kafkaChannelNumber = channelNumber;
            config.conversionCoefficient = coefficient;
            config.deviceChannelNumber = deviceChannel++;

            configs.append(config);
            channelNumber++;
        }
    }

    // 验证配置
    QString errorMsg;
    if (!validateBatchConfigs(configs, errorMsg)) {
        QMessageBox::warning(this, "警告", errorMsg);
        return;
    }

    // 保存配置
    int successCount = 0;
    int failCount = 0;
    for (const auto& config : configs) {
        if (DatabaseManager::instance()->saveVoltageModuleChannelConfig(config)) {
            successCount++;
        } else {
            failCount++;
        }
    }

    if (failCount == 0) {
        QMessageBox::information(this, "提示", QString("批量添加成功！共添加 %1 条记录。").arg(successCount));
    } else {
        QMessageBox::warning(this, "提示", QString("批量添加完成！成功 %1 条，失败 %2 条（可能存在重复配置）。").arg(successCount).arg(failCount));
    }

    loadConfigs();
}

bool VoltageModuleConfigWidget::validateBatchConfigs(const QList<VoltageModuleChannelConfig>& configs, QString& errorMsg)
{
    if (configs.isEmpty()) {
        errorMsg = "没有要添加的配置记录！";
        return false;
    }

    // 检查同一批次内是否有重复的Kafka Topic + 通道号组合
    QSet<QString> seenCombos;
    for (const auto& config : configs) {
        QString combo = config.kafkaTopicName + "_" + QString::number(config.kafkaChannelNumber);
        if (seenCombos.contains(combo)) {
            errorMsg = QString("同一批次中存在重复的 Kafka Topic (%1) 和通道号 (%2) 组合！")
                          .arg(config.kafkaTopicName).arg(config.kafkaChannelNumber);
            return false;
        }
        seenCombos.insert(combo);
    }

    return true;
}

void VoltageModuleConfigWidget::onEditClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::warning(this, "警告", "请选择要编辑的记录！");
        return;
    }

    int row = selected.first().row();
    int id = m_model->item(row, 0)->text().toInt();

    VoltageModuleChannelConfig config = DatabaseManager::instance()->loadVoltageModuleChannelConfig(id);
    showEditDialog(config);
}

void VoltageModuleConfigWidget::onDeleteClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::warning(this, "警告", "请选择要删除的记录！");
        return;
    }

    int row = selected.first().row();
    int id = m_model->item(row, 0)->text().toInt();
    QString channelName = m_model->item(row, 2)->text();

    // 先检查是否有模拟量判据引用该通道
    QList<ChannelReference> references = DatabaseManager::instance()->getVoltageModuleChannelReferences(id);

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
        QList<int> analogConfigIds;
        for (const auto& ref : references) {
            if (!analogConfigIds.contains(ref.recordId)) {
                analogConfigIds.append(ref.recordId);
            }
        }

        // 使用新的删除方法，同时删除通道和关联的判据配置
        if (DatabaseManager::instance()->deleteVoltageModuleChannelWithReferences(id, analogConfigIds)) {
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
            if (DatabaseManager::instance()->deleteVoltageModuleChannelConfig(id)) {
                QMessageBox::information(this, "提示", "删除成功！");
                loadConfigs();
            } else {
                QMessageBox::warning(this, "警告", "删除失败！");
            }
        }
    }
}

void VoltageModuleConfigWidget::onRefreshClicked()
{
    loadConfigs();
}

void VoltageModuleConfigWidget::onTableDoubleClicked(const QModelIndex &index)
{
    onEditClicked();
}

void VoltageModuleConfigWidget::showEditDialog(const VoltageModuleChannelConfig& config)
{
    QDialog dialog(this);
    dialog.setWindowTitle(config.id <= 0 ? "添加电压通道配置" : "编辑电压通道配置");
    dialog.setMinimumWidth(400);
    dialog.setAttribute(Qt::WA_InputMethodEnabled, true);

    QFormLayout *formLayout = new QFormLayout(&dialog);

    QSpinBox *deviceChannelSpin = new QSpinBox(&dialog);
    deviceChannelSpin->setRange(0, 9999);
    deviceChannelSpin->setValue(config.deviceChannelNumber);
    formLayout->addRow("设备内通道号:", deviceChannelSpin);

    QLineEdit *channelNameEdit = new QLineEdit(&dialog);
    channelNameEdit->setText(config.channelName);
    channelNameEdit->setPlaceholderText("例如: 1#线路A相电压");
    formLayout->addRow("通道名称:", channelNameEdit);

    QComboBox *phaseComboBox = new QComboBox(&dialog);
    phaseComboBox->addItems({"A", "B", "C", "N", "Uab", "Ubc", "Uca"});
    if (!config.phase.isEmpty()) {
        phaseComboBox->setCurrentText(config.phase);
    }
    formLayout->addRow("相别:", phaseComboBox);

    QLineEdit *topicNameEdit = new QLineEdit(&dialog);
    topicNameEdit->setText(config.kafkaTopicName);
    topicNameEdit->setPlaceholderText("例如: Ssu001");
    formLayout->addRow("Kafka Topic名称:", topicNameEdit);

    QSpinBox *channelNumberSpin = new QSpinBox(&dialog);
    channelNumberSpin->setRange(1, 999);
    channelNumberSpin->setValue(config.kafkaChannelNumber > 0 ? config.kafkaChannelNumber : 1);
    formLayout->addRow("Kafka通道号:", channelNumberSpin);

    QDoubleSpinBox *coefficientSpin = new QDoubleSpinBox(&dialog);
    coefficientSpin->setRange(0.0000001, 999999.0);
    coefficientSpin->setDecimals(7);
    coefficientSpin->setSingleStep(0.0000001);
    coefficientSpin->setValue(config.conversionCoefficient > 0 ? config.conversionCoefficient : 0.0007782);
    formLayout->addRow("二次值转换系数:", coefficientSpin);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    formLayout->addRow(buttonBox);

    if (dialog.exec() == QDialog::Accepted) {
        VoltageModuleChannelConfig newConfig = config;
        newConfig.deviceChannelNumber = deviceChannelSpin->value();
        newConfig.channelName = channelNameEdit->text().trimmed();
        newConfig.phase = phaseComboBox->currentText();
        newConfig.kafkaTopicName = topicNameEdit->text().trimmed();
        newConfig.kafkaChannelNumber = channelNumberSpin->value();
        newConfig.conversionCoefficient = coefficientSpin->value();

        if (!validateConfig(newConfig)) {
            return;
        }

        if (DatabaseManager::instance()->saveVoltageModuleChannelConfig(newConfig)) {
            QMessageBox::information(this, "提示",
                config.id <= 0 ? "添加成功！" : "修改成功！");
            loadConfigs();
        } else {
            QMessageBox::warning(this, "警告", "保存失败！可能存在重复的配置。");
        }
    }
}

bool VoltageModuleConfigWidget::validateConfig(const VoltageModuleChannelConfig& config)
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

    if (config.conversionCoefficient <= 0) {
        QMessageBox::warning(this, "警告", "转换系数必须大于0！");
        return false;
    }

    return true;
}

void VoltageModuleConfigWidget::onExportClicked()
{
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "导出电压模块通道配置",
        QCoreApplication::applicationDirPath() + "/voltage_module_config.csv",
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

bool VoltageModuleConfigWidget::exportToCSV(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    // 写入UTF-8 BOM
    file.write("\xEF\xBB\xBF");

    // 直接使用UTF-8字节写入，避免QTextStream二次编码
    QByteArray utf8Data;

    // 表头
    utf8Data.append("设备内通道号,通道名称,相别,Kafka Topic名称,Kafka Topic通道号,二次值转换系数\n");

    // 数据行
    QList<VoltageModuleChannelConfig> configs = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();
    for (const auto& config : configs) {
        QString line = QString("%1,%2,%3,%4,%5,%6\n")
               .arg(config.deviceChannelNumber)
               .arg(escapeCSV(config.channelName))
               .arg(config.phase)
               .arg(escapeCSV(config.kafkaTopicName))
               .arg(config.kafkaChannelNumber)
               .arg(config.conversionCoefficient, 0, 'f', 7);
        utf8Data.append(line.toUtf8());
    }

    file.write(utf8Data);
    file.close();
    return true;
}

void VoltageModuleConfigWidget::onImportClicked()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "导入电压模块通道配置",
        QCoreApplication::applicationDirPath(),
        "CSV Files (*.csv);;All Files (*)"
    );

    if (filePath.isEmpty()) {
        return;
    }

    QString errorMsg;
    if (!importFromCSV(filePath, errorMsg)) {
        QMessageBox::warning(this, "导入失败", errorMsg);
        return;
    }

    loadConfigs();
    QMessageBox::information(this, "提示", "导入成功！");
}

bool VoltageModuleConfigWidget::importFromCSV(const QString& filePath, QString& errorMsg)
{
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
        if (fields.size() < 6) {
            errorMsg = QString("第%1行：字段数量不足，期望6个字段，实际%2个\n行内容：%3")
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
    QList<VoltageModuleChannelConfig> existingConfigs = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();
    for (const auto& cfg : existingConfigs) {
        DatabaseManager::instance()->deleteVoltageModuleChannelConfig(cfg.id);
    }
    
    // 重置AUTOINCREMENT计数器，使新插入的记录id从1开始
    DatabaseManager::instance()->resetAutoIncrement("VoltageModuleChannelConfigTable");

    // 导入新配置
    int successCount = 0;
    int failCount = 0;
    QSet<QString> usedChannelNames;  // 跟踪本批次已使用的通道名称
    for (const auto& fields : allRows) {
        VoltageModuleChannelConfig config;
        config.deviceChannelNumber = fields[0].toInt();
        config.channelName = fields[1];
        config.phase = fields[2];
        config.kafkaTopicName = fields[3];
        config.kafkaChannelNumber = fields[4].toInt();
        config.conversionCoefficient = fields[5].toDouble();
        config.channelType = "电压";

        // 处理通道名称重复：为重复的通道名称添加序号
        QString baseName = config.channelName;
        int suffix = 1;
        while (usedChannelNames.contains(config.channelName)) {
            config.channelName = QString("%1_%2").arg(baseName).arg(suffix++);
        }
        usedChannelNames.insert(config.channelName);

        if (DatabaseManager::instance()->saveVoltageModuleChannelConfig(config)) {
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

bool VoltageModuleConfigWidget::validateImportData(const QList<QStringList>& data, QString& errorMsg)
{
    for (int i = 0; i < data.size(); ++i) {
        const QStringList& fields = data[i];
        int rowNum = i + 2;  // +2 因为表头占1行，行号从1开始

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

        // 验证相别
        QStringList validPhases = {"A", "B", "C", "N", "Uab", "Ubc", "Uca"};
        if (!validPhases.contains(fields[2])) {
            errorMsg = QString("第%1行：相别 '%2' 不正确，应为 A/B/C/N/Uab/Ubc/Uca 之一").arg(rowNum).arg(fields[2]);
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

        // 验证转换系数
        fields[5].toDouble(&ok);
        if (!ok || fields[5].toDouble() <= 0) {
            errorMsg = QString("第%1行：二次值转换系数 '%2' 格式不正确，应为正数").arg(rowNum).arg(fields[5]);
            return false;
        }

        // 检查同一批次内是否有重复的Kafka Topic + 通道号组合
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

QString VoltageModuleConfigWidget::escapeCSV(const QString& value)
{
    QString val = value;
    if (val.contains(",") || val.contains("\"") || val.contains("\n")) {
        return "\"" + val.replace("\"", "\"\"") + "\"";
    }
    return val;
}

QStringList VoltageModuleConfigWidget::parseCSVLine(const QString& line)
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
