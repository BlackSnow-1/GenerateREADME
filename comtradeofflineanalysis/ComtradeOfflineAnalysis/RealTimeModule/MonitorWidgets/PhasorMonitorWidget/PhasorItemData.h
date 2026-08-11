#pragma once

#include <QString>
#include <QColor>


// 定义相量类型，用于区分电压和电流
enum class PhasorType {
    Voltage, // 电压
    Current  // 电流
};

// 单条相量/序量数据结构
struct PhasorItemData {
    QString name;             // 名称，如 "UA - (05)" 或 "U1"
    double rms = 0.0;         // 有效值
    double angle = 0.0;       // 相角 (度)
    QColor color = Qt::white; // 绘图颜色
    PhasorType type = PhasorType::Voltage; // 标识：区分是电压还是电流，默认电压
};