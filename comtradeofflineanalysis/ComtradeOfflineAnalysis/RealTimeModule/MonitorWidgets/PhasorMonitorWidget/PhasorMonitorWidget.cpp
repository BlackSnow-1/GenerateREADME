//
// Created by HP on 2026/8/9.
//
#include "PhasorMonitorWidget.h"
#include "PhasorPlotWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QTableWidget>
#include <QHeaderView>

PhasorMonitorWidget::PhasorMonitorWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
}

void PhasorMonitorWidget::setupUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    // --- 第一部分：顶部控制栏 ---
    auto *topBarLayout = new QHBoxLayout();

    m_btnPhaseSeq = new QPushButton("-相序-", this);

    // 将按钮完全禁用（变灰、不响应鼠标悬停和点击）
    // TODO : 进行 正相序 和 负相序 支持
    m_btnPhaseSeq->setEnabled(false);

    m_comboAngleType = new QComboBox(this);
    m_comboAngleType->addItems({"相对相角", "绝对相角"});

    m_btnRange = new QPushButton("设置幅度范围", this);

    topBarLayout->addWidget(m_btnPhaseSeq);
    topBarLayout->addWidget(m_comboAngleType);
    topBarLayout->addStretch();
    topBarLayout->addWidget(m_btnRange);

    mainLayout->addLayout(topBarLayout);

    // --- 第二部分：左右主分割区域 ---
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    mainLayout->addWidget(splitter, 1);

    // 左侧：相量图
    m_plotWidget = new PhasorPlotWidget(splitter);
    splitter->addWidget(m_plotWidget);

    // 右侧：上下双表格容器
    auto *rightContainer = new QWidget(splitter);
    auto *rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(4);

    // 右上：相量数据表
    m_tablePhasor = new QTableWidget(this);
    initTableStyle(m_tablePhasor, {"编号", "相量名称", "有效值(RMS)", "相角(rad)"});
    rightLayout->addWidget(m_tablePhasor);

    // 右下：序量数据表
    m_tableSequence = new QTableWidget(this);
    initTableStyle(m_tableSequence, {"编号", "序量名称", "有效值(RMS)", "相角(rad)"});
    rightLayout->addWidget(m_tableSequence);

    splitter->addWidget(rightContainer);
    splitter->setStretchFactor(0, 5); // 左侧图表比例
    splitter->setStretchFactor(1, 4); // 右侧表格比例
}

void PhasorMonitorWidget::initTableStyle(QTableWidget *table, const QStringList &headers) {
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setShowGrid(true);
}

void PhasorMonitorWidget::updateMonitorData(const QVector<PhasorItemData> &phasors,
                                            const QVector<PhasorItemData> &sequences,
                                            double maxMagnitude) const {
    // 1. 更新左侧相量图
    m_plotWidget->setMaxMagnitude(maxMagnitude);
    m_plotWidget->setPhasors(phasors);

    // 2. 填充右上表格
    m_tablePhasor->setRowCount(phasors.size());
    for (int i = 0; i < phasors.size(); ++i) {
        const auto &item = phasors[i];
        QString unit = item.type == PhasorType::Current ? " A" : " V";
        m_tablePhasor->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
        m_tablePhasor->setItem(i, 1, new QTableWidgetItem(item.name));
        m_tablePhasor->setItem(i, 2, new QTableWidgetItem(QString::number(item.rms, 'f', 3) + unit));
        m_tablePhasor->setItem(i, 3, new QTableWidgetItem(QString::number(item.angle, 'f', 2)));
    }

    // 3. 填充右下表格 序量名称
    m_tableSequence->setRowCount(sequences.size());
    for (int i = 0; i < sequences.size(); ++i) {
        const auto &item = sequences[i];
        QString unit = item.type == PhasorType::Current ? " A" : " V";
        m_tableSequence->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
        m_tableSequence->setItem(i, 1, new QTableWidgetItem(item.name));
        m_tableSequence->setItem(i, 2, new QTableWidgetItem(QString::number(item.rms, 'f', 3) + unit));
        m_tableSequence->setItem(i, 3, new QTableWidgetItem(QString::number(item.angle, 'f', 2)));
    }
}
