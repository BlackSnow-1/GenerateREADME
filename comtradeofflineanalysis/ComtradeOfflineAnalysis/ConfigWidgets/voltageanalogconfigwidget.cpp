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

    // 表格视图
    m_tableView = new QTableView(this);
    m_model = new QStandardItemModel(this);
   qDebug() << "Created table view and model";
    // 设置表头
    QStringList headers;
    headers << "通道号" << "通道名称"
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

    // 设置列宽
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->setColumnWidth(0, 60);   // 通道号
    m_tableView->setColumnWidth(1, 120);  // 通道名称
    m_tableView->setColumnWidth(2, 80);   // 高越限值
    m_tableView->setColumnWidth(3, 70);   // 高越限投入
    m_tableView->setColumnWidth(4, 80);   // 低越限值
    m_tableView->setColumnWidth(5, 70);   // 低越限投入
    m_tableView->setColumnWidth(6, 80);   // 突变量
    m_tableView->setColumnWidth(7, 70);   // 突变量投入
    m_tableView->setColumnWidth(8, 80);   // 2次谐波
    m_tableView->setColumnWidth(9, 70);   // 2次谐波投入
    m_tableView->setColumnWidth(10, 80);  // 3次谐波
    m_tableView->setColumnWidth(11, 70);  // 3次谐波投入
    m_tableView->setColumnWidth(12, 80);  // 5次谐波
    m_tableView->setColumnWidth(13, 70);  // 5次谐波投入
    m_tableView->setColumnWidth(14, 80);  // 7次谐波
    m_tableView->setColumnWidth(15, 70);  // 7次谐波投入

    // 设置自定义委托（可选，为了更好的编辑体验）
    // 这里我们使用默认委托，后面可以优化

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

    // 连接信号槽
    connect(m_saveButton, &QPushButton::clicked, this, &VoltageAnalogConfigWidget::onSaveClicked);
    connect(m_syncButton, &QPushButton::clicked, this, &VoltageAnalogConfigWidget::onSyncClicked);
    connect(m_resetButton, &QPushButton::clicked, this, &VoltageAnalogConfigWidget::onResetClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &VoltageAnalogConfigWidget::onRefreshClicked);
    connect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);

    // 添加到主布局
    mainLayout->addWidget(m_tableView);
    mainLayout->addWidget(buttonWidget);
     qDebug() << "VoltageAnalogConfigWidget UI setup completed";
}

void VoltageAnalogConfigWidget::loadChannelsFromModuleConfig()
{
    // 从Kafka电压模块配置同步通道到电压模拟量通道配置表
    DatabaseManager::instance()->syncVoltageAnalogChannelsFromModuleConfig();
}

void VoltageAnalogConfigWidget::loadConfigs()
{
    // 断开信号连接，避免在加载过程中触发验证
    disconnect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);

    m_model->removeRows(0, m_model->rowCount());
    m_configCache.clear();

    QList<VoltageAnalogChannelConfig> configs = DatabaseManager::instance()->getAllVoltageAnalogChannelConfigs();

    for (const auto& config : configs) {
        int row = m_model->rowCount();
        m_model->insertRow(row);

        qDebug() << "Loading config for channel" << config.channelId << config.channelName;

        // 通道号和通道名称（只读）
        QStandardItem *channelIdItem = new QStandardItem(QString::number(config.channelId));
        channelIdItem->setEditable(false);
        channelIdItem->setTextAlignment(Qt::AlignCenter);
        m_model->setItem(row, 0, channelIdItem);

        QStandardItem *channelNameItem = new QStandardItem(config.channelName);
        channelNameItem->setEditable(false);
        channelNameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        m_model->setItem(row, 1, channelNameItem);

        // 高越限值
        QStandardItem *highLimitValueItem = new QStandardItem(QString::number(config.highLimitValue, 'f', 2));
        highLimitValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 2, highLimitValueItem);

        // 高越限投入（使用复选框）
        QStandardItem *highLimitEnabledItem = new QStandardItem();
        highLimitEnabledItem->setCheckable(true);
        highLimitEnabledItem->setCheckState(config.highLimitEnabled ? Qt::Checked : Qt::Unchecked);
        highLimitEnabledItem->setTextAlignment(Qt::AlignCenter);
        highLimitEnabledItem->setEditable(true);
        m_model->setItem(row, 3, highLimitEnabledItem);

        // 低越限值
        QStandardItem *lowLimitValueItem = new QStandardItem(QString::number(config.lowLimitValue, 'f', 2));
        lowLimitValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 4, lowLimitValueItem);

        // 低越限投入
        QStandardItem *lowLimitEnabledItem = new QStandardItem();
        lowLimitEnabledItem->setCheckable(true);
        lowLimitEnabledItem->setCheckState(config.lowLimitEnabled ? Qt::Checked : Qt::Unchecked);
        lowLimitEnabledItem->setTextAlignment(Qt::AlignCenter);
        lowLimitEnabledItem->setEditable(true);
        m_model->setItem(row, 5, lowLimitEnabledItem);

        // 突变量
        QStandardItem *suddenChangeValueItem = new QStandardItem(QString::number(config.suddenChangeValue, 'f', 3));
        suddenChangeValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 6, suddenChangeValueItem);

        // 突变量投入
        QStandardItem *suddenChangeEnabledItem = new QStandardItem();
        suddenChangeEnabledItem->setCheckable(true);
        suddenChangeEnabledItem->setCheckState(config.suddenChangeEnabled ? Qt::Checked : Qt::Unchecked);
        suddenChangeEnabledItem->setTextAlignment(Qt::AlignCenter);
        suddenChangeEnabledItem->setEditable(true);
        m_model->setItem(row, 7, suddenChangeEnabledItem);

        // 2次谐波
        QStandardItem *harmonic2ndValueItem = new QStandardItem(QString::number(config.harmonic2ndValue, 'f', 3));
        harmonic2ndValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 8, harmonic2ndValueItem);

        // 2次谐波投入
        QStandardItem *harmonic2ndEnabledItem = new QStandardItem();
        harmonic2ndEnabledItem->setCheckable(true);
        harmonic2ndEnabledItem->setCheckState(config.harmonic2ndEnabled ? Qt::Checked : Qt::Unchecked);
        harmonic2ndEnabledItem->setTextAlignment(Qt::AlignCenter);
        harmonic2ndEnabledItem->setEditable(true);
        m_model->setItem(row, 9, harmonic2ndEnabledItem);

        // 3次谐波
        QStandardItem *harmonic3rdValueItem = new QStandardItem(QString::number(config.harmonic3rdValue, 'f', 3));
        harmonic3rdValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 10, harmonic3rdValueItem);

        // 3次谐波投入
        QStandardItem *harmonic3rdEnabledItem = new QStandardItem();
        harmonic3rdEnabledItem->setCheckable(true);
        harmonic3rdEnabledItem->setCheckState(config.harmonic3rdEnabled ? Qt::Checked : Qt::Unchecked);
        harmonic3rdEnabledItem->setTextAlignment(Qt::AlignCenter);
        harmonic3rdEnabledItem->setEditable(true);
        m_model->setItem(row, 11, harmonic3rdEnabledItem);

        // 5次谐波
        QStandardItem *harmonic5thValueItem = new QStandardItem(QString::number(config.harmonic5thValue, 'f', 3));
        harmonic5thValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 12, harmonic5thValueItem);

        // 5次谐波投入
        QStandardItem *harmonic5thEnabledItem = new QStandardItem();
        harmonic5thEnabledItem->setCheckable(true);
        harmonic5thEnabledItem->setCheckState(config.harmonic5thEnabled ? Qt::Checked : Qt::Unchecked);
        harmonic5thEnabledItem->setTextAlignment(Qt::AlignCenter);
        harmonic5thEnabledItem->setEditable(true);
        m_model->setItem(row, 13, harmonic5thEnabledItem);

        // 7次谐波
        QStandardItem *harmonic7thValueItem = new QStandardItem(QString::number(config.harmonic7thValue, 'f', 3));
        harmonic7thValueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_model->setItem(row, 14, harmonic7thValueItem);

        // 7次谐波投入
        QStandardItem *harmonic7thEnabledItem = new QStandardItem();
        harmonic7thEnabledItem->setCheckable(true);
        harmonic7thEnabledItem->setCheckState(config.harmonic7thEnabled ? Qt::Checked : Qt::Unchecked);
        harmonic7thEnabledItem->setTextAlignment(Qt::AlignCenter);
        harmonic7thEnabledItem->setEditable(true);
        m_model->setItem(row, 15, harmonic7thEnabledItem);

        // 缓存配置
        m_configCache[config.channelId] = config;
    }

    // 重新连接信号
    connect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);

    qDebug() << "Loaded" << m_model->rowCount() << "voltage analog channel configs";
}
void VoltageAnalogConfigWidget::onSaveClicked()
{
    // 保存所有修改过的配置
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
    } else {
        QMessageBox::warning(this, "警告", "部分配置保存失败，请检查数据格式！");
    }

    // 刷新数据
    loadConfigs();
}

void VoltageAnalogConfigWidget::onSyncClicked()
{
    int result = QMessageBox::question(this, "确认同步",
        "同步将从Kafka电压模块配置更新通道列表，是否继续？",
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
        // 重置所有配置为默认值
        for (int row = 0; row < m_model->rowCount(); ++row) {
            // 通道号和通道名称保持不变

            // 高越限值
            m_model->item(row, 2)->setText("120.00");

            // 高越限投入
            m_model->item(row, 3)->setCheckState(Qt::Checked);

            // 低越限值
            m_model->item(row, 4)->setText("80.00");

            // 低越限投入
            m_model->item(row, 5)->setCheckState(Qt::Checked);

            // 突变量
            m_model->item(row, 6)->setText("0.100");

            // 突变量投入
            m_model->item(row, 7)->setCheckState(Qt::Checked);

            // 2次谐波
            m_model->item(row, 8)->setText("0.100");

            // 2次谐波投入
            m_model->item(row, 9)->setCheckState(Qt::Unchecked);

            // 3次谐波
            m_model->item(row, 10)->setText("0.100");

            // 3次谐波投入
            m_model->item(row, 11)->setCheckState(Qt::Unchecked);

            // 5次谐波
            m_model->item(row, 12)->setText("0.100");

            // 5次谐波投入
            m_model->item(row, 13)->setCheckState(Qt::Unchecked);

            // 7次谐波
            m_model->item(row, 14)->setText("0.100");

            // 7次谐波投入
            m_model->item(row, 15)->setCheckState(Qt::Unchecked);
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
    if (!item) {
        return;
    }

    int row = item->row();
    int col = item->column();

    qDebug() << "Cell changed at row" << row << "col" << col;

    // 只对数值列进行验证
    QVector<int> valueColumns = {2, 4, 6, 8, 10, 12, 14};

    if (valueColumns.contains(col)) {
        if (!validateConfig(row)) {
            // 如果验证失败，恢复原来的值
            int channelId = -1;
            QStandardItem* channelIdItem = m_model->item(row, 0);

            if (channelIdItem && !channelIdItem->text().isEmpty()) {
                bool ok;
                channelId = channelIdItem->text().toInt(&ok);

                if (ok && m_configCache.contains(channelId)) {
                    VoltageAnalogChannelConfig config = m_configCache[channelId];

                    // 根据列恢复相应的值
                    switch (col) {
                        case 2: item->setText(QString::number(config.highLimitValue, 'f', 2)); break;
                        case 4: item->setText(QString::number(config.lowLimitValue, 'f', 2)); break;
                        case 6: item->setText(QString::number(config.suddenChangeValue, 'f', 3)); break;
                        case 8: item->setText(QString::number(config.harmonic2ndValue, 'f', 3)); break;
                        case 10: item->setText(QString::number(config.harmonic3rdValue, 'f', 3)); break;
                        case 12: item->setText(QString::number(config.harmonic5thValue, 'f', 3)); break;
                        case 14: item->setText(QString::number(config.harmonic7thValue, 'f', 3)); break;
                    }

                    // 暂时断开连接避免递归调用
                    disconnect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);
                    m_model->setItem(row, col, item);
                    connect(m_model, &QStandardItemModel::itemChanged, this, &VoltageAnalogConfigWidget::onCellChanged);
                }
            }
        }
    }
}
void VoltageAnalogConfigWidget::updateConfigFromRow(int row)
{
    int channelId = m_model->item(row, 0)->text().toInt();

    VoltageAnalogChannelConfig config;
    config.channelId = channelId;
    config.channelName = m_model->item(row, 1)->text();

    // 从缓存获取ID（如果存在）
    if (m_configCache.contains(channelId)) {
        config.id = m_configCache[channelId].id;
    }

    // 读取所有配置值
    config.highLimitValue = m_model->item(row, 2)->text().toDouble();
    config.highLimitEnabled = m_model->item(row, 3)->checkState() == Qt::Checked ? 1 : 0;
    config.lowLimitValue = m_model->item(row, 4)->text().toDouble();
    config.lowLimitEnabled = m_model->item(row, 5)->checkState() == Qt::Checked ? 1 : 0;
    config.suddenChangeValue = m_model->item(row, 6)->text().toDouble();
    config.suddenChangeEnabled = m_model->item(row, 7)->checkState() == Qt::Checked ? 1 : 0;
    config.harmonic2ndValue = m_model->item(row, 8)->text().toDouble();
    config.harmonic2ndEnabled = m_model->item(row, 9)->checkState() == Qt::Checked ? 1 : 0;
    config.harmonic3rdValue = m_model->item(row, 10)->text().toDouble();
    config.harmonic3rdEnabled = m_model->item(row, 11)->checkState() == Qt::Checked ? 1 : 0;
    config.harmonic5thValue = m_model->item(row, 12)->text().toDouble();
    config.harmonic5thEnabled = m_model->item(row, 13)->checkState() == Qt::Checked ? 1 : 0;
    config.harmonic7thValue = m_model->item(row, 14)->text().toDouble();
    config.harmonic7thEnabled = m_model->item(row, 15)->checkState() == Qt::Checked ? 1 : 0;

    // 更新缓存
    m_configCache[channelId] = config;
}

bool VoltageAnalogConfigWidget::validateConfig(int row)
{
    if (row < 0 || row >= m_model->rowCount()) {
        return false;
    }

    // 检查数值列是否为有效数字
    QVector<int> valueColumns = {2, 4, 6, 8, 10, 12, 14};

    for (int col : valueColumns) {
        QStandardItem* item = m_model->item(row, col);
        if (!item) {
            qDebug() << "Error: Item at row" << row << "col" << col << "is null!";
            continue;  // 跳过这个列的验证
        }

        QString value = item->text();
        bool ok;
        double num = value.toDouble(&ok);

        // 如果是空值，跳过验证（允许用户清除）
        if (value.isEmpty()) {
            continue;
        }

        if (!ok || num < 0) {
            qDebug() << "Invalid value at row" << row << "col" << col << ":" << value;
            return false;
        }
    }

    // 检查高越限值是否大于低越限值
    QStandardItem* highItem = m_model->item(row, 2);
    QStandardItem* lowItem = m_model->item(row, 4);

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
