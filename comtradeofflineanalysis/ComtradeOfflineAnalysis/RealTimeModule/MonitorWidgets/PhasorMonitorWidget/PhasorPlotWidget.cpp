//
// Created by HP on 2026/8/9.
//
#include "PhasorPlotWidget.h"
#include <QPainter>
#include <QtMath>

PhasorPlotWidget::PhasorPlotWidget(QWidget *parent) : QWidget(parent) {
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
}

void PhasorPlotWidget::setPhasors(const QVector<PhasorItemData> &phasors) {
    m_phasors = phasors;
    update();
}

void PhasorPlotWidget::setMaxMagnitude(double maxVal) {
    m_maxMagnitude = (maxVal > 0 ? maxVal : 10.0);
    update();
}

void PhasorPlotWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 1. 填充黑色背景
    painter.fillRect(rect(), Qt::black);

    int w = width();
    int h = height();
    QPointF center(w / 2.0, h / 2.0);
    // 留出边距，用于绘制量程刻度文字（本例未绘制，建议留出）
    double radius = qMin(w, h) / 2.0 - 30; // 留出 30px 边距
    if (radius <= 0) return;

    painter.save();
    painter.translate(center);

    // 2. 绘制极坐标同心圆网格 (4个环，改为更淡的绿色)
    painter.setPen(QPen(QColor(0, 80, 0), 1, Qt::DotLine));
    int numCircles = 4;
    for (int i = 1; i <= numCircles; ++i) {
        double r = radius * i / numCircles;
        painter.drawEllipse(QPointF(0, 0), r, r);
    }

    // 3. 绘制十字十字准线
    painter.setPen(QPen(QColor(100, 100, 100), 1, Qt::SolidLine));
    painter.drawLine(QPointF(-radius, 0), QPointF(radius, 0)); // X 轴 (0 度)
    painter.drawLine(QPointF(0, -radius), QPointF(0, radius)); // Y 轴 (90 度)

    // 4. 绘制最新的一个相量向量 (去掉循环，只绘制最新一个点)

    if (m_phasors.isEmpty()) {
        painter.restore();
        return; // 没有数据，直接返回
    }

    // *** 修复重大Bug 提醒 ***
    // 必须在你的数据解析函数 (如 processPhasor) 中将 item.rms 和 item.angle 的赋值纠正过来。
    // 截图中的 r 为负数，是因为输入了原本是角度的负值。
    // rms (幅值) 必须是正数。

    // 获取最新的一个点
    const auto &item = m_phasors.back();

    const double lengthRatio = item.rms / m_maxMagnitude;
    // 去掉此截断，让 processPhasor 中的 maxMagnitude 自适应逻辑发挥作用
    // if (lengthRatio > 1.0) lengthRatio = 1.0;
    const double r = lengthRatio * radius;

    // 如果 item.angle 本来就是弧度，则用下面这一行，去掉上面的转换：
    double rad = item.angle;

    // 极坐标转直角坐标 (电力系统逆时针为正，Qt的Y轴向下，故 sin 取反)
    double x = r * qCos(rad);// 弧度
    double y = -r * qSin(rad);

    // 绘制向量线 (专业设置)
    painter.setPen(QPen(item.color, 2, Qt::SolidLine, Qt::RoundCap)); // 使用圆角线帽
    painter.drawLine(QPointF(0, 0), QPointF(x, y));

    // 绘制专业箭头 (添加箭头逻辑)
    if (r > 10.0) { // 向量足够长才绘制箭头
        double arrowLen = 12.0; // 箭头臂长度
        double arrowAngle = 30.0 * M_PI / 180.0; // 箭头臂与线段夹角 (弧度)

        // 箭头尖端
        QPointF headPoint(x, y);

        // 计算向量的角度 (弧度)
        double lineAngle = qAtan2(y, x);

        // 计算两个箭头臂的端点坐标
        QPointF arrowP1 = headPoint - QPointF(arrowLen * qCos(lineAngle - arrowAngle), arrowLen * qSin(lineAngle - arrowAngle));
        QPointF arrowP2 = headPoint - QPointF(arrowLen * qCos(lineAngle + arrowAngle), arrowLen * qSin(lineAngle + arrowAngle));

        // 绘制箭头臂
        painter.drawLine(headPoint, arrowP1);
        painter.drawLine(headPoint, arrowP2);

        // 绘制箭头尖端的点 (或者填充箭头，这取决于你的喜好)
        painter.setBrush(item.color);
        painter.drawEllipse(headPoint, 3, 3);
    } else {
        // 如果长度太短，只绘制一个点
        painter.setBrush(item.color);
        painter.drawEllipse(QPointF(x, y), 3, 3);
    }

    painter.restore();
}