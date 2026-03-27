#include "busconfigdialog.h"

BusConfigDialog::BusConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadChannelComboBoxes();
}

void BusConfigDialog::setupUI()
{
    setWindowTitle("母线类型配置");
    setMinimumWidth(400);

    QFormLayout *formLayout = new QFormLayout(this);

    m_busNameEdit = new QLineEdit(this);
    formLayout->addRow("母线名称:", m_busNameEdit);

    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(220.0);
    formLayout->addRow("一次额定电压:", m_primaryVoltageSpin);

    m_secondaryVoltageSpin = new QDoubleSpinBox(this);
    m_secondaryVoltageSpin->setRange(0, 1000);
    m_secondaryVoltageSpin->setSuffix(" V");
    m_secondaryVoltageSpin->setValue(100.0);
    formLayout->addRow("二次额定电压:", m_secondaryVoltageSpin);

    m_uaCombo = new QComboBox(this);
    formLayout->addRow("A相电压通道[Ua]:", m_uaCombo);

    m_ubCombo = new QComboBox(this);
    formLayout->addRow("B相电压通道[Ub]:", m_ubCombo);

    m_ucCombo = new QComboBox(this);
    formLayout->addRow("C相电压通道[Uc]:", m_ucCombo);

    m_u0Combo = new QComboBox(this);
    formLayout->addRow("零序电压通道[3U0]:", m_u0Combo);

    m_ulCombo = new QComboBox(this);
    formLayout->addRow("线电压通道[Ul]:", m_ulCombo);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &BusConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &BusConfigDialog::reject);
    formLayout->addRow(buttonBox);
}

void BusConfigDialog::loadChannelComboBoxes()
{
    // 获取所有电压模块通道
    QList<VoltageModuleChannelConfig> channels = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();

    // 清空并添加"无"
    QList<QComboBox*> combos = {m_uaCombo, m_ubCombo, m_ucCombo, m_u0Combo, m_ulCombo};
    for (auto combo : combos) {
        combo->clear();
        combo->addItem("无", -1);
    }

    // 填充通道
    for (const auto& ch : channels) {
        QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
        int id = ch.id;
        m_channelIdMap[display] = id;
        for (auto combo : combos) {
            combo->addItem(display, id);
        }
    }
}

void BusConfigDialog::accept()
{
    if (m_busNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "警告", "母线名称不能为空！");
        return;
    }
    QDialog::accept();
}

QVariantMap BusConfigDialog::getData() const
{
    QVariantMap data;
    data["id"] = m_configId;                    // 配置表 id（新插入时为 -1）
    data["component_id"] = m_componentId;       // 一次元件 id
    data["busName"] = m_busNameEdit->text().trimmed();
    data["primaryVoltage"] = m_primaryVoltageSpin->value();
    data["secondaryVoltage"] = m_secondaryVoltageSpin->value();

    auto getSelectedId = [&](QComboBox* combo) -> int {
        return combo->currentData().toInt();
    };
    data["channelUaId"] = getSelectedId(m_uaCombo);
    data["channelUbId"] = getSelectedId(m_ubCombo);
    data["channelUcId"] = getSelectedId(m_ucCombo);
    data["channelU0Id"] = getSelectedId(m_u0Combo);
    data["channelUlId"] = getSelectedId(m_ulCombo);

    return data;
}


void BusConfigDialog::setData(const QVariantMap &data)
{
    m_configId = data["id"].toInt();                // 配置表自身 id
    m_componentId = data["component_id"].toInt();  // 关联的一次元件 id
    m_busNameEdit->setText(data["busName"].toString());
    m_primaryVoltageSpin->setValue(data["primaryVoltage"].toDouble());
    m_secondaryVoltageSpin->setValue(data["secondaryVoltage"].toDouble());

    auto setComboByValue = [&](QComboBox* combo, int channelId) {
            if (channelId <= 0) {
                combo->setCurrentIndex(0); // 选中“无”
            } else {
                int index = combo->findData(channelId);
                if (index >= 0) combo->setCurrentIndex(index);
                else combo->setCurrentIndex(0); // 兜底
            }
        };

        setComboByValue(m_uaCombo, data["channelUaId"].toInt());
        setComboByValue(m_ubCombo, data["channelUbId"].toInt());
        setComboByValue(m_ucCombo, data["channelUcId"].toInt());
        setComboByValue(m_u0Combo, data["channelU0Id"].toInt());
        setComboByValue(m_ulCombo, data["channelUlId"].toInt());
}
