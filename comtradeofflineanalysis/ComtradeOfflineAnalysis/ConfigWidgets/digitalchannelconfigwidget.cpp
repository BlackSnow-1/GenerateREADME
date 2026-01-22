#include "digitalchannelconfigwidget.h"
#include <QTimer>
#include <QDebug>
#include <QApplication>

// ComboBoxDelegate 实现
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

    // 找到对应的索引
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
    // 初始化触发方式选项
    m_triggerOptions << "0变1触发" << "1变0触发" << "变化触发";

    setupUI();

    // 延迟加载数据，确保UI完全初始化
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

    // 表格视图
    m_tableView = new QTableView(this);
    m_model = new QStandardItemModel(this);

    // 设置表头
    QStringList headers;
    headers << "通道号" << "通道名称"
            << "是否投入此判据" << "触发方式";
    m_model->setHorizontalHeaderLabels(headers);

    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);

    // 设置列宽
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->setColumnWidth(0, 80);   // 通道号
    m_tableView->setColumnWidth(1, 150);  // 通道名称
    m_tableView->setColumnWidth(2, 100);  // 是否投入
    m_tableView->setColumnWidth(3, 100);  // 触发方式

    // 为触发方式列设置ComboBox委托
    m_comboBoxDelegate = new ComboBoxDelegate(this);
    m_tableView->setItemDelegateForColumn(3, m_comboBoxDelegate);

    // 按钮组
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

    // 连接信号槽
    connect(m_saveButton, &QPushButton::clicked, this, &DigitalChannelConfigWidget::onSaveClicked);
    connect(m_syncButton, &QPushButton::clicked, this, &DigitalChannelConfigWidget::onSyncClicked);
    connect(m_resetButton, &QPushButton::clicked, this, &DigitalChannelConfigWidget::onResetClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &DigitalChannelConfigWidget::onRefreshClicked);
    connect(m_model, &QStandardItemModel::itemChanged, this, &DigitalChannelConfigWidget::onCellChanged);

    // 添加到主布局
    mainLayout->addWidget(m_tableView);
    mainLayout->addWidget(buttonWidget);
}

void DigitalChannelConfigWidget::loadChannelsFromModuleConfig()
{
    // 从Kafka开关量模块配置同步通道到开关量通道配置表
    DatabaseManager::instance()->syncDigitalChannelsFromModuleConfig();
}

void DigitalChannelConfigWidget::loadConfigs()
{
    // 断开信号连接，避免在加载过程中触发验证
    disconnect(m_model, &QStandardItemModel::itemChanged, this, &DigitalChannelConfigWidget::onCellChanged);

    m_model->removeRows(0, m_model->rowCount());
    m_configCache.clear();

    QList<DigitalChannelConfig> configs = DatabaseManager::instance()->getAllDigitalChannelConfigs();

    for (const auto& config : configs) {
        int row = m_model->rowCount();
        m_model->insertRow(row);

        // 通道号和通道名称（只读）
        QStandardItem *channelIdItem = new QStandardItem(QString::number(config.channelId));
        channelIdItem->setEditable(false);
        channelIdItem->setTextAlignment(Qt::AlignCenter);
        m_model->setItem(row, 0, channelIdItem);

        QStandardItem *channelNameItem = new QStandardItem(config.channelName);
        channelNameItem->setEditable(false);
        channelNameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        m_model->setItem(row, 1, channelNameItem);

        // 是否投入此判据（使用复选框）
        QStandardItem *enabledItem = new QStandardItem();
        enabledItem->setCheckable(true);
        enabledItem->setCheckState(config.enabled ? Qt::Checked : Qt::Unchecked);
        enabledItem->setTextAlignment(Qt::AlignCenter);
        enabledItem->setEditable(true);
        m_model->setItem(row, 2, enabledItem);

        // 触发方式（使用QComboBox选择）
        QString triggerText;
        switch (config.triggerMode) {
            case 1: triggerText = "0变1触发"; break;
            case 2: triggerText = "1变0触发"; break;
            case 3: triggerText = "变化触发"; break;
            default: triggerText = "变化触发"; break;
        }

        QStandardItem *triggerModeItem = new QStandardItem(triggerText);
        triggerModeItem->setTextAlignment(Qt::AlignCenter);
        triggerModeItem->setEditable(true);
        m_model->setItem(row, 3, triggerModeItem);

        // 缓存配置
        m_configCache[config.channelId] = config;
    }

    // 重新连接信号
    connect(m_model, &QStandardItemModel::itemChanged, this, &DigitalChannelConfigWidget::onCellChanged);

    qDebug() << "Loaded" << m_model->rowCount() << "digital channel configs";
}

void DigitalChannelConfigWidget::onSaveClicked()
{
    // 保存所有修改过的配置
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
    } else {
        QMessageBox::warning(this, "警告", "部分配置保存失败，请检查数据！");
    }

    // 刷新数据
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
        // 重置所有配置为默认值
        for (int row = 0; row < m_model->rowCount(); ++row) {
            // 通道号和通道名称保持不变

            // 是否投入
            m_model->item(row, 2)->setCheckState(Qt::Checked);

            // 触发方式
            m_model->item(row, 3)->setText("变化触发");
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
    if (!item) {
        return;
    }

    int row = item->row();
    int col = item->column();

    // 如果是触发方式列，验证输入值
    if (col == 3) {
        QString triggerModeText = item->text();

        // 由于使用了ComboBox委托，这里不需要验证，因为用户只能选择有效的选项
        // 但为了安全性，可以添加验证
        if (!m_triggerOptions.contains(triggerModeText)) {
            // 如果输入了无效值，恢复原来的值
            int channelId = m_model->item(row, 0)->text().toInt();
            if (m_configCache.contains(channelId)) {
                DigitalChannelConfig config = m_configCache[channelId];
                QString triggerText;
                switch (config.triggerMode) {
                    case 1: triggerText = "0变1触发"; break;
                    case 2: triggerText = "1变0触发"; break;
                    case 3: triggerText = "变化触发"; break;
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
    config.channelName = m_model->item(row, 1)->text();

    // 从缓存获取ID（如果存在）
    if (m_configCache.contains(channelId)) {
        config.id = m_configCache[channelId].id;
    }

    // 读取所有配置值
    config.enabled = m_model->item(row, 2)->checkState() == Qt::Checked ? 1 : 0;

    // 将文本转换为触发方式值
    QString triggerText = m_model->item(row, 3)->text();
    if (triggerText == "0变1触发") {
        config.triggerMode = 1;
    } else if (triggerText == "1变0触发") {
        config.triggerMode = 2;
    } else if (triggerText == "变化触发") {
        config.triggerMode = 3;
    } else {
        config.triggerMode = 3; // 默认值
    }

    // 更新缓存
    m_configCache[channelId] = config;
}
