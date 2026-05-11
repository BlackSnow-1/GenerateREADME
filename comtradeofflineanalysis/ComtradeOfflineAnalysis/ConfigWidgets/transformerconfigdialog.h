#ifndef TRANSFORMERCONFIGDIALOG_H
#define TRANSFORMERCONFIGDIALOG_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QGroupBox>
#include <QScrollArea>
#include <QMessageBox>
#include <QTimer>
#include <QFrame>
#include "../Database/databasemanager.h"

class TransformerConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TransformerConfigDialog(QWidget *parent = nullptr);
    QVariantMap getData() const;
    void setData(const QVariantMap &data);

private slots:
    void accept() override;
    void onTypeChanged(const QString &type);
    void onWindingTypeChanged(const QString &type);
    void onHvBranchCountChanged(int count);
    void onMvBranchCountChanged(int count);
    void onLvBranchCountChanged(int count);

private:
    void setupUI();
    void loadCurrentChannelComboBoxes();
    void loadVoltageChannelComboBoxes();
    void createHvBranchGroups(int count);
    void createMvBranchGroups(int count);
    void createLvBranchGroups(int count);
    void updateVisibilityBasedOnType();

    // 基本控件
    QLineEdit *m_nameEdit;
    QComboBox *m_typeCombo;
    QComboBox *m_windingCombo;
    QDoubleSpinBox *m_ratedCapacitySpin;

    // 高压侧
    QDoubleSpinBox *m_hvPrimaryVoltageSpin;
    QDoubleSpinBox *m_hvPrimaryCurrentSpin;
    QDoubleSpinBox *m_hvSecondaryCurrentSpin;
    QSpinBox *m_hvBranchCountSpin;
    QComboBox *m_hvConnectionCombo;
    QComboBox *m_hvZeroSeqCurrentCombo;
    QComboBox *m_hvGapZeroSeqCurrentCombo;
    QComboBox *m_hvZeroSeqVoltageCombo;
    QComboBox *m_hvVoltageACombo;
    QComboBox *m_hvVoltageBCombo;
    QComboBox *m_hvVoltageCCombo;
    QWidget *m_hvBranchGroupWidget;
    QVBoxLayout *m_hvBranchLayout;
    struct BranchControls {
        QComboBox *directionCombo;
        QComboBox *channelACombo;
        QComboBox *channelBCombo;
        QComboBox *channelCCombo;
        QDoubleSpinBox *primaryCurrentSpin;
        QDoubleSpinBox *secondaryCurrentSpin;
    };
    QList<BranchControls> m_hvBranches;
    QList<QWidget*> m_hvBranchGroups;

    // 中压侧
    QFrame *m_mvGroup;  // 中压侧分组容器（使用Frame代替GroupBox以统一风格）
    QDoubleSpinBox *m_mvPrimaryVoltageSpin;
    QDoubleSpinBox *m_mvPrimaryCurrentSpin;
    QDoubleSpinBox *m_mvSecondaryCurrentSpin;
    QSpinBox *m_mvBranchCountSpin;
    QComboBox *m_mvConnectionCombo;
    QComboBox *m_mvZeroSeqCurrentCombo;
    QComboBox *m_mvGapZeroSeqCurrentCombo;
    QComboBox *m_mvZeroSeqVoltageCombo;
    QComboBox *m_mvVoltageACombo;
    QComboBox *m_mvVoltageBCombo;
    QComboBox *m_mvVoltageCCombo;
    QWidget *m_mvBranchGroupWidget;
    QVBoxLayout *m_mvBranchLayout;
    QList<BranchControls> m_mvBranches;
    QList<QWidget*> m_mvBranchGroups;
    QLabel *m_mvZeroSeqCurrentLabel;
    QLabel *m_mvGapZeroSeqCurrentLabel;
    QLabel *m_mvZeroSeqVoltageLabel;
    // 高压侧标签
    QLabel *m_hvZeroSeqCurrentLabel;
    QLabel *m_hvGapZeroSeqCurrentLabel;
    QLabel *m_hvZeroSeqVoltageLabel;

    // 低压侧标签
    QLabel *m_lvZeroSeqCurrentLabel;
    QLabel *m_lvGapZeroSeqCurrentLabel;
    QLabel *m_lvZeroSeqVoltageLabel;

    // 低压侧
    QDoubleSpinBox *m_lvPrimaryVoltageSpin;
    QDoubleSpinBox *m_lvPrimaryCurrentSpin;
    QDoubleSpinBox *m_lvSecondaryCurrentSpin;
    QSpinBox *m_lvBranchCountSpin;
    QComboBox *m_lvConnectionCombo;
    QComboBox *m_lvZeroSeqCurrentCombo;
    QComboBox *m_lvGapZeroSeqCurrentCombo;
    QComboBox *m_lvZeroSeqVoltageCombo;
    QComboBox *m_lvVoltageACombo;
    QComboBox *m_lvVoltageBCombo;
    QComboBox *m_lvVoltageCCombo;
    QWidget *m_lvBranchGroupWidget;
    QVBoxLayout *m_lvBranchLayout;
    QList<BranchControls> m_lvBranches;
    QList<QWidget*> m_lvBranchGroups;

    int m_componentId = -1;
    int m_configId = -1;
    QString m_frameStyle;  // 二级分组Frame样式
};

#endif // TRANSFORMERCONFIGDIALOG_H
