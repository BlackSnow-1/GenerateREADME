// ==================== currentmoduleconfigwidget.cpp ====================
#include "currentmoduleconfigwidget.h"
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QDebug>

CurrentModuleConfigWidget::CurrentModuleConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadConfigs();
}

void CurrentModuleConfigWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // 表格视图
    m_tableView = new QTableView(this);
    m_model = new QStandardItemModel(this);

    // 设置表头 - 【修改】增加“设备内通道号”列
    QStringList headers;
    headers << "全局ID" << "设备内通道号" << "通道名称" << "通道类型" << "相别"
            << "Kafka Topic通道名称" << "Kafka Topic通道号" << "二次值转换系数";
    m_model->setHorizontalHeaderLabels(headers);

    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // 设置列宽
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->setColumnWidth(0, 70);   // 全局ID
    m_tableView->setColumnWidth(1, 100);  // 设备内通道号
    m_tableView->setColumnWidth(2, 150);  // 通道名称
    m_tableView->setColumnWidth(3, 80);   // 通道类型
    m_tableView->setColumnWidth(4, 60);   // 相别
    m_tableView->setColumnWidth(5, 150);  // Topic名称
    m_tableView->setColumnWidth(6, 120);  // Topic通道号
    m_tableView->setColumnWidth(7, 120);  // 转换系数

    // 按钮组
    QWidget *buttonWidget = new QWidget(this);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 0, 0, 0);

    m_addButton = new QPushButton("添加", this);
    m_editButton = new QPushButton("编辑", this);
    m_deleteButton = new QPushButton("删除", this);
    m_refreshButton = new QPushButton("刷新", this);

    buttonLayout->addStretch();
    buttonLayout->addWidget(m_addButton);
    buttonLayout->addWidget(m_editButton);
    buttonLayout->addWidget(m_deleteButton);
    buttonLayout->addWidget(m_refreshButton);

    // 连接信号槽
    connect(m_addButton, &QPushButton::clicked, this, &CurrentModuleConfigWidget::onAddClicked);
    connect(m_editButton, &QPushButton::clicked, this, &CurrentModuleConfigWidget::onEditClicked);
    connect(m_deleteButton, &QPushButton::clicked, this, &CurrentModuleConfigWidget::onDeleteClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &CurrentModuleConfigWidget::onRefreshClicked);
    connect(m_tableView, &QTableView::doubleClicked, this, &CurrentModuleConfigWidget::onTableDoubleClicked);

    // 添加到主布局
    mainLayout->addWidget(m_tableView);
    mainLayout->addWidget(buttonWidget);
}

void CurrentModuleConfigWidget::loadConfigs()
{
    m_model->removeRows(0, m_model->rowCount());

    QList<CurrentModuleChannelConfig> configs = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();

    for (const auto& config : configs) {
        QList<QStandardItem*> rowItems;

        rowItems << new QStandardItem(QString::number(config.id));
        rowItems << new QStandardItem(QString::number(config.deviceChannelNumber));  // 新增列
        rowItems << new QStandardItem(config.channelName);
        rowItems << new QStandardItem(config.channelType);
        rowItems << new QStandardItem(config.phase);
        rowItems << new QStandardItem(config.kafkaTopicName);
        rowItems << new QStandardItem(QString::number(config.kafkaChannelNumber));
        rowItems << new QStandardItem(QString::number(config.conversionCoefficient, 'f', 7));

        m_model->appendRow(rowItems);
    }
}

void CurrentModuleConfigWidget::onAddClicked()
{
    showEditDialog();
}

void CurrentModuleConfigWidget::onEditClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::warning(this, "警告", "请选择要编辑的记录！");
        return;
    }

    int row = selected.first().row();
    int id = m_model->item(row, 0)->text().toInt();

    CurrentModuleChannelConfig config = DatabaseManager::instance()->loadCurrentModuleChannelConfig(id);
    showEditDialog(config);
}

void CurrentModuleConfigWidget::onDeleteClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::warning(this, "警告", "请选择要删除的记录！");
        return;
    }

    int row = selected.first().row();
    int id = m_model->item(row, 0)->text().toInt();
    QString channelName = m_model->item(row, 2)->text();  // 通道名称在第2列（索引2）

    int result = QMessageBox::question(this, "确认删除",
        QString("确定要删除通道 '%1' 吗？").arg(channelName),
        QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        if (DatabaseManager::instance()->deleteCurrentModuleChannelConfig(id)) {
            QMessageBox::information(this, "提示", "删除成功！");
            loadConfigs();
        } else {
            QMessageBox::warning(this, "警告", "删除失败！");
        }
    }
}

void CurrentModuleConfigWidget::onRefreshClicked()
{
    loadConfigs();
}

void CurrentModuleConfigWidget::onTableDoubleClicked(const QModelIndex &index)
{
    onEditClicked();
}

void CurrentModuleConfigWidget::showEditDialog(const CurrentModuleChannelConfig& config)
{
    qDebug() << "Editing config with id:" << config.id;
    QDialog dialog(this);
    dialog.setWindowTitle(config.id <= 0 ? "添加电流通道配置" : "编辑电流通道配置");
    dialog.setMinimumWidth(400);

    QFormLayout *formLayout = new QFormLayout(&dialog);

    // 设备内通道号输入框（新增）
    QSpinBox *deviceChannelSpin = new QSpinBox(&dialog);
    deviceChannelSpin->setRange(0, 9999);
    deviceChannelSpin->setValue(config.deviceChannelNumber);
    formLayout->addRow("设备内通道号:", deviceChannelSpin);

    QLineEdit *channelNameEdit = new QLineEdit(&dialog);
    channelNameEdit->setText(config.channelName);
    channelNameEdit->setPlaceholderText("例如: 1#线路A相电流");
    formLayout->addRow("通道名称:", channelNameEdit);

    QComboBox *phaseComboBox = new QComboBox(&dialog);
    phaseComboBox->addItems({"A", "B", "C", "N"});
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
        CurrentModuleChannelConfig newConfig = config;
        newConfig.deviceChannelNumber = deviceChannelSpin->value();   // 新增
        newConfig.channelName = channelNameEdit->text().trimmed();
        newConfig.phase = phaseComboBox->currentText();
        newConfig.kafkaTopicName = topicNameEdit->text().trimmed();
        newConfig.kafkaChannelNumber = channelNumberSpin->value();
        newConfig.conversionCoefficient = coefficientSpin->value();

        if (!validateConfig(newConfig)) {
            return;
        }

        if (DatabaseManager::instance()->saveCurrentModuleChannelConfig(newConfig)) {
            QMessageBox::information(this, "提示",
                config.id <= 0 ? "添加成功！" : "修改成功！");
            loadConfigs();
        } else {
            QMessageBox::warning(this, "警告", "保存失败！可能存在重复的配置。");
        }
    }
}

bool CurrentModuleConfigWidget::validateConfig(const CurrentModuleChannelConfig& config)
{
    // 设备内通道号没有特别限制，0 也是合法的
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
