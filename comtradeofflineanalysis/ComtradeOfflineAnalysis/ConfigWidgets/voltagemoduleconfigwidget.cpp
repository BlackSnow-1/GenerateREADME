#include "../Database/databasemanager.h"
#include "GlobalSignals.h"
#include "kafkamodulecsvimporthelper.h"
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
#include <QHash>

VoltageModuleConfigWidget::VoltageModuleConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadConfigs();
}

void VoltageModuleConfigWidget::refreshData()
{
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
            << "Kafka Topic通道名称" << "Kafka Topic通道号" << "一次值转换系数" << "二次值转换系数" << "标度因子";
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
    m_tableView->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Interactive);  // 一次值转换系数 - 可拖动
    m_tableView->horizontalHeader()->setSectionResizeMode(8, QHeaderView::Interactive);  // 二次值转换系数 - 可拖动
    m_tableView->horizontalHeader()->setSectionResizeMode(9, QHeaderView::Interactive);  // 标度因子 - 可拖动

    // 设置列宽 - 保证所有列的文字都能完整显示
    m_tableView->setColumnWidth(0, 70);   // 全局ID
    m_tableView->setColumnWidth(1, 110);   // 设备内通道号
    m_tableView->setColumnWidth(2, 200);   // 通道名称
    m_tableView->setColumnWidth(3, 80);    // 通道类型
    m_tableView->setColumnWidth(4, 50);    // 相别
    m_tableView->setColumnWidth(5, 130);   // Kafka Topic通道名称
    m_tableView->setColumnWidth(6, 130);   // Kafka Topic通道号
    m_tableView->setColumnWidth(7, 120);   // 一次值转换系数
    m_tableView->setColumnWidth(8, 120);   // 二次值转换系数
    m_tableView->setColumnWidth(9, 100);    // 标度因子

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

    connect(m_addButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onAddClicked);
    connect(m_editButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onEditClicked);
    connect(m_deleteButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onDeleteClicked);
    connect(m_exportButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onExportClicked);
    connect(m_importButton, &QPushButton::clicked, this, &VoltageModuleConfigWidget::onImportClicked);
    connect(m_tableView, &QTableView::doubleClicked, this, &VoltageModuleConfigWidget::onTableDoubleClicked);
    connect(m_tableView, &QTableView::customContextMenuRequested, this, &VoltageModuleConfigWidget::onContextMenuRequested);
    m_tableView->setContextMenuPolicy(Qt::CustomContextMenu);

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
        rowItems << new QStandardItem(QString::number(config.primaryConversionCoefficient, 'f', 7));
        rowItems << new QStandardItem(QString::number(config.conversionCoefficient, 'f', 7));
        rowItems << new QStandardItem(QString::number(config.scaleFactor, 'f', 8));

        m_model->appendRow(rowItems);
    }
}

void VoltageModuleConfigWidget::onAddClicked()
{
    showEditDialog();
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

void VoltageModuleConfigWidget::onTableDoubleClicked(const QModelIndex &index)
{
    onEditClicked();
}

void VoltageModuleConfigWidget::onContextMenuRequested(const QPoint &pos)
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

void VoltageModuleConfigWidget::showEditDialog(const VoltageModuleChannelConfig& config)
{
    QDialog dialog(this);
    dialog.setWindowTitle(config.id <= 0 ? "添加电压通道配置" : "编辑电压通道配置");
    dialog.setMinimumWidth(400);

    QFormLayout *formLayout = new QFormLayout(&dialog);

    QSpinBox *deviceChannelSpin = new QSpinBox(&dialog);
    deviceChannelSpin->setRange(0, 9999);
    deviceChannelSpin->setValue(config.deviceChannelNumber);
    deviceChannelSpin->setAttribute(Qt::WA_InputMethodEnabled, false);
    formLayout->addRow("设备内通道号:", deviceChannelSpin);

    QLineEdit *channelNameEdit = new QLineEdit(&dialog);
    channelNameEdit->setText(config.channelName);
    channelNameEdit->setPlaceholderText("例如: 1#线路A相电压");
    channelNameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    formLayout->addRow("通道名称:", channelNameEdit);

    QComboBox *phaseComboBox = new QComboBox(&dialog);
    phaseComboBox->addItems({"A", "B", "C", "N", "Uab", "Ubc", "Uca"});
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

    QDoubleSpinBox *primaryCoefficientSpin = new QDoubleSpinBox(&dialog);
    primaryCoefficientSpin->setRange(0.0000001, 999999.0);
    primaryCoefficientSpin->setDecimals(7);
    primaryCoefficientSpin->setSingleStep(0.0000001);
    primaryCoefficientSpin->setValue(config.primaryConversionCoefficient > 0 ? config.primaryConversionCoefficient : 1.0);
    primaryCoefficientSpin->setAttribute(Qt::WA_InputMethodEnabled, false);
    formLayout->addRow("一次值转换系数:", primaryCoefficientSpin);

    QDoubleSpinBox *coefficientSpin = new QDoubleSpinBox(&dialog);
    coefficientSpin->setRange(0.0000001, 999999.0);
    coefficientSpin->setDecimals(7);
    coefficientSpin->setSingleStep(0.0000001);
    coefficientSpin->setValue(config.conversionCoefficient > 0 ? config.conversionCoefficient : 0.0007782);
    coefficientSpin->setAttribute(Qt::WA_InputMethodEnabled, false);
    formLayout->addRow("二次值转换系数:", coefficientSpin);

    QDoubleSpinBox *scaleFactorSpin = new QDoubleSpinBox(&dialog);
    scaleFactorSpin->setRange(0.00000001, 999999.0);
    scaleFactorSpin->setDecimals(8);
    scaleFactorSpin->setSingleStep(0.00000001);
    scaleFactorSpin->setValue(config.scaleFactor > 0 ? config.scaleFactor : 1.0);
    scaleFactorSpin->setAttribute(Qt::WA_InputMethodEnabled, false);
    formLayout->addRow("标度因子:", scaleFactorSpin);

    dialog.setAttribute(Qt::WA_InputMethodEnabled, true);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    QPushButton *okButton = buttonBox->button(QDialogButtonBox::Ok);
    okButton->setText("保存");

    // 拦截"保存"按钮点击：先验证，验证失败则阻止对话框关闭（保留用户输入）
    // 先断开 buttonBox accepted 信号与 dialog accept 槽的默认关联
    disconnect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(okButton, &QPushButton::clicked, &dialog, [&]() {
        VoltageModuleChannelConfig tempConfig = config;
        tempConfig.deviceChannelNumber = deviceChannelSpin->value();
        tempConfig.channelName = channelNameEdit->text().trimmed();
        tempConfig.phase = phaseComboBox->currentText();
        tempConfig.kafkaTopicName = topicNameEdit->text().trimmed();
        tempConfig.kafkaChannelNumber = channelNumberSpin->value();
        tempConfig.conversionCoefficient = coefficientSpin->value();
        tempConfig.primaryConversionCoefficient = primaryCoefficientSpin->value();
        tempConfig.scaleFactor = scaleFactorSpin->value();

        if (validateConfig(tempConfig)) {
            dialog.setResult(QDialog::Accepted);
            dialog.accept();
        }
        // 验证失败：什么都不做，对话框保持打开，用户可修改后重试
    });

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
        newConfig.primaryConversionCoefficient = primaryCoefficientSpin->value();
        newConfig.scaleFactor = scaleFactorSpin->value();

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

    if (config.primaryConversionCoefficient <= 0) {
        QMessageBox::warning(this, "警告", "一次值转换系数必须大于0！");
        return false;
    }

    if (config.scaleFactor <= 0) {
        QMessageBox::warning(this, "警告", "标度因子必须大于0！");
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
    utf8Data.append("全局ID,设备内通道号,通道名称,相别,Kafka Topic名称,Kafka Topic通道号,二次值转换系数,一次值转换系数,标度因子\n");

    // 数据行
    QList<VoltageModuleChannelConfig> configs = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();
    for (const auto& config : configs) {
        QString line = QString("%1,%2,%3,%4,%5,%6,%7,%8,%9\n")
               .arg(config.id)
               .arg(config.deviceChannelNumber)
               .arg(escapeCSV(config.channelName))
               .arg(config.phase)
               .arg(escapeCSV(config.kafkaTopicName))
               .arg(config.kafkaChannelNumber)
               .arg(config.conversionCoefficient, 0, 'f', 7)
               .arg(config.primaryConversionCoefficient, 0, 'f', 7)
               .arg(config.scaleFactor, 0, 'f', 8);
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

    // 检查是否启用自动备份
    if (DatabaseManager::instance()->isAutoBackupEnabled()) {
        int versionId = DatabaseManager::instance()->createFullBackup(
            QString::fromUtf8("电压模块导入前备份"), false);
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

bool VoltageModuleConfigWidget::importFromCSV(const QString& filePath, QString& errorMsg)
{
    auto parseRow = [](const QStringList& fields, bool hasId, int lineNumber,
                       VoltageModuleChannelConfig& config, QString& error) -> bool {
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

        config.conversionCoefficient = fields[index++].trimmed().toDouble(&ok);
        if (!ok || config.conversionCoefficient <= 0) {
            error = QString::fromUtf8("第%1行：二次值转换系数格式不正确，应为正数。").arg(lineNumber);
            return false;
        }

        config.primaryConversionCoefficient = fields[index++].trimmed().toDouble(&ok);
        if (!ok || config.primaryConversionCoefficient <= 0) {
            error = QString::fromUtf8("第%1行：一次值转换系数格式不正确，应为正数。").arg(lineNumber);
            return false;
        }

        config.scaleFactor = fields[index++].trimmed().toDouble(&ok);
        if (!ok || config.scaleFactor <= 0) {
            error = QString::fromUtf8("第%1行：标度因子格式不正确，应为正数。").arg(lineNumber);
            return false;
        }

        if (config.channelName.isEmpty() || config.kafkaTopicName.isEmpty()) {
            error = QString::fromUtf8("第%1行：通道名称和Kafka Topic名称不能为空。").arg(lineNumber);
            return false;
        }
        if (!QStringList({"A", "B", "C", "N", "Uab", "Ubc", "Uca"}).contains(config.phase)) {
            error = QString::fromUtf8("第%1行：相别不正确，应为 A/B/C/N/Uab/Ubc/Uca 之一。").arg(lineNumber);
            return false;
        }

        config.channelType = QString::fromUtf8("电压");
        return true;
    };

    auto syncAfterImport = [](QString& warning) -> bool {
        if (!DatabaseManager::instance()->syncVoltageAnalogChannelsFromModuleConfig()) {
            warning = QString::fromUtf8("电压模拟量基础通道同步失败，请手动刷新电压模拟量配置。");
            return false;
        }
        if (!DatabaseManager::instance()->syncJudgmentConfigs("VoltageAnalogChannelConfigTable")) {
            warning = QString::fromUtf8("电压判据定义同步失败，请在电压模拟量配置中重新保存判据。");
            return false;
        }
        return true;
    };

    return KafkaModuleCsvImport::safeImport<VoltageModuleChannelConfig>(
        this,
        filePath,
        errorMsg,
        QString::fromUtf8("Kafka 电压模块通道配置"),
        "VoltageModuleChannelConfigTable",
        8,
        DatabaseManager::instance()->getAllVoltageModuleChannelConfigs(),
        parseRow,
        [](const VoltageModuleChannelConfig& config) { return DatabaseManager::instance()->saveVoltageModuleChannelConfig(config); },
        [](int id) { return DatabaseManager::instance()->deleteVoltageModuleChannelConfig(id); },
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
        if (fields.size() < 8) {
            errorMsg = QString("第%1行：字段数量不足，期望8个字段，实际%2个\n行内容：%3")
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
        config.primaryConversionCoefficient = fields[6].toDouble();
        config.scaleFactor = fields[7].toDouble();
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

        // 验证一次值转换系数
        fields[6].toDouble(&ok);
        if (!ok || fields[6].toDouble() <= 0) {
            errorMsg = QString("第%1行：一次值转换系数 '%2' 格式不正确，应为正数").arg(rowNum).arg(fields[6]);
            return false;
        }

        // 验证标度因子
        fields[7].toDouble(&ok);
        if (!ok || fields[7].toDouble() <= 0) {
            errorMsg = QString("第%1行：标度因子 '%2' 格式不正确，应为正数").arg(rowNum).arg(fields[7]);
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
