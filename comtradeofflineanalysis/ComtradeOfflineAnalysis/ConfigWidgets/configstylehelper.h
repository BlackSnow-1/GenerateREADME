#ifndef CONFIGSTYLEHELPER_H
#define CONFIGSTYLEHELPER_H

#include <QString>

class ConfigStyleHelper
{
public:
    // 表格样式 - 解决最后一列太长的问题
    static const QString &tableStyle() {
        static QString style = R"(
            QTableView {
                alternate-background-color: #F5F9FF;
                gridline-color: #D0D8E8;
                border: 1px solid #C0C8D8;
            }
            QTableView::item:selected {
                background-color: #3A7FCC;
                color: white;
            }
            QTableView::item:hover {
                background-color: #E8F0FC;
            }
            QHeaderView::section {
                background-color: #E8EEF7;
                color: #333333;
                font-weight: bold;
                padding: 4px;
                border: 1px solid #C0C8D8;
                border-left: none;
                border-top: none;
            }
            QHeaderView::section:first {
                border-left: 1px solid #C0C8D8;
            }
        )";
        return style;
    }

    // 按钮样式
    static const QString &buttonStyle() {
        static QString style = R"(
            QPushButton {
                min-width: 80px;
                min-height: 28px;
                padding: 4px 12px;
                border: 1px solid #A0A8B8;
                border-radius: 4px;
                background-color: #F5F5F5;
                color: #333333;
            }
            QPushButton:hover {
                background-color: #E0E8F0;
                border-color: #7090A8;
            }
            QPushButton:pressed {
                background-color: #D0D8E0;
            }
            QPushButton:disabled {
                background-color: #F0F0F0;
                color: #A0A0A0;
            }
        )";
        return style;
    }

    // 主按钮样式（保存等重要操作）
    static const QString &primaryButtonStyle() {
        static QString style = R"(
            QPushButton {
                min-width: 80px;
                min-height: 28px;
                padding: 4px 12px;
                border: 1px solid #3A7FCC;
                border-radius: 4px;
                background-color: #4A8FE0;
                color: white;
                font-weight: bold;
            }
            QPushButton:hover {
                background-color: #3A7FCC;
            }
            QPushButton:pressed {
                background-color: #2A6FB0;
            }
            QPushButton:disabled {
                background-color: #A0A8B8;
                border-color: #A0A8B8;
            }
        )";
        return style;
    }

    // GroupBox样式
    static const QString &groupBoxStyle() {
        static QString style = R"(
            QGroupBox {
                font-weight: bold;
                font-size: 13px;
                border: 1px solid #A0A8B8;
                border-radius: 6px;
                margin-top: 12px;
                padding-top: 10px;
                padding-bottom: 8px;
                background-color: #FAFBFD;
            }
            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                left: 12px;
                padding: 0 6px;
                color: #2A4A6A;
            }
        )";
        return style;
    }

    // 输入框样式
    static const QString &lineEditStyle() {
        static QString style = R"(
            QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {
                border: 1px solid #B0B8C8;
                border-radius: 3px;
                padding: 4px 6px;
                background-color: white;
            }
            QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
                border: 1px solid #3A7FCC;
            }
        )";
        return style;
    }

    // 列宽设置辅助 - 计算合适的总宽度
    // 返回值：推荐的最小窗口宽度
    static int calculateMinWidth(const QList<int> &columnWidths) {
        int total = 20; // 基本边距
        for (int w : columnWidths) {
            total += w;
        }
        return total;
    }
};

#endif // CONFIGSTYLEHELPER_H
