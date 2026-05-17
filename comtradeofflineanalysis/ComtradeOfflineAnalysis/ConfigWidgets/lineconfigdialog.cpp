#include "lineconfigdialog.h"
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QFormLayout>
#include <QFrame>
#include <QFrame>

LineConfigDialog::LineConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadBusComboBox();
    loadChannelComboBoxes();
}

void LineConfigDialog::setupUI()
{
    setWindowTitle("线路配置");
    setMinimumWidth(1280);
    setMinimumHeight(330);

    // ========== 通用样式 ==========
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

    const QString subTitleStyle = "font-weight: bold; color: #333;";

    const QString nestedFrameStyle = R"(
        QFrame#nestedFrame {
            border: 1px solid #bbb;
            border-radius: 2px;
            background-color: transparent;
        }
        QFrame#basicFrame {
            border: 1px solid #bbb;
            border-radius: 2px;
            background-color: transparent;
        }
    )";

    const int ctrlHeight = 22;
    const int editMinW   = 160;
    const int spinMinW   = 90;
    const int comboMinW  = 180;

    // ========== 滚动区域容器 ==========
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(6, 6, 6, 6);

    // ---------- 基本信息 ----------
    QFrame *basicFrame = new QFrame;
    basicFrame->setObjectName("basicFrame");
    basicFrame->setStyleSheet(nestedFrameStyle);
    QVBoxLayout *basicFrameLayout = new QVBoxLayout(basicFrame);
    basicFrameLayout->setSpacing(0);
    basicFrameLayout->setContentsMargins(4, 0, 4, 0);

    QHBoxLayout *basicRow = new QHBoxLayout;
    basicRow->setSpacing(8);
    basicRow->setContentsMargins(0, 0, 0, 0);

    QLabel *basicTitle = new QLabel("基本信息");
    basicTitle->setStyleSheet(subTitleStyle);
    basicRow->addWidget(basicTitle);
    basicRow->addSpacing(6);
    basicRow->addWidget(new QLabel("线路名称:"));
    m_lineNameEdit = new QLineEdit(this);
    m_lineNameEdit->setMinimumHeight(ctrlHeight);
    m_lineNameEdit->setMinimumWidth(editMinW);
    m_lineNameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicRow->addWidget(m_lineNameEdit);
    basicRow->addWidget(new QLabel("相关母线:"));
    m_relatedBusCombo = new QComboBox(this);
    m_relatedBusCombo->setMinimumHeight(ctrlHeight);
    m_relatedBusCombo->setMinimumWidth(comboMinW);
    basicRow->addWidget(m_relatedBusCombo);
    basicRow->addWidget(new QLabel("一次额定电压:"));
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(220.0);
    m_primaryVoltageSpin->setMinimumHeight(ctrlHeight);
    m_primaryVoltageSpin->setMinimumWidth(spinMinW);
    basicRow->addWidget(m_primaryVoltageSpin);
    basicRow->addWidget(new QLabel("一次额定电流:"));
    m_primaryCurrentSpin = new QDoubleSpinBox(this);
    m_primaryCurrentSpin->setRange(0, 10000);
    m_primaryCurrentSpin->setSuffix(" A");
    m_primaryCurrentSpin->setValue(500.0);
    m_primaryCurrentSpin->setMinimumHeight(ctrlHeight);
    m_primaryCurrentSpin->setMinimumWidth(spinMinW);
    basicRow->addWidget(m_primaryCurrentSpin);
    basicRow->addWidget(new QLabel("二次额定电流:"));
    m_secondaryCurrentSpin = new QDoubleSpinBox(this);
    m_secondaryCurrentSpin->setRange(0, 100);
    m_secondaryCurrentSpin->setSuffix(" A");
    m_secondaryCurrentSpin->setValue(5.0);
    m_secondaryCurrentSpin->setMinimumHeight(ctrlHeight);
    m_secondaryCurrentSpin->setMinimumWidth(spinMinW);
    basicRow->addWidget(m_secondaryCurrentSpin);
    basicRow->addStretch();

    basicFrameLayout->addLayout(basicRow);
    basicFrame->setFixedHeight(basicRow->sizeHint().height() + 60);
    mainLayout->addWidget(basicFrame);

    // ---------- 电流分支配置 ----------
    QGroupBox *branchGroup = new QGroupBox("电流分支配置");
    branchGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *branchOuterLayout = new QVBoxLayout(branchGroup);
    branchOuterLayout->setSpacing(6);
    branchOuterLayout->setContentsMargins(6, 4, 6, 4);

    // 分支数控制行
    QHBoxLayout *branchCountLayout = new QHBoxLayout();
    branchCountLayout->setSpacing(12);
    branchCountLayout->addWidget(new QLabel("电流分支数:"));
    m_branchCountSpin = new QSpinBox(this);
    m_branchCountSpin->setRange(0, 2);
    m_branchCountSpin->setValue(1);
    m_branchCountSpin->setMinimumHeight(ctrlHeight);
    m_branchCountSpin->setFixedWidth(80);
    branchCountLayout->addWidget(m_branchCountSpin);
    branchCountLayout->addStretch();
    branchOuterLayout->addLayout(branchCountLayout);

    connect(m_branchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &LineConfigDialog::onBranchCountChanged);

    const int branchComboMinW = 220;

    // ===== 分支 1 =====
    m_branch1Widget = new QWidget(this);
    QHBoxLayout *b1Layout = new QHBoxLayout(m_branch1Widget);
    b1Layout->setSpacing(2);
    b1Layout->setContentsMargins(4, 2, 4, 2);

    b1Layout->addWidget(new QLabel("方向:"));
    m_branch1DirCombo = new QComboBox();
    m_branch1DirCombo->addItem("TA正向", 0);
    m_branch1DirCombo->addItem("TA反向", 1);
    m_branch1DirCombo->setMinimumHeight(ctrlHeight);
    m_branch1DirCombo->setMinimumWidth(80);
    b1Layout->addWidget(m_branch1DirCombo);

    m_branch1IaCombo = new ChannelComboBox();
    m_branch1IaCombo->setMinimumHeight(ctrlHeight);
    m_branch1IaCombo->setMinimumWidth(branchComboMinW);
    b1Layout->setSpacing(12);
    b1Layout->addWidget(new QLabel("A相:"));
    b1Layout->addWidget(m_branch1IaCombo);

    m_branch1IbCombo = new ChannelComboBox();
    m_branch1IbCombo->setMinimumHeight(ctrlHeight);
    m_branch1IbCombo->setMinimumWidth(branchComboMinW);
    b1Layout->addWidget(new QLabel("B相:"));
    b1Layout->addWidget(m_branch1IbCombo);

    m_branch1IcCombo = new ChannelComboBox();
    m_branch1IcCombo->setMinimumHeight(ctrlHeight);
    m_branch1IcCombo->setMinimumWidth(branchComboMinW);
    b1Layout->addWidget(new QLabel("C相:"));
    b1Layout->addWidget(m_branch1IcCombo);

    m_branch1I0Combo = new ChannelComboBox();
    m_branch1I0Combo->setMinimumHeight(ctrlHeight);
    m_branch1I0Combo->setMinimumWidth(branchComboMinW);
    b1Layout->addWidget(new QLabel("3I0:"));
    b1Layout->addWidget(m_branch1I0Combo);

    b1Layout->addStretch();
    branchOuterLayout->addWidget(m_branch1Widget);

    // ===== 分支 2 =====
    m_branch2Widget = new QWidget(this);
    QHBoxLayout *b2Layout = new QHBoxLayout(m_branch2Widget);
    b2Layout->setSpacing(2);
    b2Layout->setContentsMargins(4, 2, 4, 2);

    b2Layout->addWidget(new QLabel("方向:"));
    m_branch2DirCombo = new QComboBox();
    m_branch2DirCombo->addItem("TA正向", 0);
    m_branch2DirCombo->addItem("TA反向", 1);
    m_branch2DirCombo->setMinimumHeight(ctrlHeight);
    m_branch2DirCombo->setMinimumWidth(80);
    b2Layout->addWidget(m_branch2DirCombo);

    m_branch2IaCombo = new ChannelComboBox();
    m_branch2IaCombo->setMinimumHeight(ctrlHeight);
    m_branch2IaCombo->setMinimumWidth(branchComboMinW);
    b2Layout->setSpacing(12);
    b2Layout->addWidget(new QLabel("A相:"));
    b2Layout->addWidget(m_branch2IaCombo);

    m_branch2IbCombo = new ChannelComboBox();
    m_branch2IbCombo->setMinimumHeight(ctrlHeight);
    m_branch2IbCombo->setMinimumWidth(branchComboMinW);
    b2Layout->addWidget(new QLabel("B相:"));
    b2Layout->addWidget(m_branch2IbCombo);

    m_branch2IcCombo = new ChannelComboBox();
    m_branch2IcCombo->setMinimumHeight(ctrlHeight);
    m_branch2IcCombo->setMinimumWidth(branchComboMinW);
    b2Layout->addWidget(new QLabel("C相:"));
    b2Layout->addWidget(m_branch2IcCombo);

    m_branch2I0Combo = new ChannelComboBox();
    m_branch2I0Combo->setMinimumHeight(ctrlHeight);
    m_branch2I0Combo->setMinimumWidth(branchComboMinW);
    b2Layout->addWidget(new QLabel("3I0:"));
    b2Layout->addWidget(m_branch2I0Combo);

    b2Layout->addStretch();
    branchOuterLayout->addWidget(m_branch2Widget);

    mainLayout->addWidget(branchGroup);

    // ========== 按钮 ==========
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &LineConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &LineConfigDialog::reject);
    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(10, 4, 10, 4);
    mainLayout->addLayout(buttonLayout);

    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);

    onBranchCountChanged(m_branchCountSpin->value());
}

void LineConfigDialog::loadBusComboBox()
{
    m_relatedBusCombo->clear();
    m_relatedBusCombo->addItem("无", -1);
    QList<QVariantMap> buses = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto &bus : buses) {
        if (bus["type"].toString() == "母线") {
            int id = bus["id"].toInt();
            QString name = bus["name"].toString();
            m_relatedBusCombo->addItem(name, id);
        }
    }
}

void LineConfigDialog::loadChannelComboBoxes()
{
    QList<CurrentModuleChannelConfig> channels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();

    auto fillCombo = [&](ChannelComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : channels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
        }
    };

    fillCombo(m_branch1IaCombo);
    fillCombo(m_branch1IbCombo);
    fillCombo(m_branch1IcCombo);
    fillCombo(m_branch1I0Combo);
    fillCombo(m_branch2IaCombo);
    fillCombo(m_branch2IbCombo);
    fillCombo(m_branch2IcCombo);
    fillCombo(m_branch2I0Combo);
}

void LineConfigDialog::onBranchCountChanged(int count)
{
    bool enableBranch1 = (count >= 1);
    bool enableBranch2 = (count >= 2);

    m_branch1Widget->setEnabled(enableBranch1);
    m_branch2Widget->setEnabled(enableBranch2);
}

void LineConfigDialog::accept()
{
    if (m_lineNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "警告", "线路名称不能为空！");
        return;
    }
    if (m_primaryVoltageSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "一次额定电压必须大于0！");
        return;
    }
    if (m_primaryCurrentSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "一次额定电流必须大于0！");
        return;
    }
    if (m_secondaryCurrentSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "二次额定电流必须大于0！");
        return;
    }

    QDialog::accept();
}

QVariantMap LineConfigDialog::getData() const
{
    QVariantMap data;
    data["id"] = m_configId;
    data["component_id"] = m_componentId;
    data["lineName"] = m_lineNameEdit->text().trimmed();
    data["relatedBusId"] = m_relatedBusCombo->currentData().toInt();
    data["primaryVoltage"] = m_primaryVoltageSpin->value();
    data["branchCount"] = m_branchCountSpin->value();
    data["primaryCurrent"] = m_primaryCurrentSpin->value();
    data["secondaryCurrent"] = m_secondaryCurrentSpin->value();

    auto getSelectedId = [](QComboBox* combo) { return combo->currentData().toInt(); };

    data["branch1Direction"] = m_branch1DirCombo->currentData().toInt();
    data["branch1IaId"] = getSelectedId(m_branch1IaCombo);
    data["branch1IbId"] = getSelectedId(m_branch1IbCombo);
    data["branch1IcId"] = getSelectedId(m_branch1IcCombo);
    data["branch1I0Id"] = getSelectedId(m_branch1I0Combo);

    data["branch2Direction"] = m_branch2DirCombo->currentData().toInt();
    data["branch2IaId"] = getSelectedId(m_branch2IaCombo);
    data["branch2IbId"] = getSelectedId(m_branch2IbCombo);
    data["branch2IcId"] = getSelectedId(m_branch2IcCombo);
    data["branch2I0Id"] = getSelectedId(m_branch2I0Combo);

    return data;
}

void LineConfigDialog::setData(const QVariantMap &data)
{
    m_configId = data["id"].toInt();
    m_componentId = data["component_id"].toInt();
    m_lineNameEdit->setText(data["lineName"].toString());
    int busId = data["relatedBusId"].toInt();
    int index = m_relatedBusCombo->findData(busId);
    if (index >= 0) m_relatedBusCombo->setCurrentIndex(index);
    m_primaryVoltageSpin->setValue(data["primaryVoltage"].toDouble());
    m_branchCountSpin->setValue(data["branchCount"].toInt());
    m_primaryCurrentSpin->setValue(data["primaryCurrent"].toDouble());
    m_secondaryCurrentSpin->setValue(data["secondaryCurrent"].toDouble());

    auto setComboById = [](ChannelComboBox* combo, int id) {
        if (id <= 0) combo->setCurrentIndex(0);
        else {
            int idx = combo->findData(id);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);
        }
    };

    setComboById(m_branch1IaCombo, data["branch1IaId"].toInt());
    setComboById(m_branch1IbCombo, data["branch1IbId"].toInt());
    setComboById(m_branch1IcCombo, data["branch1IcId"].toInt());
    setComboById(m_branch1I0Combo, data["branch1I0Id"].toInt());

    setComboById(m_branch2IaCombo, data["branch2IaId"].toInt());
    setComboById(m_branch2IbCombo, data["branch2IbId"].toInt());
    setComboById(m_branch2IcCombo, data["branch2IcId"].toInt());
    setComboById(m_branch2I0Combo, data["branch2I0Id"].toInt());

    for (auto combo : {m_branch1IaCombo, m_branch1IbCombo, m_branch1IcCombo, m_branch1I0Combo,
                       m_branch2IaCombo, m_branch2IbCombo, m_branch2IcCombo, m_branch2I0Combo}) {
        combo->resetFilter();
    }
}
