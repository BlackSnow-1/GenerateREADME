#include "busconfigdialog.h"
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QMessageBox>

BusConfigDialog::BusConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadChannelComboBoxes();
}

void BusConfigDialog::setupUI()
{
    setWindowTitle("母线配置");
    setMinimumWidth(830);
    setMinimumHeight(530);
    // 不再限制最大高度，让内容自适应，并用滚动区域保证完整显示

    // ========== 公共样式（与变压器界面完全一致）==========
    const QString groupBoxStyle = R"(
        QGroupBox {
            font-weight: bold;
            font-size: 14px;
            border: 1px solid #999;
            border-radius: 4px;
            margin-top: 10px;
            padding: 12px 12px 10px 12px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 12px;
            padding: 0 6px;
        }
    )";

    const QString nestedFrameStyle = R"(
        QFrame#nestedFrame {
            border: 1px solid #bbb;
            border-radius: 4px;
            background-color: transparent;
            margin-top: 8px;
        }
    )";

    // 嵌套区域内小标题样式
    const QString subTitleStyle = "font-weight: bold; color: #333;";

    // ========== 滚动区域容器 ==========
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ========== 基本信息 ==========
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    basicGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *basicLayout = new QGridLayout(basicGroup);
    basicLayout->setSpacing(10);
    basicLayout->setColumnStretch(1, 1);
    basicLayout->setContentsMargins(15, 10, 15, 10);

    basicLayout->addWidget(new QLabel("母线名称:"), 0, 0);
    m_busNameEdit = new QLineEdit(this);
    m_busNameEdit->setMinimumHeight(28);
    basicLayout->addWidget(m_busNameEdit, 0, 1);
    mainLayout->addWidget(basicGroup);

    // ========== 额定电压 ==========
    QGroupBox *voltageGroup = new QGroupBox("额定电压");
    voltageGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *voltageLayout = new QGridLayout(voltageGroup);
    voltageLayout->setSpacing(10);
    voltageLayout->setColumnStretch(1, 1);
    voltageLayout->setColumnStretch(3, 1);
    voltageLayout->setContentsMargins(15, 10, 15, 10);

    voltageLayout->addWidget(new QLabel("一次额定电压:"), 0, 0);
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(220.0);
    m_primaryVoltageSpin->setMinimumHeight(28);
    voltageLayout->addWidget(m_primaryVoltageSpin, 0, 1);

    voltageLayout->addWidget(new QLabel("二次额定电压:"), 0, 2);
    m_secondaryVoltageSpin = new QDoubleSpinBox(this);
    m_secondaryVoltageSpin->setRange(0, 1000);
    m_secondaryVoltageSpin->setSuffix(" V");
    m_secondaryVoltageSpin->setValue(100.0);
    m_secondaryVoltageSpin->setMinimumHeight(28);
    voltageLayout->addWidget(m_secondaryVoltageSpin, 0, 3);
    mainLayout->addWidget(voltageGroup);

    // ========== 电压通道配置 ==========
    QGroupBox *channelGroup = new QGroupBox("电压通道配置");
    channelGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *channelLayout = new QVBoxLayout(channelGroup);
    channelLayout->setSpacing(12);
    channelLayout->setContentsMargins(12, 10, 12, 10);

    // --- 相电压通道 ---
    QFrame *phaseVoltageFrame = new QFrame;
    phaseVoltageFrame->setObjectName("nestedFrame");
    phaseVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *phaseLayout = new QGridLayout(phaseVoltageFrame);
    phaseLayout->setSpacing(10);
    phaseLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *phaseTitle = new QLabel("相电压通道");
    phaseTitle->setStyleSheet(subTitleStyle);
    phaseLayout->addWidget(phaseTitle, 0, 0, 1, 6);

    // 下拉框最小宽度（与变压器分支电流通道保持一致）
    int comboMinWidth = 170;

    phaseLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    m_uaCombo = new QComboBox(this);
    m_uaCombo->setMinimumHeight(28);
    m_uaCombo->setMinimumWidth(comboMinWidth);
    phaseLayout->addWidget(m_uaCombo, 1, 1);

    phaseLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    m_ubCombo = new QComboBox(this);
    m_ubCombo->setMinimumHeight(28);
    m_ubCombo->setMinimumWidth(comboMinWidth);
    phaseLayout->addWidget(m_ubCombo, 1, 3);

    phaseLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    m_ucCombo = new QComboBox(this);
    m_ucCombo->setMinimumHeight(28);
    m_ucCombo->setMinimumWidth(comboMinWidth);
    phaseLayout->addWidget(m_ucCombo, 1, 5);

    channelLayout->addWidget(phaseVoltageFrame);

    // --- 其他电压通道 ---
    QFrame *otherVoltageFrame = new QFrame;
    otherVoltageFrame->setObjectName("nestedFrame");
    otherVoltageFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *otherLayout = new QGridLayout(otherVoltageFrame);
    otherLayout->setSpacing(10);
    otherLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *otherTitle = new QLabel("其他电压通道");
    otherTitle->setStyleSheet(subTitleStyle);
    otherLayout->addWidget(otherTitle, 0, 0, 1, 4);

    otherLayout->addWidget(new QLabel("零序电压[3U0]:"), 1, 0);
    m_u0Combo = new QComboBox(this);
    m_u0Combo->setMinimumHeight(28);
    m_u0Combo->setMinimumWidth(comboMinWidth);
    otherLayout->addWidget(m_u0Combo, 1, 1);

    otherLayout->addWidget(new QLabel("线电压[Ul]:"), 1, 2);
    m_ulCombo = new QComboBox(this);
    m_ulCombo->setMinimumHeight(28);
    m_ulCombo->setMinimumWidth(comboMinWidth);
    otherLayout->addWidget(m_ulCombo, 1, 3);

    channelLayout->addWidget(otherVoltageFrame);
    mainLayout->addWidget(channelGroup);

    // ========== 按钮 ==========
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &BusConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &BusConfigDialog::reject);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(15, 5, 15, 5);
    mainLayout->addLayout(buttonLayout);

    // 将容器放入滚动区域，并设置为对话框的主布局
    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);
}

void BusConfigDialog::loadChannelComboBoxes()
{
    QList<VoltageModuleChannelConfig> channels = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();

    QList<QComboBox*> combos = {m_uaCombo, m_ubCombo, m_ucCombo, m_u0Combo, m_ulCombo};
    for (auto combo : combos) {
        combo->clear();
        combo->addItem("无", -1);
    }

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
    data["id"] = m_configId;
    data["component_id"] = m_componentId;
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
    m_configId = data["id"].toInt();
    m_componentId = data["component_id"].toInt();
    m_busNameEdit->setText(data["busName"].toString());
    m_primaryVoltageSpin->setValue(data["primaryVoltage"].toDouble());
    m_secondaryVoltageSpin->setValue(data["secondaryVoltage"].toDouble());

    auto setComboByValue = [&](QComboBox* combo, int channelId) {
        if (channelId <= 0) {
            combo->setCurrentIndex(0);
        } else {
            int index = combo->findData(channelId);
            if (index >= 0) combo->setCurrentIndex(index);
            else combo->setCurrentIndex(0);
        }
    };

    setComboByValue(m_uaCombo, data["channelUaId"].toInt());
    setComboByValue(m_ubCombo, data["channelUbId"].toInt());
    setComboByValue(m_ucCombo, data["channelUcId"].toInt());
    setComboByValue(m_u0Combo, data["channelU0Id"].toInt());
    setComboByValue(m_ulCombo, data["channelUlId"].toInt());
}
