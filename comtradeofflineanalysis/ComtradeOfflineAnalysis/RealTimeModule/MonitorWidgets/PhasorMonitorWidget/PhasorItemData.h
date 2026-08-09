#pragma once

#include <QString>
#include <QColor>

// 单条相量/序量数据结构
struct PhasorItemData {
    QString name;             // 名称，如 "UA - (05)" 或 "U1"
    double rms = 0.0;         // 有效值
    double angle = 0.0;       // 相角 (度)
    QColor color = Qt::white; // 绘图颜色
};