#pragma once

#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>
#include <QVector>
#include "PhasorItemData.h"
#include "PhasorPlotWidget.h"


class PhasorMonitorWidget : public QWidget {
    Q_OBJECT
public:
    explicit PhasorMonitorWidget(QWidget *parent = nullptr);

    // 核心接口：外部更新数据时直接调用
    void updateMonitorData(const QVector<PhasorItemData> &phasors, 
                           const QVector<PhasorItemData> &sequences, 
                           double maxMagnitude = 5.0) const;

private:
    void setupUI();

    static void initTableStyle(QTableWidget *table, const QStringList &headers);

private:
    // 控制组件指针
    QPushButton *m_btnPhaseSeq = nullptr;
    QComboBox *m_comboAngleType = nullptr;
    QPushButton *m_btnRange = nullptr;

    // 显示组件指针
    PhasorPlotWidget *m_plotWidget = nullptr;
    QTableWidget *m_tablePhasor = nullptr;
    QTableWidget *m_tableSequence = nullptr;
};
