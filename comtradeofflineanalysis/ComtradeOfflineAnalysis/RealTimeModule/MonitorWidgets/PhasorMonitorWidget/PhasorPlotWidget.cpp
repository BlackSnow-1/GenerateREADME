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
    double radius = qMin(w, h) / 2.0 - 30; // 留出 30px 边距
    if (radius <= 0) return;

    painter.save();
    painter.translate(center);

    // 2. 绘制极坐标同心圆网格 (4个环)
    painter.setPen(QPen(QColor(0, 100, 0), 1, Qt::SolidLine));
    int numCircles = 4;
    for (int i = 1; i <= numCircles; ++i) {
        double r = radius * i / numCircles;
        painter.drawEllipse(QPointF(0, 0), r, r);
    }

    // 3. 绘制十字十字准线
    painter.setPen(QPen(QColor(120, 120, 120), 1, Qt::SolidLine));
    painter.drawLine(QPointF(-radius, 0), QPointF(radius, 0));
    painter.drawLine(QPointF(0, -radius), QPointF(0, radius));

    // 4. 绘制所有相量向量
    for (const auto &item : m_phasors) {
        double lengthRatio = item.rms / m_maxMagnitude;
        if (lengthRatio > 1.0) lengthRatio = 1.0;
        double r = lengthRatio * radius;

        // 极坐标转直角坐标 (电力系统逆时针为正，Qt的Y轴向下，故 sin 取反)
        double rad = qDegreesToRadians(item.angle);
        double x = r * qCos(rad);
        double y = -r * qSin(rad);

        painter.setPen(QPen(item.color, 2));
        painter.drawLine(QPointF(0, 0), QPointF(x, y));

        painter.setBrush(item.color);
        painter.drawEllipse(QPointF(x, y), 3, 3);
    }

    painter.restore();
}