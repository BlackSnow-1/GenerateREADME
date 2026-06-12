#include "generatorconfigdialog.h"
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFrame>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QDebug>
#include <QShowEvent>
#include <QKeyEvent>
#include <QEvent>
#include <QListView>
#include <QTimer>
#include <QSignalBlocker>
#include <QLineEdit>
#include <QStandardItemModel>
#include <QCompleter>

// ========== ChannelComboBox：支持输入即过滤的通道下拉框 ==========
ChannelComboBox::ChannelComboBox(QWidget *parent)
    : QComboBox(parent)
{
    setEditable(true);
    setInsertPolicy(QComboBox::NoInsert);
    lineEdit()->setPlaceholderText("输入关键字搜索...");
    lineEdit()->installEventFilter(this);

    QCompleter *popupCompleter = new QCompleter(model(), this);
    popupCompleter->setCompletionMode(QCompleter::PopupCompletion);
    popupCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    popupCompleter->setFilterMode(Qt::MatchContains);
    popupCompleter->setCompletionColumn(0);
    popupCompleter->setCompletionRole(Qt::DisplayRole);
    setCompleter(popupCompleter);
    connect(popupCompleter, QOverload<const QString &>::of(&QCompleter::activated),
            this, [this](const QString &text) {
        int index = findText(text);
        if (index < 0) {
            return;
        }
        hidePopup();
        QSignalBlocker blockerLineEdit(lineEdit());
        QSignalBlocker blockerCombo(this);
        Q_UNUSED(blockerLineEdit);
        Q_UNUSED(blockerCombo);
        setCurrentIndex(index);
        lineEdit()->setText(itemText(index));
        resetFilter();
    });

    connect(lineEdit(), &QLineEdit::textChanged, this, &ChannelComboBox::onEditTextChanged);
    connect(this, QOverload<int>::of(&QComboBox::activated), this, &ChannelComboBox::onActivated);
}

void ChannelComboBox::setSearchable(bool on)
{
    QComboBox::setEditable(on);
}

bool ChannelComboBox::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == lineEdit() && event->type() == QEvent::KeyPress) {
        QKeyEvent *ke = static_cast<QKeyEvent *>(event);
        if (ke->key() == Qt::Key_Escape) {
            hidePopup();
            resetFilter();
            lineEdit()->clear();
            return true;
        }
    }
    return QComboBox::eventFilter(watched, event);
}

void ChannelComboBox::resetFilter()
{
    QListView *listView = qobject_cast<QListView *>(view());
    if (!listView) return;
    QAbstractItemModel *m = model();
    if (!m) return;
    int total = m->rowCount();
    for (int i = 0; i < total; ++i) {
        listView->setRowHidden(i, hasValidSelection() && isNoneItem(i));
    }
}

void ChannelComboBox::onEditTextChanged(const QString &text)
{
    QListView *listView = qobject_cast<QListView *>(view());
    if (!listView) return;
    QAbstractItemModel *m = model();
    if (!m) return;
    int total = m->rowCount();
    for (int i = 0; i < total; ++i) {
        QString itemText = m->index(i, 0).data().toString();
        bool match = text.isEmpty() || itemText.toLower().contains(text.toLower());
        if (text.trimmed().isEmpty() && hasValidSelection() && isNoneItem(i)) {
            match = false;
        }
        listView->setRowHidden(i, !match);
    }
}

void ChannelComboBox::onActivated(int index)
{
    if (index < 0) return;
    QString selectedText = itemText(index);
    hidePopup();
    QSignalBlocker blockerLineEdit(lineEdit());
    QSignalBlocker blockerCombo(this);
    Q_UNUSED(blockerLineEdit);
    Q_UNUSED(blockerCombo);
    lineEdit()->setText(selectedText);
    setCurrentIndex(index);
    QTimer::singleShot(0, this, [this]() {
        resetFilter();
    });
}

bool ChannelComboBox::hasValidSelection() const
{
    return currentIndex() >= 0 && currentData().toInt() > 0;
}

bool ChannelComboBox::isNoneItem(int row) const
{
    return row >= 0
        && row < count()
        && itemData(row).toInt() <= 0
        && itemText(row).trimmed() == QStringLiteral("无");
}

void ChannelComboBox::showPopup()
{
    QString editText = lineEdit() ? lineEdit()->text().trimmed() : QString();
    QString selectedText = currentIndex() >= 0 ? itemText(currentIndex()).trimmed() : QString();
    if (hasValidSelection() && editText == selectedText) {
        resetFilter();
    } else {
        onEditTextChanged(editText);
    }
    QComboBox::showPopup();
}

GeneratorConfigDialog::GeneratorConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    loadChannelComboBoxes();
    // 初始化分支数（默认为1），确保分支配置信息显示
    onNeutralBranchCountChanged(m_neutralBranchCountSpin->value());
}

void GeneratorConfigDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    syncRatedGroupWidth();
}

void GeneratorConfigDialog::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    syncRatedGroupWidth();
}

void GeneratorConfigDialog::syncRatedGroupWidth()
{
    if (m_ratedGroupForWidthSync && m_terminalGroupForWidthSync) {
        int targetWidth = m_terminalGroupForWidthSync->width();
        if (targetWidth > 0) {
            m_ratedGroupForWidthSync->setFixedWidth(targetWidth);
        }
    }
}

void GeneratorConfigDialog::setupUI()
{
    setWindowTitle("发电机配置");
    setMinimumWidth(1700);
    setMinimumHeight(750);

    // ========== 通用样式（与变压器界面完全一致）==========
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

    const QString nestedFrameStyle = R"(
        QFrame#nestedFrame {
            border: 1px solid #bbb;
            border-radius: 4px;
            background-color: transparent;
            margin-top: 4px;
        }
    )";

    const QString subTitleStyle = "font-weight: bold; color: #333;";
    const int comboMinWidth = 150;

    // ========== 滚动区域容器 ==========
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(6, 6, 6, 6);

    // ========== 基本信息（QGroupBox，与线路配置风格一致）==========
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    basicGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *basicGroupLayout = new QVBoxLayout(basicGroup);
    basicGroupLayout->setSpacing(0);
    basicGroupLayout->setContentsMargins(4, 4, 4, 4);

    QHBoxLayout *basicRow = new QHBoxLayout;
    basicRow->setSpacing(8);
    basicRow->setContentsMargins(0, 0, 0, 0);

    basicRow->addWidget(new QLabel("名称:"));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setMinimumHeight(22);
    m_nameEdit->setMinimumWidth(150);
    m_nameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);
    basicRow->addWidget(m_nameEdit);
    basicRow->addWidget(new QLabel("类别:"));
    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setMinimumHeight(22);
    m_categoryCombo->setMinimumWidth(100);
    m_categoryCombo->addItems({"汽轮机", "水轮机"});
    basicRow->addWidget(m_categoryCombo);
    basicRow->addWidget(new QLabel("机端电流方向:"));
    m_terminalCurrentDirectionCombo = new QComboBox(this);
    m_terminalCurrentDirectionCombo->setMinimumHeight(22);
    m_terminalCurrentDirectionCombo->setMinimumWidth(80);
    m_terminalCurrentDirectionCombo->addItem("流入", 0);
    m_terminalCurrentDirectionCombo->addItem("流出", 1);
    basicRow->addWidget(m_terminalCurrentDirectionCombo);
    basicRow->addWidget(new QLabel("励磁方式:"));
    m_excitationTypeCombo = new QComboBox(this);
    m_excitationTypeCombo->setMinimumHeight(22);
    m_excitationTypeCombo->setMinimumWidth(130);
    m_excitationTypeCombo->addItems({"励磁变静止励磁方式", "主副励磁机励磁方式", "励磁变+励磁机励磁方式"});
    basicRow->addWidget(m_excitationTypeCombo);
    basicRow->addStretch();
    basicGroupLayout->addLayout(basicRow);
    mainLayout->addWidget(basicGroup);
    basicGroup->setFixedHeight(basicGroupLayout->sizeHint().height() + 20);

    // ========== 机端电压ABC通道初始化 ==========
    m_terminalVoltageACombo = new ChannelComboBox(this);
    m_terminalVoltageACombo->setMinimumHeight(22);
    m_terminalVoltageACombo->setMinimumWidth(comboMinWidth);

    m_terminalVoltageBCombo = new ChannelComboBox(this);
    m_terminalVoltageBCombo->setMinimumHeight(22);
    m_terminalVoltageBCombo->setMinimumWidth(comboMinWidth);

    m_terminalVoltageCCombo = new ChannelComboBox(this);
    m_terminalVoltageCCombo->setMinimumHeight(22);
    m_terminalVoltageCCombo->setMinimumWidth(comboMinWidth);

    // ========== 第2行：额定参数 | 电抗参数（横向两列，stretch 3:2）==========
    QWidget *row2 = new QWidget;
    QHBoxLayout *row2Layout = new QHBoxLayout(row2);
    row2Layout->setSpacing(8);
    row2Layout->setContentsMargins(0, 0, 0, 0);

    // 额定参数（4行x2列 = 8字段，不设内部stretch，让自然宽度与terminalGroup对齐）
    QGroupBox *ratedGroup = new QGroupBox("额定参数");
    ratedGroup->setStyleSheet(groupBoxStyle);
    m_ratedGroupForWidthSync = ratedGroup;
    QGridLayout *ratedLayout = new QGridLayout(ratedGroup);
    ratedLayout->setSpacing(6);
    ratedLayout->setContentsMargins(10, 6, 10, 6);

    ratedLayout->addWidget(new QLabel("额定电压(kV):"), 0, 0);
    m_primaryVoltageSpin = new QDoubleSpinBox(this);
    m_primaryVoltageSpin->setRange(0, 1000);
    m_primaryVoltageSpin->setSuffix(" kV");
    m_primaryVoltageSpin->setValue(20.0);
    m_primaryVoltageSpin->setMinimumHeight(22);
    m_primaryVoltageSpin->setMinimumWidth(90);
    ratedLayout->addWidget(m_primaryVoltageSpin, 0, 1);

    ratedLayout->addWidget(new QLabel("额定容量(MVA):"), 0, 2);
    m_ratedCapacitySpin = new QDoubleSpinBox(this);
    m_ratedCapacitySpin->setRange(0, 10000);
    m_ratedCapacitySpin->setSuffix(" MVA");
    m_ratedCapacitySpin->setValue(600.0);
    m_ratedCapacitySpin->setMinimumHeight(22);
    m_ratedCapacitySpin->setMinimumWidth(90);
    ratedLayout->addWidget(m_ratedCapacitySpin, 0, 3);

    ratedLayout->addWidget(new QLabel("功率因数:"), 1, 0);
    m_powerFactorSpin = new QDoubleSpinBox(this);
    m_powerFactorSpin->setRange(0, 1);
    m_powerFactorSpin->setSingleStep(0.01);
    m_powerFactorSpin->setDecimals(3);
    m_powerFactorSpin->setMinimumHeight(22);
    m_powerFactorSpin->setMinimumWidth(90);
    ratedLayout->addWidget(m_powerFactorSpin, 1, 1);

    ratedLayout->addWidget(new QLabel("空载励磁电压(V):"), 1, 2);
    m_noLoadExcitationVoltageSpin = new QDoubleSpinBox(this);
    m_noLoadExcitationVoltageSpin->setRange(0, 10000);
    m_noLoadExcitationVoltageSpin->setSuffix(" V");
    m_noLoadExcitationVoltageSpin->setMinimumHeight(22);
    m_noLoadExcitationVoltageSpin->setMinimumWidth(90);
    ratedLayout->addWidget(m_noLoadExcitationVoltageSpin, 1, 3);

    ratedLayout->addWidget(new QLabel("励磁电压(V):"), 2, 0);
    m_excitationVoltageSpin = new QDoubleSpinBox(this);
    m_excitationVoltageSpin->setRange(0, 10000);
    m_excitationVoltageSpin->setSuffix(" V");
    m_excitationVoltageSpin->setMinimumHeight(22);
    m_excitationVoltageSpin->setMinimumWidth(90);
    ratedLayout->addWidget(m_excitationVoltageSpin, 2, 1);

    ratedLayout->addWidget(new QLabel("转子电流(A):"), 2, 2);
    m_rotorCurrentSpin = new QDoubleSpinBox(this);
    m_rotorCurrentSpin->setRange(0, 10000);
    m_rotorCurrentSpin->setSuffix(" A");
    m_rotorCurrentSpin->setMinimumHeight(22);
    m_rotorCurrentSpin->setMinimumWidth(90);
    ratedLayout->addWidget(m_rotorCurrentSpin, 2, 3);

    ratedLayout->addWidget(new QLabel("转子分流二次值:"), 3, 0);
    m_rotorShuntSecondarySpin = new QDoubleSpinBox(this);
    m_rotorShuntSecondarySpin->setRange(0, 100);
    m_rotorShuntSecondarySpin->setDecimals(3);
    m_rotorShuntSecondarySpin->setMinimumHeight(22);
    m_rotorShuntSecondarySpin->setMinimumWidth(90);
    ratedLayout->addWidget(m_rotorShuntSecondarySpin, 3, 1);

    ratedLayout->addWidget(new QLabel("频率(Hz):"), 3, 2);
    m_frequencySpin = new QDoubleSpinBox(this);
    m_frequencySpin->setRange(0, 100);
    m_frequencySpin->setSuffix(" Hz");
    m_frequencySpin->setValue(50.0);
    m_frequencySpin->setMinimumHeight(22);
    m_frequencySpin->setMinimumWidth(90);
    ratedLayout->addWidget(m_frequencySpin, 3, 3);

    // 四列等宽分布（1:1:1:1），每列含一组"标签+SpinBox"
    ratedLayout->setColumnStretch(0, 1);
    ratedLayout->setColumnStretch(1, 1);
    ratedLayout->setColumnStretch(2, 1);
    ratedLayout->setColumnStretch(3, 1);
    // 为所有标签设最小宽度，确保长文本（如"转子分流二次值"）不换行
    for (int row = 0; row < 4; ++row) {
        if (auto *l = qobject_cast<QLabel *>(ratedLayout->itemAtPosition(row, 0)->widget())) {
            l->setMinimumWidth(130);
            l->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        }
        if (auto *l = qobject_cast<QLabel *>(ratedLayout->itemAtPosition(row, 2)->widget())) {
            l->setMinimumWidth(130);
            l->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        }
    }
    row2Layout->addWidget(ratedGroup, 3);

    // 电抗参数（2行x2列）
    QGroupBox *reactanceGroup = new QGroupBox("电抗参数");
    reactanceGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *reactLayout = new QGridLayout(reactanceGroup);
    reactLayout->setSpacing(6);
    reactLayout->setContentsMargins(10, 6, 10, 6);

    reactLayout->addWidget(new QLabel("纵轴同步电抗Xd(pu):"), 0, 0);
    m_xdSpin = new QDoubleSpinBox(this);
    m_xdSpin->setRange(0, 100);
    m_xdSpin->setDecimals(4);
    m_xdSpin->setMinimumHeight(22);
    m_xdSpin->setMinimumWidth(90);
    reactLayout->addWidget(m_xdSpin, 0, 1);

    reactLayout->addWidget(new QLabel("交轴同步电抗Xq(pu):"), 0, 2);
    m_xqSpin = new QDoubleSpinBox(this);
    m_xqSpin->setRange(0, 100);
    m_xqSpin->setDecimals(4);
    m_xqSpin->setMinimumHeight(22);
    m_xqSpin->setMinimumWidth(90);
    reactLayout->addWidget(m_xqSpin, 0, 3);

    reactLayout->addWidget(new QLabel("系统联系电抗Xs(pu):"), 1, 0);
    m_xsSpin = new QDoubleSpinBox(this);
    m_xsSpin->setRange(0, 100);
    m_xsSpin->setDecimals(4);
    m_xsSpin->setMinimumHeight(22);
    m_xsSpin->setMinimumWidth(90);
    reactLayout->addWidget(m_xsSpin, 1, 1);

    reactLayout->addWidget(new QLabel("暂态纵轴同步Xd'(pu):"), 1, 2);
    m_xdPrimeSpin = new QDoubleSpinBox(this);
    m_xdPrimeSpin->setRange(0, 100);
    m_xdPrimeSpin->setDecimals(4);
    m_xdPrimeSpin->setMinimumHeight(22);
    m_xdPrimeSpin->setMinimumWidth(90);
    reactLayout->addWidget(m_xdPrimeSpin, 1, 3);

    // 电抗参数：左对齐，列等宽
    reactLayout->setColumnStretch(0, 1);
    reactLayout->setColumnStretch(1, 1);
    reactLayout->setColumnStretch(2, 1);
    reactLayout->setColumnStretch(3, 1);
    for (int row = 0; row < 2; ++row) {
        if (auto *l = qobject_cast<QLabel *>(reactLayout->itemAtPosition(row, 0)->widget())) {
            l->setMinimumWidth(160);
            l->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        }
        if (auto *l = qobject_cast<QLabel *>(reactLayout->itemAtPosition(row, 2)->widget())) {
            l->setMinimumWidth(160);
            l->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        }
    }
    row2Layout->addWidget(reactanceGroup, 2);
    mainLayout->addWidget(row2);

    // ========== 第3行：机端电压与电流配置 | 励磁通道配置（stretch 3:2）==========
    QWidget *row3 = new QWidget;
    QHBoxLayout *row3Layout = new QHBoxLayout(row3);
    row3Layout->setSpacing(8);
    row3Layout->setContentsMargins(0, 0, 0, 0);

    // 机端电压与电流配置
    QGroupBox *terminalGroup = new QGroupBox("机端电压与电流配置");
    terminalGroup->setStyleSheet(groupBoxStyle);
    m_terminalGroupForWidthSync = terminalGroup;
    QVBoxLayout *terminalVBox = new QVBoxLayout(terminalGroup);
    terminalVBox->setSpacing(6);
    terminalVBox->setContentsMargins(10, 6, 10, 6);

    // 机端电压Frame
    QFrame *terminalVoltageMainFrame = new QFrame;
    terminalVoltageMainFrame->setObjectName("nestedFrame");
    terminalVoltageMainFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *tvmLayout = new QGridLayout(terminalVoltageMainFrame);
    tvmLayout->setSpacing(6);
    tvmLayout->setContentsMargins(8, 4, 8, 4);

    QLabel *tvmTitle = new QLabel("机端电压");
    tvmTitle->setStyleSheet(subTitleStyle);
    tvmLayout->addWidget(tvmTitle, 0, 0, 1, 6);

    tvmLayout->addWidget(new QLabel("A相[Ua]:"), 1, 0);
    tvmLayout->addWidget(m_terminalVoltageACombo, 1, 1);
    tvmLayout->addWidget(new QLabel("B相[Ub]:"), 1, 2);
    tvmLayout->addWidget(m_terminalVoltageBCombo, 1, 3);
    tvmLayout->addWidget(new QLabel("C相[Uc]:"), 1, 4);
    tvmLayout->addWidget(m_terminalVoltageCCombo, 1, 5);
    tvmLayout->setColumnStretch(6, 1);
    terminalVBox->addWidget(terminalVoltageMainFrame);

    // 机端电流Frame
    QFrame *terminalCurrentFrame = new QFrame;
    terminalCurrentFrame->setObjectName("nestedFrame");
    terminalCurrentFrame->setStyleSheet(nestedFrameStyle);
    QGridLayout *tcLayout = new QGridLayout(terminalCurrentFrame);
    tcLayout->setSpacing(6);
    tcLayout->setContentsMargins(8, 4, 8, 4);

    QLabel *tcTitle = new QLabel("机端电流");
    tcTitle->setStyleSheet(subTitleStyle);
    tcLayout->addWidget(tcTitle, 0, 0, 1, 8);

    tcLayout->addWidget(new QLabel("方向:"), 1, 0);
    m_terminalCurrentDirectionFlagCombo = new QComboBox(this);
    m_terminalCurrentDirectionFlagCombo->setMinimumHeight(22);
    m_terminalCurrentDirectionFlagCombo->setMinimumWidth(70);
    m_terminalCurrentDirectionFlagCombo->addItem("TA正向", 0);
    m_terminalCurrentDirectionFlagCombo->addItem("TA反向", 1);
    tcLayout->addWidget(m_terminalCurrentDirectionFlagCombo, 1, 1);

    tcLayout->addWidget(new QLabel("A相[Ia]:"), 1, 2);
    m_terminalCurrentACombo = new ChannelComboBox(this);
    m_terminalCurrentACombo->setMinimumHeight(22);
    m_terminalCurrentACombo->setMinimumWidth(comboMinWidth);
    tcLayout->addWidget(m_terminalCurrentACombo, 1, 3);

    tcLayout->addWidget(new QLabel("B相[Ib]:"), 1, 4);
    m_terminalCurrentBCombo = new ChannelComboBox(this);
    m_terminalCurrentBCombo->setMinimumHeight(22);
    m_terminalCurrentBCombo->setMinimumWidth(comboMinWidth);
    tcLayout->addWidget(m_terminalCurrentBCombo, 1, 5);

    tcLayout->addWidget(new QLabel("C相[Ic]:"), 1, 6);
    m_terminalCurrentCCombo = new ChannelComboBox(this);
    m_terminalCurrentCCombo->setMinimumHeight(22);
    m_terminalCurrentCCombo->setMinimumWidth(comboMinWidth);
    tcLayout->addWidget(m_terminalCurrentCCombo, 1, 7);
    tcLayout->setColumnStretch(8, 1);
    terminalVBox->addWidget(terminalCurrentFrame);
    row3Layout->addWidget(terminalGroup, 3);

    // 励磁通道配置（三列布局：零序电压 | 励磁电压 | 励磁电流）
    QGroupBox *excitationGroup = new QGroupBox("励磁通道配置");
    excitationGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *excLayout = new QGridLayout(excitationGroup);
    excLayout->setSpacing(6);
    excLayout->setContentsMargins(10, 6, 10, 6);

    // 零序电压列
    QLabel *zeroSeqTitle = new QLabel("零序电压");
    zeroSeqTitle->setStyleSheet(subTitleStyle);
    excLayout->addWidget(zeroSeqTitle, 0, 0, 1, 2);
    excLayout->addWidget(new QLabel("机端零序电压[3U0]:"), 1, 0);
    m_terminalZeroVoltageCombo = new ChannelComboBox(this);
    m_terminalZeroVoltageCombo->setMinimumHeight(22);
    m_terminalZeroVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_terminalZeroVoltageCombo, 1, 1);
    excLayout->addWidget(new QLabel("纵向零序电压:"), 2, 0);
    m_longitudinalZeroVoltageCombo = new ChannelComboBox(this);
    m_longitudinalZeroVoltageCombo->setMinimumHeight(22);
    m_longitudinalZeroVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_longitudinalZeroVoltageCombo, 2, 1);
    excLayout->addWidget(new QLabel("中性点零序电压:"), 3, 0);
    m_neutralZeroVoltageCombo = new ChannelComboBox(this);
    m_neutralZeroVoltageCombo->setMinimumHeight(22);
    m_neutralZeroVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_neutralZeroVoltageCombo, 3, 1);

    // 励磁电压列
    QLabel *excVoltageTitle = new QLabel("励磁电压");
    excVoltageTitle->setStyleSheet(subTitleStyle);
    excLayout->addWidget(excVoltageTitle, 0, 2, 1, 2);
    excLayout->addWidget(new QLabel("极间励磁电压:"), 1, 2);
    m_interPoleExcitationVoltageCombo = new ChannelComboBox(this);
    m_interPoleExcitationVoltageCombo->setMinimumHeight(22);
    m_interPoleExcitationVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_interPoleExcitationVoltageCombo, 1, 3);
    excLayout->addWidget(new QLabel("正对地励磁电压:"), 2, 2);
    m_positiveGroundExcitationVoltageCombo = new ChannelComboBox(this);
    m_positiveGroundExcitationVoltageCombo->setMinimumHeight(22);
    m_positiveGroundExcitationVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_positiveGroundExcitationVoltageCombo, 2, 3);
    excLayout->addWidget(new QLabel("负对地励磁电压:"), 3, 2);
    m_negativeGroundExcitationVoltageCombo = new ChannelComboBox(this);
    m_negativeGroundExcitationVoltageCombo->setMinimumHeight(22);
    m_negativeGroundExcitationVoltageCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_negativeGroundExcitationVoltageCombo, 3, 3);

    // 励磁电流行
    QLabel *excCurrentTitle = new QLabel("励磁电流");
    excCurrentTitle->setStyleSheet(subTitleStyle);
    excLayout->addWidget(excCurrentTitle, 0, 4, 1, 2);
    excLayout->addWidget(new QLabel("励磁电流:"), 1, 4);
    m_excitationCurrentCombo = new ChannelComboBox(this);
    m_excitationCurrentCombo->setMinimumHeight(22);
    m_excitationCurrentCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_excitationCurrentCombo, 1, 5);
    excLayout->addWidget(new QLabel("零序横差电流:"), 2, 4);
    m_zeroSequenceCrossCurrentCombo = new ChannelComboBox(this);
    m_zeroSequenceCrossCurrentCombo->setMinimumHeight(22);
    m_zeroSequenceCrossCurrentCombo->setMinimumWidth(comboMinWidth);
    excLayout->addWidget(m_zeroSequenceCrossCurrentCombo, 2, 5);
    excLayout->setColumnStretch(6, 1);
    row3Layout->addWidget(excitationGroup, 2);
    mainLayout->addWidget(row3);

    // ========== 中性点配置 ==========
    QGroupBox *neutralGroup = new QGroupBox("中性点配置");
    neutralGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *neutralVBox = new QVBoxLayout(neutralGroup);
    neutralVBox->setSpacing(6);
    neutralVBox->setContentsMargins(10, 6, 10, 6);

    // 分支数选择（单行）
    QFrame *neutralCountFrame = new QFrame;
    neutralCountFrame->setObjectName("nestedFrame");
    neutralCountFrame->setStyleSheet(nestedFrameStyle);
    QHBoxLayout *ncLayout = new QHBoxLayout(neutralCountFrame);
    ncLayout->setSpacing(8);
    ncLayout->setContentsMargins(10, 4, 10, 4);
    ncLayout->addWidget(new QLabel("中性点分支数:"));
    m_neutralBranchCountSpin = new QSpinBox(this);
    m_neutralBranchCountSpin->setRange(0, 3);
    m_neutralBranchCountSpin->setValue(1);
    m_neutralBranchCountSpin->setMinimumHeight(22);
    m_neutralBranchCountSpin->setMinimumWidth(80);
    connect(m_neutralBranchCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &GeneratorConfigDialog::onNeutralBranchCountChanged);
    ncLayout->addWidget(m_neutralBranchCountSpin);
    ncLayout->addStretch();
    neutralVBox->addWidget(neutralCountFrame);

    // 三分支组：外层QVBox按stretch对齐，内层QHBox横排
    QWidget *branchesWidget = new QWidget;
    QVBoxLayout *branchesVLayout = new QVBoxLayout(branchesWidget);
    branchesVLayout->setSpacing(0);
    branchesVLayout->setContentsMargins(0, 0, 0, 0);

    // 三个分支的QHBox容器（每个只有1个分支，宽度固定）
    QWidget *branch1Container = new QWidget;
    QWidget *branch2Container = new QWidget;
    QWidget *branch3Container = new QWidget;
    QHBoxLayout *branch1HLayout = new QHBoxLayout(branch1Container);
    QHBoxLayout *branch2HLayout = new QHBoxLayout(branch2Container);
    QHBoxLayout *branch3HLayout = new QHBoxLayout(branch3Container);
    branch1HLayout->setContentsMargins(0, 0, 0, 0);
    branch2HLayout->setContentsMargins(0, 0, 0, 0);
    branch3HLayout->setContentsMargins(0, 0, 0, 0);

    // 第1分支: stretch=3（与额定参数对齐）
    branchesVLayout->addWidget(branch1Container, 3);
    // spacer: stretch=2（与电抗参数顶部对齐）
    branchesVLayout->addSpacing(10);
    branchesVLayout->addStretch(2);
    // 第2分支: stretch=2（与电抗参数对齐）
    branchesVLayout->addWidget(branch2Container, 2);
    // spacer: stretch=1（与励磁通道顶部对齐）
    branchesVLayout->addSpacing(10);
    branchesVLayout->addStretch(1);
    // 第3分支: stretch=1（与励磁通道对齐）
    branchesVLayout->addWidget(branch3Container, 1);

    // 初始化分支组
    QList<QHBoxLayout *> branchHLists = {branch1HLayout, branch2HLayout, branch3HLayout};
    for (int i = 0; i < 3; ++i) {
        // 单行布局：方向 | 一次额定电流 | 二次额定电流 | A相 | B相 | C相
        QGroupBox *group = new QGroupBox(QString("中性点第%1分支组").arg(i+1));
        group->setStyleSheet(groupBoxStyle);
        QHBoxLayout *layout = new QHBoxLayout(group);
        layout->setSpacing(8);
        layout->setContentsMargins(8, 8, 8, 6);

        QLabel *dirLabel = new QLabel("方向:");
        dirLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        layout->addWidget(dirLabel);
        QComboBox *dirCombo = new QComboBox(this);
        dirCombo->setMinimumHeight(22);
        dirCombo->setMinimumWidth(60);
        dirCombo->addItem("正向", 0);
        dirCombo->addItem("反向", 1);
        layout->addWidget(dirCombo);

        QLabel *pLabel = new QLabel("一次额定电流:");
        pLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        layout->addWidget(pLabel);
        QDoubleSpinBox *primarySpin = new QDoubleSpinBox(this);
        primarySpin->setRange(0, 100000);
        primarySpin->setValue(10000.0);
        primarySpin->setSuffix(" A");
        primarySpin->setMinimumHeight(22);
        primarySpin->setMinimumWidth(70);
        layout->addWidget(primarySpin);

        QLabel *sLabel = new QLabel("二次额定电流:");
        sLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        layout->addWidget(sLabel);
        QDoubleSpinBox *secondarySpin = new QDoubleSpinBox(this);
        secondarySpin->setRange(0, 100);
        secondarySpin->setValue(5.0);
        secondarySpin->setSuffix(" A");
        secondarySpin->setDecimals(3);
        secondarySpin->setMinimumHeight(22);
        secondarySpin->setMinimumWidth(70);
        layout->addWidget(secondarySpin);

        QLabel *aLabel = new QLabel("A相:");
        aLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        layout->addWidget(aLabel);
        ChannelComboBox *aCombo = new ChannelComboBox(this);
        aCombo->setMinimumHeight(22);
        aCombo->setMinimumWidth(comboMinWidth);
        layout->addWidget(aCombo);

        QLabel *bLabel = new QLabel("B相:");
        bLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        layout->addWidget(bLabel);
        ChannelComboBox *bCombo = new ChannelComboBox(this);
        bCombo->setMinimumHeight(22);
        bCombo->setMinimumWidth(comboMinWidth);
        layout->addWidget(bCombo);

        QLabel *cLabel = new QLabel("C相:");
        cLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        layout->addWidget(cLabel);
        ChannelComboBox *cCombo = new ChannelComboBox(this);
        cCombo->setMinimumHeight(22);
        cCombo->setMinimumWidth(comboMinWidth);
        layout->addWidget(cCombo);

        layout->addStretch();
        group->setVisible(false);
        branchHLists[i]->addWidget(group);
        m_neutralBranchWidgets.append(group);
        m_neutralBranchDirectionCombos.append(dirCombo);
        m_neutralBranchACombos.append(aCombo);
        m_neutralBranchBCombos.append(bCombo);
        m_neutralBranchCCombos.append(cCombo);
        m_neutralBranchPrimaryCurrentSpins.append(primarySpin);
        m_neutralBranchSecondaryCurrentSpins.append(secondarySpin);
    }
    neutralVBox->addWidget(branchesWidget);
    mainLayout->addWidget(neutralGroup);

    // ========== 按钮 ==========
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &GeneratorConfigDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &GeneratorConfigDialog::reject);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox);
    buttonLayout->setContentsMargins(10, 4, 10, 4);
    mainLayout->addLayout(buttonLayout);

    // 将容器放入滚动区域
    scrollArea->setWidget(container);
    QVBoxLayout *finalLayout = new QVBoxLayout(this);
    finalLayout->addWidget(scrollArea);
}

void GeneratorConfigDialog::loadChannelComboBoxes()
{
    // 电压通道
    QList<VoltageModuleChannelConfig> voltageChannels = DatabaseManager::instance()->getAllVoltageModuleChannelConfigs();
    auto fillVoltageCombo = [&](QComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : voltageChannels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
            m_voltageChannelMap[display] = ch.id;
        }
    };
    fillVoltageCombo(m_terminalZeroVoltageCombo);
    fillVoltageCombo(m_neutralZeroVoltageCombo);
    fillVoltageCombo(m_longitudinalZeroVoltageCombo);
    fillVoltageCombo(m_interPoleExcitationVoltageCombo);
    fillVoltageCombo(m_positiveGroundExcitationVoltageCombo);
    fillVoltageCombo(m_negativeGroundExcitationVoltageCombo);
    fillVoltageCombo(m_terminalVoltageACombo);
    fillVoltageCombo(m_terminalVoltageBCombo);
    fillVoltageCombo(m_terminalVoltageCCombo);

    // 电流通道
    QList<CurrentModuleChannelConfig> currentChannels = DatabaseManager::instance()->getAllCurrentModuleChannelConfigs();
    auto fillCurrentCombo = [&](QComboBox *combo) {
        combo->clear();
        combo->addItem("无", -1);
        for (const auto &ch : currentChannels) {
            QString display = QString("%1 (%2)").arg(ch.channelName).arg(ch.phase);
            combo->addItem(display, ch.id);
            m_currentChannelMap[display] = ch.id;
        }
    };
    fillCurrentCombo(m_zeroSequenceCrossCurrentCombo);
    fillCurrentCombo(m_excitationCurrentCombo);
    fillCurrentCombo(m_terminalCurrentACombo);
    fillCurrentCombo(m_terminalCurrentBCombo);
    fillCurrentCombo(m_terminalCurrentCCombo);

    for (int i = 0; i < 3; ++i) {
        fillCurrentCombo(m_neutralBranchACombos[i]);
        fillCurrentCombo(m_neutralBranchBCombos[i]);
        fillCurrentCombo(m_neutralBranchCCombos[i]);
    }
}

void GeneratorConfigDialog::onNeutralBranchCountChanged(int count)
{
    // 防御性检查：确保列表已初始化
    if (m_neutralBranchWidgets.size() < 3) {
        qWarning() << "GeneratorConfigDialog::onNeutralBranchCountChanged: widgets not initialized";
        return;
    }
    for (int i = 0; i < 3; ++i) {
        m_neutralBranchWidgets[i]->setVisible(i < count);
    }
}

void GeneratorConfigDialog::accept()
{
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "警告", "发电机名称不能为空！");
        return;
    }
    if (m_primaryVoltageSpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "额定电压必须大于0！");
        return;
    }
    if (m_ratedCapacitySpin->value() <= 0) {
        QMessageBox::warning(this, "警告", "额定容量必须大于0！");
        return;
    }
    QDialog::accept();
}

QVariantMap GeneratorConfigDialog::getData() const
{
    QVariantMap data;
    data["id"] = m_configId;
    data["component_id"] = m_componentId;
    data["name"] = m_nameEdit->text().trimmed();
    data["category"] = m_categoryCombo->currentText();
    data["primary_voltage"] = m_primaryVoltageSpin->value();
    data["rated_capacity"] = m_ratedCapacitySpin->value();
    data["power_factor"] = m_powerFactorSpin->value();
    data["excitation_voltage"] = m_excitationVoltageSpin->value();
    data["rotor_current"] = m_rotorCurrentSpin->value();
    data["rotor_shunt_secondary"] = m_rotorShuntSecondarySpin->value();
    data["frequency"] = m_frequencySpin->value();
    data["no_load_excitation_voltage"] = m_noLoadExcitationVoltageSpin->value();
    data["terminal_current_direction"] = m_terminalCurrentDirectionCombo->currentData().toInt();
    data["excitation_type"] = m_excitationTypeCombo->currentText();

    auto getSelectedId = [](QComboBox* combo) { return combo ? combo->currentData().toInt() : -1; };
    data["terminal_zero_voltage_channel_id"] = getSelectedId(m_terminalZeroVoltageCombo);
    data["neutral_zero_voltage_channel_id"] = getSelectedId(m_neutralZeroVoltageCombo);
    data["longitudinal_zero_voltage_channel_id"] = getSelectedId(m_longitudinalZeroVoltageCombo);
    data["zero_sequence_cross_current_channel_id"] = getSelectedId(m_zeroSequenceCrossCurrentCombo);
    data["inter_pole_excitation_voltage_channel_id"] = getSelectedId(m_interPoleExcitationVoltageCombo);
    data["positive_ground_excitation_voltage_channel_id"] = getSelectedId(m_positiveGroundExcitationVoltageCombo);
    data["negative_ground_excitation_voltage_channel_id"] = getSelectedId(m_negativeGroundExcitationVoltageCombo);
    data["excitation_current_channel_id"] = getSelectedId(m_excitationCurrentCombo);
    data["terminal_voltage_a_channel_id"] = getSelectedId(m_terminalVoltageACombo);
    data["terminal_voltage_b_channel_id"] = getSelectedId(m_terminalVoltageBCombo);
    data["terminal_voltage_c_channel_id"] = getSelectedId(m_terminalVoltageCCombo);
    data["terminal_current_direction_flag"] = m_terminalCurrentDirectionFlagCombo->currentData().toInt();
    data["terminal_current_a_channel_id"] = getSelectedId(m_terminalCurrentACombo);
    data["terminal_current_b_channel_id"] = getSelectedId(m_terminalCurrentBCombo);
    data["terminal_current_c_channel_id"] = getSelectedId(m_terminalCurrentCCombo);

    data["neutral_branch_count"] = m_neutralBranchCountSpin->value();

    // 防御性检查：确保列表已初始化
    if (m_neutralBranchDirectionCombos.size() >= 3 &&
        m_neutralBranchACombos.size() >= 3 &&
        m_neutralBranchBCombos.size() >= 3 &&
        m_neutralBranchCCombos.size() >= 3 &&
        m_neutralBranchPrimaryCurrentSpins.size() >= 3 &&
        m_neutralBranchSecondaryCurrentSpins.size() >= 3) {
        for (int i = 0; i < 3; ++i) {
            data[QString("branch%1_direction").arg(i+1)] = m_neutralBranchDirectionCombos[i]->currentData().toInt();
            data[QString("branch%1_a_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchACombos[i]);
            data[QString("branch%1_b_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchBCombos[i]);
            data[QString("branch%1_c_channel_id").arg(i+1)] = getSelectedId(m_neutralBranchCCombos[i]);
            data[QString("branch%1_primary_current").arg(i+1)] = m_neutralBranchPrimaryCurrentSpins[i]->value();
            data[QString("branch%1_secondary_current").arg(i+1)] = m_neutralBranchSecondaryCurrentSpins[i]->value();
        }
    } else {
        qWarning() << "GeneratorConfigDialog::getData: branch combos not properly initialized";
    }

    data["xd"] = m_xdSpin->value();
    data["xq"] = m_xqSpin->value();
    data["xs"] = m_xsSpin->value();
    data["xd_prime"] = m_xdPrimeSpin->value();

    return data;
}

void GeneratorConfigDialog::setData(const QVariantMap &data)
{
    // 防御性检查：确保数据有效
    if (data.isEmpty()) {
        qWarning() << "GeneratorConfigDialog::setData: received empty data map";
        return;
    }

    m_configId = data.value("id").toInt();
    m_componentId = data.value("component_id").toInt();
    m_nameEdit->setText(data.value("name").toString());
    m_categoryCombo->setCurrentText(data.value("category").toString());
    m_primaryVoltageSpin->setValue(data.value("primary_voltage").toDouble());
    m_ratedCapacitySpin->setValue(data.value("rated_capacity").toDouble());
    m_powerFactorSpin->setValue(data.value("power_factor").toDouble());
    m_excitationVoltageSpin->setValue(data.value("excitation_voltage").toDouble());
    m_rotorCurrentSpin->setValue(data.value("rotor_current").toDouble());
    m_rotorShuntSecondarySpin->setValue(data.value("rotor_shunt_secondary").toDouble());
    m_frequencySpin->setValue(data.value("frequency").toDouble());
    m_noLoadExcitationVoltageSpin->setValue(data.value("no_load_excitation_voltage").toDouble());

    int dir = data.value("terminal_current_direction").toInt();
    int idx = m_terminalCurrentDirectionCombo->findData(dir);
    if (idx >= 0) m_terminalCurrentDirectionCombo->setCurrentIndex(idx);
    m_excitationTypeCombo->setCurrentText(data.value("excitation_type").toString());

    auto setComboById = [](QComboBox* combo, int id) {
        if (id <= 0) combo->setCurrentIndex(0);
        else {
            int idx = combo->findData(id);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);
        }
    };
    setComboById(m_terminalZeroVoltageCombo, data.value("terminal_zero_voltage_channel_id").toInt());
    setComboById(m_neutralZeroVoltageCombo, data.value("neutral_zero_voltage_channel_id").toInt());
    setComboById(m_longitudinalZeroVoltageCombo, data.value("longitudinal_zero_voltage_channel_id").toInt());
    setComboById(m_zeroSequenceCrossCurrentCombo, data.value("zero_sequence_cross_current_channel_id").toInt());
    setComboById(m_interPoleExcitationVoltageCombo, data.value("inter_pole_excitation_voltage_channel_id").toInt());
    setComboById(m_positiveGroundExcitationVoltageCombo, data.value("positive_ground_excitation_voltage_channel_id").toInt());
    setComboById(m_negativeGroundExcitationVoltageCombo, data.value("negative_ground_excitation_voltage_channel_id").toInt());
    setComboById(m_excitationCurrentCombo, data.value("excitation_current_channel_id").toInt());
    setComboById(m_terminalVoltageACombo, data.value("terminal_voltage_a_channel_id").toInt());
    setComboById(m_terminalVoltageBCombo, data.value("terminal_voltage_b_channel_id").toInt());
    setComboById(m_terminalVoltageCCombo, data.value("terminal_voltage_c_channel_id").toInt());

    int flag = data.value("terminal_current_direction_flag").toInt();
    idx = m_terminalCurrentDirectionFlagCombo->findData(flag);
    if (idx >= 0) m_terminalCurrentDirectionFlagCombo->setCurrentIndex(idx);
    setComboById(m_terminalCurrentACombo, data.value("terminal_current_a_channel_id").toInt());
    setComboById(m_terminalCurrentBCombo, data.value("terminal_current_b_channel_id").toInt());
    setComboById(m_terminalCurrentCCombo, data.value("terminal_current_c_channel_id").toInt());

    // 防御性检查：确保中性分支数在有效范围内
    int branchCount = qBound(0, data.value("neutral_branch_count").toInt(), 3);
    m_neutralBranchCountSpin->setValue(branchCount);

    // 确保列表已初始化
    if (m_neutralBranchWidgets.size() < 3 || m_neutralBranchDirectionCombos.size() < 3) {
        qWarning() << "GeneratorConfigDialog::setData: branch widgets not properly initialized";
        return;
    }

    for (int i = 0; i < 3; ++i) {
        setComboById(m_neutralBranchDirectionCombos[i], data.value(QString("branch%1_direction").arg(i+1)).toInt());
        setComboById(m_neutralBranchACombos[i], data.value(QString("branch%1_a_channel_id").arg(i+1)).toInt());
        setComboById(m_neutralBranchBCombos[i], data.value(QString("branch%1_b_channel_id").arg(i+1)).toInt());
        setComboById(m_neutralBranchCCombos[i], data.value(QString("branch%1_c_channel_id").arg(i+1)).toInt());
        if (i < m_neutralBranchPrimaryCurrentSpins.size())
            m_neutralBranchPrimaryCurrentSpins[i]->setValue(data.value(QString("branch%1_primary_current").arg(i+1)).toDouble());
        if (i < m_neutralBranchSecondaryCurrentSpins.size())
            m_neutralBranchSecondaryCurrentSpins[i]->setValue(data.value(QString("branch%1_secondary_current").arg(i+1)).toDouble());
    }

    m_xdSpin->setValue(data.value("xd").toDouble());
    m_xqSpin->setValue(data.value("xq").toDouble());
    m_xsSpin->setValue(data.value("xs").toDouble());
    m_xdPrimeSpin->setValue(data.value("xd_prime").toDouble());

    for (auto combo : qAsConst(m_neutralBranchACombos)) combo->resetFilter();
    for (auto combo : qAsConst(m_neutralBranchBCombos)) combo->resetFilter();
    for (auto combo : qAsConst(m_neutralBranchCCombos)) combo->resetFilter();
    m_terminalVoltageACombo->resetFilter();
    m_terminalVoltageBCombo->resetFilter();
    m_terminalVoltageCCombo->resetFilter();
    m_terminalZeroVoltageCombo->resetFilter();
    m_neutralZeroVoltageCombo->resetFilter();
    m_longitudinalZeroVoltageCombo->resetFilter();
    m_zeroSequenceCrossCurrentCombo->resetFilter();
    m_interPoleExcitationVoltageCombo->resetFilter();
    m_positiveGroundExcitationVoltageCombo->resetFilter();
    m_negativeGroundExcitationVoltageCombo->resetFilter();
    m_excitationCurrentCombo->resetFilter();
    m_terminalCurrentACombo->resetFilter();
    m_terminalCurrentBCombo->resetFilter();
    m_terminalCurrentCCombo->resetFilter();
}
