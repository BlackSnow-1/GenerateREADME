#include "voltageanalogconfigwidget.h"
#include <QDebug>
#include <QTimer>

VoltageAnalogConfigWidget::VoltageAnalogConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    QTimer::singleShot(100, this, [this]() {
        loadChannelsFromModuleConfig();
        loadConfigs();
    });
}

void VoltageAnalogConfigWidget::setupUI()
{
    qDebug() << "Setting up VoltageAnalogConfigWidget UI...";
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    m_tableView = new QTableView(this);
    m_model = new QStandardItemModel(this);
    qDebug() << "Created table view and model";

    // 表头：增加“相别”列
    QStringList headers;
    headers << "全局ID" << "设备内通道号" << "通道名称" << "相别"
            << "高越限值(V)" << "高越限投入"
            << "低越限值(V)" << "低越限投入"
            << "突变量(V)" << "突变量投入"
            << "2次谐波(%)" << "2次谐波投入"
            << "3次谐波(%)" << "3次谐波投入"
            << "5次谐波(%)" << "5次谐波投入"
            << "7次谐波(%)" << "7次谐波投入";
    m_model->setHorizontalHeaderLabels(headers);

    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);

    // 表头样式 - 文字加粗
    m_tableView->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );

    // 列宽调整 - 优化列宽使所有表头文字完整显示
    // 注意：移除setStretchLastSection，使用Interactive模式精确控制每列宽度
    m_tableView->horizontalHeader()->setStretchLastSection(false);
    
    // 全局ID - 60
    m_tableView->setColumnWidth(0, 60);
    // 设备内通道号 - 100
    m_tableView->setColumnWidth(1, 100);
    // 通道名称 - 120
    m_tableView->setColumnWidth(2, 240);
    // 相别 - 50
    m_tableView->setColumnWidth(3, 50);
    // 高越限值(V) - 85
    m_tableView->setColumnWidth(4, 85);
    // 高越限投入 - 85
    m_tableView->setColumnWidth(5, 85);
    // 低越限值(V) - 85
    m_tableView->setColumnWidth(6, 85);
    // 低越限投入 - 85
    m_tableView->setColumnWidth(7, 85);
    // 突变量(V) - 80
    m_tableView->setColumnWidth(8, 80);
    // 突变量投入 - 85
    m_tableView->setColumnWidth(9, 85);
    // 2次谐波(%) - 85
    m_tableView->setColumnWidth(10, 85);
    // 2次谐波投入 - 90
    m_tableView->setColumnWidth(11, 90);
    // 3次谐波(%) - 85
    m_tableView->setColumnWidth(12, 85);
    // 3次谐波投入 - 90
    m_tableView->setColumnWidth(13, 90);
    // 5次谐波(%) - 85
    m_tableView->setColumnWidth(14, 85);
    // 5次谐波投入 - 90
    m_tableView->setColumnWidth(15, 90);
    // 7次谐波(%) - 85
    m_tableView->setColumnWidth(16, 85);
    // 7次谐波投入 - 90
    m_tableView->setColumnWidth(17, 90);

    // 按钮组
    QWidget *buttonWidget = new QWidget(this);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 10, 0, 0);

    m_syncButton = new QPushButton("同步通道", this);
    m_syncButton->setToolTip("从Kafka电压模块配置同步通道列表");
    m_refreshButton = new QPushButton("刷新", this);
    m_resetButton = new QPushButton("重置", this);
    m_saveButton = new QPushButton("保存", this);

    buttonLayout->addWidget(m_syncButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_refreshButton);
    buttonLayout->addWidget(m_resetButton);
    buttonLayout->addWidget(m_saveButton);

    connect(m_saveButton, &QPushButton::clicked, this, &VoltageAnalogConfigWidget::onSaveClicked);
    connect(m_syncButton, &QPushButton::clicked, this, &VoltageAnalogConfigWidget::onSyncClicked);
    connect(m_resetButton, &QPushButton::clicked, this, &VoltageAnalogConfigWidget::onResetClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &VoltageAnalogConfigWidget::onRefreshClicked);
    connect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);

    mainLayout->addWidget(m_tableView);
    mainLayout->addWidget(buttonWidget);
    qDebug() << "VoltageAnalogConfigWidget UI setup completed";
}

int VoltageAnalogConfigWidget::getDeviceChannelNumber(int channelId)
{
    if (m_deviceChannelNumberCache.contains(channelId)) {
        return m_deviceChannelNumberCache[channelId];
    }

    VoltageModuleChannelConfig moduleConfig = DatabaseManager::instance()->loadVoltageModuleChannelConfig(channelId);
    int deviceNumber = moduleConfig.deviceChannelNumber;
    m_deviceChannelNumberCache[channelId] = deviceNumber;
    return deviceNumber;
}

void VoltageAnalogConfigWidget::loadChannelsFromModuleConfig()
{
    DatabaseManager::instance()->syncVoltageAnalogChannelsFromModuleConfig();
}

void VoltageAnalogConfigWidget::loadConfigs()
{
    disconnect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);

    m_model->removeRows(0, m_model->rowCount());
    m_configCache.clear();
    m_deviceChannelNumberCache.clear();

    QList<VoltageAnalogChannelConfig> configs = DatabaseManager::instance()->getAllVoltageAnalogChannelConfigs();

    for (const auto& config : configs) {
        int row = m_model->rowCount();
        m_model->insertRow(row);

        // 全局ID
        QStandardItem *channelIdItem = new QStandardItem(QString::number(config.channelId));
        channelIdItem->setEditable(false);
        channelIdItem->setTextAlignment(Qt::AlignCenter);
        m_model->setItem(row, 0, channelIdItem);

        // 设备内通道号
        int deviceNumber = getDeviceChannelNumber(config.channelId);
        QStandardItem *deviceNumberItem = new QStandardItem(QString::number(deviceNumber));
        deviceNumberItem->setEditable(false);
        deviceNumberItem->setTextAlignment(Qt::AlignCenter);
        m_model->setItem(row, 1, deviceNumberItem);

        // 通道名称（只读）
        QStandardItem *channelNameItem = new QStandardItem(config.channelName);
        channelNameItem->setEditable(false);
        channelNameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        m_model->setItem(row, 2, channelNameItem);

        // 相别（只读）
        QStandardItem *phaseItem = new QStandardItem(config.phase);
        phaseItem->setEditable(false);
        phaseItem->setTextAlignment(Qt::AlignCenter);
        m_model->setItem(row, 3, phaseItem);

        // 高越限值
        QStandardItem *highLimitValueItem = new QStandardItem(QString::number(config.highLimitValue, 'f', 2));
        highLimitValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 4, highLimitValueItem);

        // 高越限投入
        QStandardItem *highLimitEnabledItem = new QStandardItem();
        highLimitEnabledItem->setCheckable(true);
        highLimitEnabledItem->setCheckState(config.highLimitEnabled ? Qt::Checked : Qt::Unchecked);
        highLimitEnabledItem->setTextAlignment(Qt::AlignCenter);
        highLimitEnabledItem->setEditable(true);
        m_model->setItem(row, 5, highLimitEnabledItem);

        // 低越限值
        QStandardItem *lowLimitValueItem = new QStandardItem(QString::number(config.lowLimitValue, 'f', 2));
        lowLimitValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 6, lowLimitValueItem);

        // 低越限投入
        QStandardItem *lowLimitEnabledItem = new QStandardItem();
        lowLimitEnabledItem->setCheckable(true);
        lowLimitEnabledItem->setCheckState(config.lowLimitEnabled ? Qt::Checked : Qt::Unchecked);
        lowLimitEnabledItem->setTextAlignment(Qt::AlignCenter);
        lowLimitEnabledItem->setEditable(true);
        m_model->setItem(row, 7, lowLimitEnabledItem);

        // 突变量
        QStandardItem *suddenChangeValueItem = new QStandardItem(QString::number(config.suddenChangeValue, 'f', 3));
        suddenChangeValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 8, suddenChangeValueItem);

        // 突变量投入
        QStandardItem *suddenChangeEnabledItem = new QStandardItem();
        suddenChangeEnabledItem->setCheckable(true);
        suddenChangeEnabledItem->setCheckState(config.suddenChangeEnabled ? Qt::Checked : Qt::Unchecked);
        suddenChangeEnabledItem->setTextAlignment(Qt::AlignCenter);
        suddenChangeEnabledItem->setEditable(true);
        m_model->setItem(row, 9, suddenChangeEnabledItem);

        // 2次谐波
        QStandardItem *harmonic2ndValueItem = new QStandardItem(QString::number(config.harmonic2ndValue, 'f', 3));
        harmonic2ndValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 10, harmonic2ndValueItem);

        // 2次谐波投入
        QStandardItem *harmonic2ndEnabledItem = new QStandardItem();
        harmonic2ndEnabledItem->setCheckable(true);
        harmonic2ndEnabledItem->setCheckState(config.harmonic2ndEnabled ? Qt::Checked : Qt::Unchecked);
        harmonic2ndEnabledItem->setTextAlignment(Qt::AlignCenter);
        harmonic2ndEnabledItem->setEditable(true);
        m_model->setItem(row, 11, harmonic2ndEnabledItem);

        // 3次谐波
        QStandardItem *harmonic3rdValueItem = new QStandardItem(QString::number(config.harmonic3rdValue, 'f', 3));
        harmonic3rdValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 12, harmonic3rdValueItem);

        // 3次谐波投入
        QStandardItem *harmonic3rdEnabledItem = new QStandardItem();
        harmonic3rdEnabledItem->setCheckable(true);
        harmonic3rdEnabledItem->setCheckState(config.harmonic3rdEnabled ? Qt::Checked : Qt::Unchecked);
        harmonic3rdEnabledItem->setTextAlignment(Qt::AlignCenter);
        harmonic3rdEnabledItem->setEditable(true);
        m_model->setItem(row, 13, harmonic3rdEnabledItem);

        // 5次谐波
        QStandardItem *harmonic5thValueItem = new QStandardItem(QString::number(config.harmonic5thValue, 'f', 3));
        harmonic5thValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 14, harmonic5thValueItem);

        // 5次谐波投入
        QStandardItem *harmonic5thEnabledItem = new QStandardItem();
        harmonic5thEnabledItem->setCheckable(true);
        harmonic5thEnabledItem->setCheckState(config.harmonic5thEnabled ? Qt::Checked : Qt::Unchecked);
        harmonic5thEnabledItem->setTextAlignment(Qt::AlignCenter);
        harmonic5thEnabledItem->setEditable(true);
        m_model->setItem(row, 15, harmonic5thEnabledItem);

        // 7次谐波
        QStandardItem *harmonic7thValueItem = new QStandardItem(QString::number(config.harmonic7thValue, 'f', 3));
        harmonic7thValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 16, harmonic7thValueItem);

        // 7次谐波投入
        QStandardItem *harmonic7thEnabledItem = new QStandardItem();
        harmonic7thEnabledItem->setCheckable(true);
        harmonic7thEnabledItem->setCheckState(config.harmonic7thEnabled ? Qt::Checked : Qt::Unchecked);
        harmonic7thEnabledItem->setTextAlignment(Qt::AlignCenter);
        harmonic7thEnabledItem->setEditable(true);
        m_model->setItem(row, 17, harmonic7thEnabledItem);

        m_configCache[config.channelId] = config;
    }

    connect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);

    qDebug() << "Loaded" << m_model->rowCount() << "voltage analog channel configs";
}

void VoltageAnalogConfigWidget::onSaveClicked()
{
    bool allSuccess = true;
    int savedCount = 0;

    for (int row = 0; row < m_model->rowCount(); ++row) {
        if (validateConfig(row)) {
            updateConfigFromRow(row);
            VoltageAnalogChannelConfig config = m_configCache[m_model->item(row, 0)->text().toInt()];
            if (DatabaseManager::instance()->saveVoltageAnalogChannelConfig(config)) {
                savedCount++;
            } else {
                allSuccess = false;
                qDebug() << "Failed to save config for channel:" << config.channelId;
            }
        } else {
            allSuccess = false;
        }
    }

    if (allSuccess) {
        if (savedCount > 0) {
            QMessageBox::information(this, "提示", QString("成功保存 %1 个通道配置！").arg(savedCount));
        } else {
            QMessageBox::information(this, "提示", "没有需要保存的修改。");
        }
        // 同步到判据表
        if (!DatabaseManager::instance()->syncJudgmentConfigs("VoltageAnalogChannelConfigTable")) {
            qDebug() << "Failed to sync judgment configs for voltage analog";
        }
    } else {
        QMessageBox::warning(this, "警告", "部分配置保存失败，请检查数据格式！");
    }

    loadConfigs();
}

void VoltageAnalogConfigWidget::onSyncClicked()
{
    int result = QMessageBox::question(this, "确认同步",
        "同步将从Kafka电压模块配置更新通道列表和相别，是否继续？",
        QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        if (DatabaseManager::instance()->syncVoltageAnalogChannelsFromModuleConfig()) {
            QMessageBox::information(this, "提示", "通道同步成功！");
            loadConfigs();
        } else {
            QMessageBox::warning(this, "警告", "通道同步失败！");
        }
    }
}

void VoltageAnalogConfigWidget::onResetClicked()
{
    int result = QMessageBox::question(this, "确认重置",
        "确定要重置所有值为默认值吗？",
        QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        for (int row = 0; row < m_model->rowCount(); ++row) {
            m_model->item(row, 4)->setText("120.00");   // 高越限值
            m_model->item(row, 5)->setCheckState(Qt::Checked);
            m_model->item(row, 6)->setText("80.00");
            m_model->item(row, 7)->setCheckState(Qt::Checked);
            m_model->item(row, 8)->setText("0.100");
            m_model->item(row, 9)->setCheckState(Qt::Checked);
            m_model->item(row, 10)->setText("0.100");
            m_model->item(row, 11)->setCheckState(Qt::Unchecked);
            m_model->item(row, 12)->setText("0.100");
            m_model->item(row, 13)->setCheckState(Qt::Unchecked);
            m_model->item(row, 14)->setText("0.100");
            m_model->item(row, 15)->setCheckState(Qt::Unchecked);
            m_model->item(row, 16)->setText("0.100");
            m_model->item(row, 17)->setCheckState(Qt::Unchecked);
        }
        QMessageBox::information(this, "提示", "已重置所有值为默认值！");
    }
}

void VoltageAnalogConfigWidget::onRefreshClicked()
{
    loadConfigs();
    QMessageBox::information(this, "提示", "数据已刷新！");
}

void VoltageAnalogConfigWidget::onCellChanged(QStandardItem *item)
{
    if (!item) return;
    int row = item->row();
    int col = item->column();

    QVector<int> valueColumns = {4, 6, 8, 10, 12, 14, 16}; // 更新后的数值列索引
    if (valueColumns.contains(col)) {
        if (!validateConfig(row)) {
            int channelId = m_model->item(row, 0)->text().toInt();
            if (m_configCache.contains(channelId)) {
                VoltageAnalogChannelConfig config = m_configCache[channelId];
                switch (col) {
                    case 4: item->setText(QString::number(config.highLimitValue, 'f', 2)); break;
                    case 6: item->setText(QString::number(config.lowLimitValue, 'f', 2)); break;
                    case 8: item->setText(QString::number(config.suddenChangeValue, 'f', 3)); break;
                    case 10: item->setText(QString::number(config.harmonic2ndValue, 'f', 3)); break;
                    case 12: item->setText(QString::number(config.harmonic3rdValue, 'f', 3)); break;
                    case 14: item->setText(QString::number(config.harmonic5thValue, 'f', 3)); break;
                    case 16: item->setText(QString::number(config.harmonic7thValue, 'f', 3)); break;
                }
                disconnect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);
                m_model->setItem(row, col, item);
                connect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);
            }
        }
    }
}

void VoltageAnalogConfigWidget::updateConfigFromRow(int row)
{
    int channelId = m_model->item(row, 0)->text().toInt();

    VoltageAnalogChannelConfig config;
    config.channelId = channelId;
    config.channelName = m_model->item(row, 2)->text();
    config.phase = m_model->item(row, 3)->text(); // 相别只读，但为了缓存完整性读取（实际不会修改）
    if (m_configCache.contains(channelId)) {
        config.id = m_configCache[channelId].id;
    }

    config.highLimitValue = m_model->item(row, 4)->text().toDouble();
    config.highLimitEnabled = m_model->item(row, 5)->checkState() == Qt::Checked ? 1 : 0;
    config.lowLimitValue = m_model->item(row, 6)->text().toDouble();
    config.lowLimitEnabled = m_model->item(row, 7)->checkState() == Qt::Checked ? 1 : 0;
    config.suddenChangeValue = m_model->item(row, 8)->text().toDouble();
    config.suddenChangeEnabled = m_model->item(row, 9)->checkState() == Qt::Checked ? 1 : 0;
    config.harmonic2ndValue = m_model->item(row, 10)->text().toDouble();
    config.harmonic2ndEnabled = m_model->item(row, 11)->checkState() == Qt::Checked ? 1 : 0;
    config.harmonic3rdValue = m_model->item(row, 12)->text().toDouble();
    config.harmonic3rdEnabled = m_model->item(row, 13)->checkState() == Qt::Checked ? 1 : 0;
    config.harmonic5thValue = m_model->item(row, 14)->text().toDouble();
    config.harmonic5thEnabled = m_model->item(row, 15)->checkState() == Qt::Checked ? 1 : 0;
    config.harmonic7thValue = m_model->item(row, 16)->text().toDouble();
    config.harmonic7thEnabled = m_model->item(row, 17)->checkState() == Qt::Checked ? 1 : 0;

    m_configCache[channelId] = config;
}

bool VoltageAnalogConfigWidget::validateConfig(int row)
{
    if (row < 0 || row >= m_model->rowCount()) return false;

    QVector<int> valueColumns = {4, 6, 8, 10, 12, 14, 16}; // 更新后的数值列索引
    for (int col : valueColumns) {
        QStandardItem* item = m_model->item(row, col);
        if (!item) continue;
        QString value = item->text();
        if (value.isEmpty()) continue;
        bool ok;
        double num = value.toDouble(&ok);
        if (!ok || num < 0) {
            qDebug() << "Invalid value at row" << row << "col" << col << ":" << value;
            return false;
        }
    }

    QStandardItem* highItem = m_model->item(row, 4);
    QStandardItem* lowItem = m_model->item(row, 6);
    if (highItem && lowItem && !highItem->text().isEmpty() && !lowItem->text().isEmpty()) {
        bool ok1, ok2;
        double highLimit = highItem->text().toDouble(&ok1);
        double lowLimit = lowItem->text().toDouble(&ok2);
        if (ok1 && ok2 && highLimit <= lowLimit) {
            qDebug() << "High limit must be greater than low limit at row" << row;
            return false;
        }
    }

    return true;
}
