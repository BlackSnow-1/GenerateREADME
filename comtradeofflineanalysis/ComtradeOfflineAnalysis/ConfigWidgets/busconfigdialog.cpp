#include "busconfigdialog.h"
#include <QScrollArea>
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
    setMinimumWidth(930);
    setMinimumHeight(400);

    // ========== 通用样式（与发电机界面完全一致）==========
    const QString groupBoxStyle = R"(
        QGroupBox {
            font-weight: bold;
            font-size: 13px;
            border: 1px solid #999;
            border-radius: 4px;
            margin-top: 6px;
            padding: 6px 10px 8px 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 10px;
            padding: 0 4px;
        }
    )";

    const int comboMinWidth = 220;

    // ========== 滚动区域容器 ==========
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(6);
    mainLayout->setContentsMargins(6, 6, 6, 6);

    // ========== 基本信息 ==========
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    basicGroup->setStyleSheet(groupBoxStyle);
    QHBoxLayout *basicLayout = new QHBoxLayout(basicGroup);
    basicLayout->setSpacing(12);
    basicLayout->setContentsMargins(10, 6, 10, 6);

    basicLayout->addWidget(new QLabel("母线名称:"));
    m_busNameEdit = new QLineEdit(this);
    m_busNameEdit->setMinimumHeight(22);
    m_busNameEdit->setMinimumWidth(180);
    m_busNameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicLayout->addWidget(m_busNameEdit);
    basicLayout->addSpacing(12);
    basicLayout->addWidget(new QLabel("一次额定电压(kV):"));
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(220.0);
    m_primaryVoltageSpin->setMinimumHeight(22);
    m_primaryVoltageSpin->setMinimumWidth(160);
    basicLayout->addWidget(m_primaryVoltageSpin);
    basicLayout->addSpacing(12);
    basicLayout->addWidget(new QLabel("二次额定电压(V):"));
    m_secondaryVoltageSpin = new QDoubleSpinBox(this);
    m_secondaryVoltageSpin->setRange(0, 1000);
    m_secondaryVoltageSpin->setSuffix(" V");
    m_secondaryVoltageSpin->setValue(100.0);
    m_secondaryVoltageSpin->setMinimumHeight(22);
    m_secondaryVoltageSpin->setMinimumWidth(160);
    basicLayout->addWidget(m_secondaryVoltageSpin);
    basicLayout->addStretch();

    mainLayout->addWidget(basicGroup);
    basicGroup->setFixedHeight(basicLayout->sizeHint().height() + 30);

    // ========== 相电压通道配置 ==========
    QGroupBox *phaseChannelGroup = new QGroupBox("相电压通道配置");
    phaseChannelGroup->setStyleSheet(groupBoxStyle);
    QHBoxLayout *phaseLayout = new QHBoxLayout(phaseChannelGroup);
    phaseLayout->setSpacing(20);
    phaseLayout->setContentsMargins(6, 4, 6, 4);

    // A相
    QHBoxLayout *uaLayout = new QHBoxLayout();
    uaLayout->setSpacing(2);
    uaLayout->addWidget(new QLabel("A相[Ua]:"));
    m_uaCombo = new ChannelComboBox(this);
    m_uaCombo->setMinimumHeight(22);
    m_uaCombo->setMinimumWidth(comboMinWidth);
    uaLayout->addWidget(m_uaCombo);
    phaseLayout->addLayout(uaLayout);

    // B相
    QHBoxLayout *ubLayout = new QHBoxLayout();
    ubLayout->setSpacing(2);
    ubLayout->addWidget(new QLabel("B相[Ub]:"));
    m_ubCombo = new ChannelComboBox(this);
    m_ubCombo->setMinimumHeight(22);
    m_ubCombo->setMinimumWidth(comboMinWidth);
    ubLayout->addWidget(m_ubCombo);
    phaseLayout->addLayout(ubLayout);

    // C相
    QHBoxLayout *ucLayout = new QHBoxLayout();
    ucLayout->setSpacing(2);
    ucLayout->addWidget(new QLabel("C相[Uc]:"));
    m_ucCombo = new ChannelComboBox(this);
    m_ucCombo->setMinimumHeight(22);
    m_ucCombo->setMinimumWidth(comboMinWidth);
    ucLayout->addWidget(m_ucCombo);
    phaseLayout->addLayout(ucLayout);

    phaseLayout->addStretch();
    mainLayout->addWidget(phaseChannelGroup);

    // ========== 零序/线电压通道配置 ==========
    QGroupBox *zeroSeqChannelGroup = new QGroupBox("零序/线电压通道配置");
    zeroSeqChannelGroup->setStyleSheet(groupBoxStyle);
    QHBoxLayout *zeroSeqLayout = new QHBoxLayout(zeroSeqChannelGroup);
    zeroSeqLayout->setSpacing(20);
    zeroSeqLayout->setContentsMargins(6, 4, 6, 4);

    QHBoxLayout *u0Layout = new QHBoxLayout();
    u0Layout->setSpacing(2);
    u0Layout->addWidget(new QLabel("零序电压[3U0]:"));
    m_u0Combo = new ChannelComboBox(this);
    m_u0Combo->setMinimumHeight(22);
    m_u0Combo->setMinimumWidth(comboMinWidth);
    u0Layout->addWidget(m_u0Combo);
    zeroSeqLayout->addLayout(u0Layout);

    QHBoxLayout *ulLayout = new QHBoxLayout();
    ulLayout->setSpacing(2);
    ulLayout->addWidget(new QLabel("线电压[Ul]:"));
    m_ulCombo = new ChannelComboBox(this);
    m_ulCombo->setMinimumHeight(22);
    m_ulCombo->setMinimumWidth(comboMinWidth);
    ulLayout->addWidget(m_ulCombo);
    zeroSeqLayout->addLayout(ulLayout);

    zeroSeqLayout->addStretch();
    mainLayout->addWidget(zeroSeqChannelGroup);

    // ========== 按钮 ==========
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &BusConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &BusConfigDialog::reject);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(10, 4, 10, 4);
    mainLayout->addLayout(buttonLayout);

    // 将容器放入滚动区域，并设置为对话框的主布局
    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);
}

void BusConfigDialog::loadChannelComboBoxes()
{
    QList<VoltageModuleChannelConfig> channels = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();

    QList<ChannelComboBox*> combos = {m_uaCombo, m_ubCombo, m_ucCombo, m_u0Combo, m_ulCombo};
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

    auto getSelectedId = [&](ChannelComboBox* combo) -> int {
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

    auto setComboByValue = [&](ChannelComboBox* combo, int channelId) {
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

    // 恢复所有下拉列表的完整显示（防止 setCurrentIndex 触发过滤后列表被隐藏）
    for (auto combo : {m_uaCombo, m_ubCombo, m_ucCombo, m_u0Combo, m_ulCombo}) {
        combo->resetFilter();
    }
}
