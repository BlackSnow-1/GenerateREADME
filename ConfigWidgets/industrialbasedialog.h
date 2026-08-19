#ifndef INDUSTRIALBASEDIALOG_H
#define INDUSTRIALBASEDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QScreen>
#include <QGuiApplication>
#include <QApplication>
#include <QFontDatabase>

/**
 * @brief IndustrialStyleSheet 工业风格样式表
 *        提供统一的深色工业风格CSS
 */
class IndustrialStyleSheet {
public:
    static QString getMainStyle() {
        return R"(
            /* 全局样式 */
            QDialog {
                background-color: #1a1f2e;
                color: #ffffff;
                font-family: "Microsoft YaHei UI", "PingFang SC", "WenQuanYi Micro Hei", sans-serif;
                font-size: 13px;
            }

            /* 标签样式 */
            QLabel {
                color: #b0b8cc;
                background-color: transparent;
            }

            QLabel[heading="true"] {
                color: #ffffff;
                font-size: 14px;
                font-weight: 600;
            }

            /* 输入框样式 */
            QLineEdit,
            QSpinBox,
            QDoubleSpinBox {
                background-color: #2d3548;
                border: 1px solid #3d4559;
                border-radius: 3px;
                padding: 6px 10px;
                color: #ffffff;
                selection-background-color: #4a90d9;
                min-height: 24px;
            }

            QLineEdit:focus,
            QSpinBox:focus,
            QDoubleSpinBox:focus {
                border: 1px solid #4a90d9;
            }

            QLineEdit:read-only,
            QSpinBox:read-only,
            QDoubleSpinBox:read-only {
                background-color: #1a1f2e;
                color: #b0b8cc;
            }

            QLineEdit:disabled,
            QSpinBox:disabled,
            QDoubleSpinBox:disabled {
                background-color: #252b3d;
                color: #5a6175;
                border-color: #2d3548;
            }

            /* SpinBox 箭头按钮 */
            QSpinBox::up-button,
            QDoubleSpinBox::up-button {
                border-left: 1px solid #3d4559;
                background: #2d3548;
                width: 20px;
            }
            QSpinBox::down-button,
            QDoubleSpinBox::down-button {
                border-left: 1px solid #3d4559;
                background: #2d3548;
                width: 20px;
            }
            QSpinBox::up-button:hover,
            QDoubleSpinBox::up-button:hover,
            QSpinBox::down-button:hover,
            QDoubleSpinBox::down-button:hover {
                background: #3d4559;
            }

            /* 下拉框样式 */
            QComboBox {
                background-color: #2d3548;
                border: 1px solid #3d4559;
                border-radius: 3px;
                padding: 6px 10px;
                color: #ffffff;
                min-height: 24px;
            }

            QComboBox:hover {
                border: 1px solid #4a90d9;
            }

            QComboBox:focus {
                border: 1px solid #4a90d9;
            }

            QComboBox::drop-down {
                border: none;
                width: 24px;
            }

            QComboBox::down-arrow {
                image: none;
                border-left: 5px solid transparent;
                border-right: 5px solid transparent;
                border-top: 6px solid #b0b8cc;
                margin-right: 8px;
            }

            QComboBox QAbstractItemView {
                background-color: #2d3548;
                border: 1px solid #4a90d9;
                selection-background-color: #4a90d9;
                color: #ffffff;
                outline: none;
                padding: 4px;
            }

            /* 分组框样式 */
            QGroupBox {
                background-color: #252b3d;
                border: 1px solid #3d4559;
                border-radius: 5px;
                margin-top: 14px;
                padding-top: 20px;
                padding-bottom: 12px;
                font-size: 14px;
                font-weight: 600;
                color: #ffffff;
            }

            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                left: 12px;
                padding: 0 10px;
                background-color: #252b3d;
            }

            /* 表格样式 */
            QTableWidget,
            QTableView {
                background-color: #1a1f2e;
                alternate-background-color: #252b3d;
                border: 1px solid #3d4559;
                gridline-color: #3d4559;
                selection-background-color: #4a90d9;
                color: #ffffff;
                border-radius: 3px;
            }

            QTableWidget::item,
            QTableView::item {
                padding: 6px;
            }

            QTableWidget::item:selected,
            QTableView::item:selected {
                background-color: #4a90d9;
                color: #ffffff;
            }

            QHeaderView::section {
                background-color: #252b3d;
                color: #ffffff;
                padding: 8px;
                border: none;
                border-right: 1px solid #3d4559;
                border-bottom: 2px solid #4a90d9;
                font-weight: 600;
            }

            QHeaderView::section:hover {
                background-color: #2d3548;
            }

            /* 复选框样式 */
            QCheckBox {
                color: #ffffff;
                spacing: 8px;
            }

            QCheckBox::indicator {
                width: 18px;
                height: 18px;
                border: 2px solid #3d4559;
                border-radius: 3px;
                background-color: #2d3548;
            }

            QCheckBox::indicator:checked {
                border-color: #4a90d9;
                background-color: #4a90d9;
            }

            QCheckBox::indicator:hover {
                border-color: #4a90d9;
            }

            /* 滚动条样式 */
            QScrollBar:vertical {
                background-color: #1a1f2e;
                width: 12px;
                margin: 0;
            }

            QScrollBar::handle:vertical {
                background-color: #3d4559;
                border-radius: 6px;
                min-height: 30px;
            }

            QScrollBar::handle:vertical:hover {
                background-color: #4a90d9;
            }

            QScrollBar::add-line:vertical,
            QScrollBar::sub-line:vertical {
                height: 0;
            }

            QScrollBar:horizontal {
                background-color: #1a1f2e;
                height: 12px;
                margin: 0;
            }

            QScrollBar::handle:horizontal {
                background-color: #3d4559;
                border-radius: 6px;
                min-width: 30px;
            }

            QScrollBar::handle:horizontal:hover {
                background-color: #4a90d9;
            }

            /* 工具提示 */
            QToolTip {
                background-color: #2d3548;
                color: #ffffff;
                border: 1px solid #4a90d9;
                padding: 5px;
                border-radius: 3px;
            }
        )";
    }

    // 主按钮样式类名
    static QString primaryButtonClass() {
        return "primaryButton";
    }

    // 次按钮样式类名
    static QString secondaryButtonClass() {
        return "secondaryButton";
    }

    // 危险按钮样式类名
    static QString dangerButtonClass() {
        return "dangerButton";
    }

    static QString getButtonStyleSheet() {
        return R"(
            /* 主按钮 */
            QPushButton.primaryButton,
            QPushButton[class="primaryButton"] {
                background-color: #4a90d9;
                border: none;
                border-radius: 4px;
                padding: 10px 24px;
                color: #ffffff;
                font-weight: 500;
                min-width: 100px;
            }

            QPushButton.primaryButton:hover,
            QPushButton[class="primaryButton"]:hover {
                background-color: #5a9fe9;
            }

            QPushButton.primaryButton:pressed,
            QPushButton[class="primaryButton"]:pressed {
                background-color: #3a80c9;
            }

            QPushButton.primaryButton:disabled,
            QPushButton[class="primaryButton"]:disabled {
                background-color: #5a6175;
                color: #8a9199;
            }

            /* 次按钮 */
            QPushButton.secondaryButton,
            QPushButton[class="secondaryButton"] {
                background-color: #2d3548;
                border: 1px solid #3d4559;
                border-radius: 4px;
                padding: 10px 24px;
                color: #b0b8cc;
                min-width: 100px;
            }

            QPushButton.secondaryButton:hover,
            QPushButton[class="secondaryButton"]:hover {
                background-color: #3d4559;
                color: #ffffff;
            }

            /* 危险按钮 */
            QPushButton.dangerButton,
            QPushButton[class="dangerButton"] {
                background-color: #e74c3c;
                border: none;
                border-radius: 4px;
                padding: 10px 24px;
                color: #ffffff;
                min-width: 100px;
            }

            QPushButton.dangerButton:hover,
            QPushButton[class="dangerButton"]:hover {
                background-color: #f75c4c;
            }

            /* 默认按钮（未设置类名） */
            QPushButton {
                background-color: #2d3548;
                border: 1px solid #3d4559;
                border-radius: 4px;
                padding: 10px 24px;
                color: #ffffff;
                min-width: 100px;
            }

            QPushButton:hover {
                background-color: #3d4559;
            }

            QPushButton:pressed {
                background-color: #252b3d;
            }
        )";
    }

    // 通道类型颜色
    struct ChannelColors {
        static QString voltage() { return "#f1c40f"; }   // 黄色 - 电压
        static QString current() { return "#00bcd4"; }    // 青色 - 电流
        static QString digital() { return "#4caf50"; }    // 绿色 - 数字量
        static QString zeroSequence() { return "#e91e63"; } // 粉色 - 零序
    };
};

/**
 * @brief IndustrialBaseDialog 工业风格基础对话框类
 *        所有配置对话框应继承此类
 */
class IndustrialBaseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit IndustrialBaseDialog(QWidget *parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags())
        : QDialog(parent, f)
    {
        // 设置窗口基础属性
        setWindowFlags(Qt::Dialog | Qt::WindowCloseButtonHint);
        setModal(true);

        // 应用基础样式
        setStyleSheet(IndustrialStyleSheet::getMainStyle());

        // 设置中文字体
        setupFont();
    }

    virtual ~IndustrialBaseDialog() {}

protected:
    // 设置中文字体支持
    void setupFont() {
        QStringList fonts = {
            "Microsoft YaHei UI",
            "PingFang SC",
            "WenQuanYi Micro Hei",
            "Source Han Sans CN",
            "Ubuntu"
        };

        for (const QString &font : fonts) {
            QFont f(font, 13);
            if (QFontDatabase::addApplicationFont(f.toString()) >= 0) {
                setFont(f);
                break;
            }
        }
    }

    // 创建标准标题标签
    QLabel* createTitleLabel(const QString &text) {
        QLabel *label = new QLabel(text, this);
        label->setProperty("heading", true);
        label->setStyleSheet("QLabel { color: #ffffff; font-size: 16px; font-weight: bold; padding: 8px 0; }");
        return label;
    }

    // 创建标准分组框
    QGroupBox* createGroupBox(const QString &title, QWidget *parent = nullptr) {
        QGroupBox *box = new QGroupBox(title, parent ? parent : this);
        box->setStyleSheet(R"(
            QGroupBox {
                background-color: #252b3d;
                border: 1px solid #3d4559;
                border-radius: 5px;
                margin-top: 12px;
                padding-top: 20px;
                padding-bottom: 10px;
                font-size: 13px;
                font-weight: 600;
                color: #ffffff;
            }
            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                left: 10px;
                padding: 0 8px;
                background-color: #252b3d;
            }
        )");
        return box;
    }

    // 创建子分组框
    QGroupBox* createSubGroupBox(const QString &title, QWidget *parent = nullptr) {
        QGroupBox *box = new QGroupBox(title, parent ? parent : this);
        box->setStyleSheet(R"(
            QGroupBox {
                background-color: #2d3548;
                border: 1px solid #3d4559;
                border-radius: 4px;
                margin-top: 8px;
                padding: 8px;
                font-size: 12px;
                color: #b0b8cc;
            }
            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                left: 8px;
                padding: 0 6px;
                background-color: #2d3548;
                color: #b0b8cc;
            }
        )");
        return box;
    }

    // 创建标准标签
    QLabel* createLabel(const QString &text, QWidget *parent = nullptr) {
        QLabel *label = new QLabel(text, parent ? parent : this);
        label->setStyleSheet("QLabel { color: #b0b8cc; }");
        return label;
    }

    // 创建必填标记
    QLabel* createRequiredMark() {
        QLabel *mark = new QLabel("<span style='color: #e74c3c;'>*</span>", this);
        return mark;
    }

    // 创建标准输入框
    QLineEdit* createLineEdit(QWidget *parent = nullptr) {
        QLineEdit *edit = new QLineEdit(parent ? parent : this);
        edit->setPlaceholderText("请输入...");
        return edit;
    }

    // 创建整数输入框
    QSpinBox* createSpinBox(QWidget *parent = nullptr) {
        QSpinBox *spin = new QSpinBox(parent ? parent : this);
        spin->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        return spin;
    }

    // 创建浮点数输入框
    QDoubleSpinBox* createDoubleSpinBox(QWidget *parent = nullptr) {
        QDoubleSpinBox *spin = new QDoubleSpinBox(parent ? parent : this);
        spin->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        spin->setDecimals(3);
        return spin;
    }

    // 创建下拉框
    QComboBox* createComboBox(QWidget *parent = nullptr) {
        QComboBox *combo = new QComboBox(parent ? parent : this);
        combo->setStyleSheet(R"(
            QComboBox {
                background-color: #2d3548;
                border: 1px solid #3d4559;
                border-radius: 3px;
                padding: 6px 10px;
                color: #ffffff;
                min-height: 24px;
            }
            QComboBox:hover {
                border: 1px solid #4a90d9;
            }
            QComboBox:focus {
                border: 1px solid #4a90d9;
            }
            QComboBox::down-arrow {
                border-left: 5px solid transparent;
                border-right: 5px solid transparent;
                border-top: 6px solid #b0b8cc;
                margin-right: 8px;
            }
            QComboBox QAbstractItemView {
                background-color: #2d3548;
                border: 1px solid #4a90d9;
                selection-background-color: #4a90d9;
                color: #ffffff;
            }
        )");
        return combo;
    }

    // 创建主按钮
    QPushButton* createPrimaryButton(const QString &text, QWidget *parent = nullptr) {
        QPushButton *btn = new QPushButton(text, parent ? parent : this);
        btn->setObjectName("primaryButton");
        btn->setStyleSheet(IndustrialStyleSheet::getButtonStyleSheet());
        return btn;
    }

    // 创建次按钮
    QPushButton* createSecondaryButton(const QString &text, QWidget *parent = nullptr) {
        QPushButton *btn = new QPushButton(text, parent ? parent : this);
        btn->setObjectName("secondaryButton");
        btn->setStyleSheet(IndustrialStyleSheet::getButtonStyleSheet());
        return btn;
    }

    // 创建危险按钮
    QPushButton* createDangerButton(const QString &text, QWidget *parent = nullptr) {
        QPushButton *btn = new QPushButton(text, parent ? parent : this);
        btn->setObjectName("dangerButton");
        btn->setStyleSheet(IndustrialStyleSheet::getButtonStyleSheet());
        return btn;
    }

    // 创建通道选择下拉框（带颜色标注）
    QComboBox* createChannelComboBox(const QString &channelType, QWidget *parent = nullptr) {
        QComboBox *combo = createComboBox(parent);

        // 根据通道类型设置提示颜色
        QString color;
        if (channelType == "U" || channelType == "电压") {
            color = IndustrialStyleSheet::ChannelColors::voltage();
        } else if (channelType == "I" || channelType == "电流") {
            color = IndustrialStyleSheet::ChannelColors::current();
        } else if (channelType == "D" || channelType == "数字量") {
            color = IndustrialStyleSheet::ChannelColors::digital();
        } else if (channelType == "0" || channelType == "零序") {
            color = IndustrialStyleSheet::ChannelColors::zeroSequence();
        }

        if (!color.isEmpty()) {
            combo->setToolTip(QString("<span style='color: %1;'>●</span> %2通道").arg(color).arg(channelType));
        }

        return combo;
    }

    // 显示成功消息
    void showSuccess(const QString &message) {
        QMessageBox::information(this, "操作成功", message);
    }

    // 显示错误消息
    void showError(const QString &message) {
        QMessageBox::warning(this, "操作失败", message);
    }

    // 显示确认对话框
    bool showConfirm(const QString &message) {
        return QMessageBox::question(this, "确认", message,
                                     QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes;
    }

    // 居中显示对话框
    void centerOnScreen() {
        QRect screenGeometry = QGuiApplication::primaryScreen()->geometry();
        int x = (screenGeometry.width() - width()) / 2;
        int y = (screenGeometry.height() - height()) / 2;
        move(x, y);
    }

    // 标记数据已修改（窗口标题加*）
    void setDataModified(bool modified) {
        QString title = windowTitle();
        if (modified) {
            if (!title.endsWith(" *")) {
                setWindowTitle(title + " *");
            }
        } else {
            if (title.endsWith(" *")) {
                setWindowTitle(title.left(title.length() - 2));
            }
        }
    }

    bool isDataModified() const {
        return windowTitle().endsWith(" *");
    }

signals:
    void dataSaved();       // 数据保存信号
    void dataCancelled();   // 数据取消信号

protected:
    // 子类应重写此方法进行验证
    virtual bool validateInput() { return true; }

    // 子类应重写此方法初始化数据
    virtual void initData() {}

    // 子类应重写此方法保存数据
    virtual bool saveData() { return true; }

    // 子类应重写此方法设置UI
    virtual void setupUI() = 0;

    // 子类应重写此方法连接信号槽
    virtual void setupConnections() {}

    // 检查输入是否为空
    bool isEmpty(const QString &text) const {
        return text.trimmed().isEmpty();
    }

    // 显示字段验证错误
    void showValidationError(QLineEdit *edit, const QString &message) {
        edit->setStyleSheet(R"(
            QLineEdit {
                background-color: #2d3548;
                border: 2px solid #e74c3c;
                border-radius: 3px;
                padding: 6px 10px;
                color: #ffffff;
            }
        )");
        edit->setToolTip(message);
        edit->setFocus();
    }

    // 清除验证状态
    void clearValidationError(QLineEdit *edit) {
        edit->setStyleSheet("");
        edit->setToolTip("");
    }
};

#endif // INDUSTRIALBASEDIALOG_H
