#pragma once

#include <QWidget>
#include <QVector>
#include "PhasorItemData.h"

class PhasorPlotWidget : public QWidget {
    Q_OBJECT // 继承 QWidget 的类建议加上该宏
public:
    explicit PhasorPlotWidget(QWidget *parent = nullptr);

    // 设置并刷新相量数据
    void setPhasors(const QVector<PhasorItemData> &phasors);

    // 设置幅度最大值（用于外圈圆的归一化缩放）
    void setMaxMagnitude(double maxVal);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<PhasorItemData> m_phasors;
    double m_maxMagnitude = 5.0; // 默认最大幅值基准
};