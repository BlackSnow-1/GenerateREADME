#include "digitalchannelconfigwidget.h"
#include <QTimer>
#include <QDebug>
#include <QApplication>

ComboBoxDelegate::ComboBoxDelegate(QObject *parent)
    : QItemDelegate(parent)
{
}

QWidget *ComboBoxDelegate::createEditor(QWidget *parent,
                                         const QStyleOptionViewItem &option,
                                         const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);

    QComboBox *comboBox = new QComboBox(parent);
    comboBox->addItem("0变1触发", 1);
    comboBox->addItem("1变0触发", 2);
    comboBox->addItem("变化触发", 3);
    comboBox->setEditable(false);

    return comboBox;
}

void ComboBoxDelegate::setEditorData(QWidget *editor,
                                     const QModelIndex &index) const
{
    QComboBox *comboBox = qobject_cast<QComboBox*>(editor);
    if (!comboBox) return;

    QString value = index.model()->data(index, Qt::EditRole).toString();

    int idx = -1;
    if (value == "0变1触发") idx = 0;
    else if (value == "1变0触发") idx = 1;
    else if (value == "变化触发") idx = 2;

    if (idx >= 0) {
        comboBox->setCurrentIndex(idx);
    }
}

void ComboBoxDelegate::setModelData(QWidget *editor,
                                    QAbstractItemModel *model,
                                    const QModelIndex &index) const
{
    QComboBox *comboBox = qobject_cast<QComboBox*>(editor);
    if (!comboBox) return;

    QString text = comboBox->currentText();
    model->setData(index, text, Qt::EditRole);
}

void ComboBoxDelegate::updateEditorGeometry(QWidget *editor,
                                            const QStyleOptionViewItem &option,
                                            const QModelIndex &index) const
{
    Q_UNUSED(index);
    editor->setGeometry(option.rect);
}

// DigitalChannelConfigWidget 实现
DigitalChannelConfigWidget::DigitalChannelConfigWidget(QWidget *parent)
    : QWidget(parent)
{
    m_triggerOptions << "0变1触发" << "1变0触发" << "变化触发";
    setupUI();
    QTimer::singleShot(100, this, [this]() {
        loadChannelsFromModuleConfig();
        loadConfigs();
    });
}

void DigitalChannelConfigWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    m_tableView = new QTableView(this);
    m_model = new QStandardItemModel(this);

    // 表头增加“设备内通道号”列
    QStringList headers;
    headers << "全局ID" << "设备内通道号" << "通道名称"
            << "是否投入此判据" << "触发方式";
    m_model->setHorizontalHeaderLabels(headers);

    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);

    // 表头样式 - 文字加粗
    m_tableView->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );

    // 列宽调整 - 移除stretchLastSection防止最后一列自动拉伸
    m_tableView->horizontalHeader()->setStretchLastSection(false);
    m_tableView->setColumnWidth(0, 60);   // 全局ID
    m_tableView->setColumnWidth(1, 100);  // 设备内通道号
    m_tableView->setColumnWidth(2, 240);  // 通道名称
    m_tableView->setColumnWidth(3, 100);  // 是否投入
    m_tableView->setColumnWidth(4, 100);  // 触发方式

    m_comboBoxDelegate = new ComboBoxDelegate(this);
    m_tableView->setItemDelegateForColumn(4, m_comboBoxDelegate);

    QWidget *buttonWidget = new QWidget(this);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 10, 0, 0);

    m_syncButton = new QPushButton("同步通道", this);
    m_syncButton->setToolTip("从Kafka开关量模块配置同步通道列表");
    m_refreshButton = new QPushButton("刷新", this);
    m_resetButton = new QPushButton("重置", this);
    m_saveButton = new QPushButton("保存", this);

    buttonLayout->addWidget(m_syncButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_refreshButton);
    buttonLayout->addWidget(m_resetButton);
    buttonLayout->addWidget(m_saveButton);

    connect(m_saveButton, &QPushButton::clicked, this, &DigitalChannelConfigWidget::onSaveClicked);
    connect(m_syncButton, &QPushButton::clicked, this, &DigitalChannelConfigWidget::onSyncClicked);
    connect(m_resetButton, &QPushButton::clicked, this, &DigitalChannelConfigWidget::onResetClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &DigitalChannelConfigWidget::onRefreshClicked);
    connect(m_model, &QStandardItemModel::itemChanged, this, &DigitalChannelConfigWidget::onCellChanged);

    mainLayout->addWidget(m_tableView);
    mainLayout->addWidget(buttonWidget);
}

int DigitalChannelConfigWidget::getDeviceChannelNumber(int channelId)
{
    if (m_deviceChannelNumberCache.contains(channelId)) {
        return m_deviceChannelNumberCache[channelId];
    }

    DigitalModuleChannelConfig moduleConfig = DatabaseManager::instance()->loadDigitalModuleChannelConfig(channelId);
    int deviceNumber = moduleConfig.deviceChannelNumber;
    m_deviceChannelNumberCache[channelId] = deviceNumber;
    return deviceNumber;
}

void DigitalChannelConfigWidget::loadChannelsFromModuleConfig()
{
    DatabaseManager::instance()->syncDigitalChannelsFromModuleConfig();
}

void DigitalChannelConfigWidget::loadConfigs()
{
    disconnect(m_model, &QStandardItemModel::itemChanged, this, &DigitalChannelConfigWidget::onCellChanged);

    m_model->removeRows(0, m_model->rowCount());
    m_configCache.clear();
    m_deviceChannelNumberCache.clear();

    QList<DigitalChannelConfig> configs = DatabaseManager::instance()->getAllDigitalChannelConfigs();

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

        // 通道名称
        QStandardItem *channelNameItem = new QStandardItem(config.channelName);
        channelNameItem->setEditable(false);
        channelNameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        m_model->setItem(row, 2, channelNameItem);

        // 是否投入
        QStandardItem *enabledItem = new QStandardItem();
        enabledItem->setCheckable(true);
        enabledItem->setCheckState(config.enabled ? Qt::Checked : Qt::Unchecked);
        enabledItem->setTextAlignment(Qt::AlignCenter);
        enabledItem->setEditable(true);
        m_model->setItem(row, 3, enabledItem);

        // 触发方式
        QString triggerText;
        switch (config.triggerMode) {
            case 1: triggerText = "0变1触发"; break;
            case 2: triggerText = "1变0触发"; break;
            default: triggerText = "变化触发"; break;
        }
        QStandardItem *triggerModeItem = new QStandardItem(triggerText);
        triggerModeItem->setTextAlignment(Qt::AlignCenter);
        triggerModeItem->setEditable(true);
        m_model->setItem(row, 4, triggerModeItem);

        m_configCache[config.channelId] = config;
    }

    connect(m_model, &QStandardItemModel::itemChanged, this, &DigitalChannelConfigWidget::onCellChanged);

    qDebug() << "Loaded" << m_model->rowCount() << "digital channel configs";
}

void DigitalChannelConfigWidget::onSaveClicked()
{
    bool allSuccess = true;
    int savedCount = 0;

    for (int row = 0; row < m_model->rowCount(); ++row) {
        updateConfigFromRow(row);
        DigitalChannelConfig config = m_configCache[m_model->item(row, 0)->text().toInt()];

        if (DatabaseManager::instance()->saveDigitalChannelConfig(config)) {
            savedCount++;
        } else {
            allSuccess = false;
            qDebug() << "Failed to save config for channel:" << config.channelId;
        }
    }

    if (allSuccess) {
        if (savedCount > 0) {
            QMessageBox::information(this, "提示", QString("成功保存 %1 个通道配置！").arg(savedCount));
        } else {
            QMessageBox::information(this, "提示", "没有需要保存的修改。");
        }

        // 同步到判据表
        if (!DatabaseManager::instance()->syncJudgmentConfigs("DigitalChannelConfigTable")) {
            qDebug() << "Failed to sync judgment configs for digital channel";
        }
    } else {
        QMessageBox::warning(this, "警告", "部分配置保存失败，请检查数据！");
    }

    loadConfigs();
}

void DigitalChannelConfigWidget::onSyncClicked()
{
    int result = QMessageBox::question(this, "确认同步",
        "同步将从Kafka开关量模块配置更新通道列表，是否继续？",
        QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        if (DatabaseManager::instance()->syncDigitalChannelsFromModuleConfig()) {
            QMessageBox::information(this, "提示", "通道同步成功！");
            loadConfigs();
        } else {
            QMessageBox::warning(this, "警告", "通道同步失败！");
        }
    }
}

void DigitalChannelConfigWidget::onResetClicked()
{
    int result = QMessageBox::question(this, "确认重置",
        "确定要重置所有值为默认值吗？",
        QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        for (int row = 0; row < m_model->rowCount(); ++row) {
            m_model->item(row, 3)->setCheckState(Qt::Checked);
            m_model->item(row, 4)->setText("变化触发");
        }
        QMessageBox::information(this, "提示", "已重置所有值为默认值！");
    }
}

void DigitalChannelConfigWidget::onRefreshClicked()
{
    loadConfigs();
    QMessageBox::information(this, "提示", "数据已刷新！");
}

void DigitalChannelConfigWidget::onCellChanged(QStandardItem *item)
{
    if (!item) return;
    int row = item->row();
    int col = item->column();

    if (col == 4) {
        QString triggerModeText = item->text();
        if (!m_triggerOptions.contains(triggerModeText)) {
            int channelId = m_model->item(row, 0)->text().toInt();
            if (m_configCache.contains(channelId)) {
                DigitalChannelConfig config = m_configCache[channelId];
                QString triggerText;
                switch (config.triggerMode) {
                    case 1: triggerText = "0变1触发"; break;
                    case 2: triggerText = "1变0触发"; break;
                    default: triggerText = "变化触发"; break;
                }
                item->setText(triggerText);
            }
        }
    }
}

void DigitalChannelConfigWidget::updateConfigFromRow(int row)
{
    int channelId = m_model->item(row, 0)->text().toInt();

    DigitalChannelConfig config;
    config.channelId = channelId;
    config.channelName = m_model->item(row, 2)->text();
    if (m_configCache.contains(channelId)) {
        config.id = m_configCache[channelId].id;
    }

    config.enabled = m_model->item(row, 3)->checkState() == Qt::Checked ? 1 : 0;

    QString triggerText = m_model->item(row, 4)->text();
    if (triggerText == "0变1触发") {
        config.triggerMode = 1;
    } else if (triggerText == "1变0触发") {
        config.triggerMode = 2;
    } else {
        config.triggerMode = 3;
    }

    m_configCache[channelId] = config;
}
