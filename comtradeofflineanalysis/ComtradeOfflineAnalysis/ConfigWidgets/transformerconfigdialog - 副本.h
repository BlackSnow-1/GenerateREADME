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
#include <QSignalBlocker>
#include <QKeyEvent>
#include <QEvent>
#include <QListView>
#include <QLineEdit>
#include <QResizeEvent>
#include <QShowEvent>
#include "../Database/databasemanager.h"
#include "generatorconfigdialog.h"

class TransformerConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TransformerConfigDialog(QWidget *parent = nullptr);
    QVariantMap getData() const;
    void setData(const QVariantMap &data);

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void accept() override;
    void onTypeChanged(const QString &type);
    void onWindingTypeChanged(const QString &type);
    void onHvBranchCountChanged(int count);
    void onMvBranchCountChanged(int count);
    void onLvBranchCountChanged(int count);

private:
    void setupUI();
    void loadChannelComboBoxes();
    void createHvBranchGroups(int count);
    void createMvBranchGroups(int count);
    void createLvBranchGroups(int count);
    void updateVisibilityBasedOnType();
    void syncRatedGroupWidth();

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
    ChannelComboBox *m_hvZeroSeqCurrentCombo;
    ChannelComboBox *m_hvGapZeroSeqCurrentCombo;
    ChannelComboBox *m_hvZeroSeqVoltageCombo;
    ChannelComboBox *m_hvVoltageACombo;
    ChannelComboBox *m_hvVoltageBCombo;
    ChannelComboBox *m_hvVoltageCCombo;
    QWidget *m_hvBranchGroupWidget;
    QVBoxLayout *m_hvBranchLayout;
    struct BranchControls {
        QComboBox *directionCombo;
        ChannelComboBox *channelACombo;
        ChannelComboBox *channelBCombo;
        ChannelComboBox *channelCCombo;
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
    ChannelComboBox *m_mvZeroSeqCurrentCombo;
    ChannelComboBox *m_mvGapZeroSeqCurrentCombo;
    ChannelComboBox *m_mvZeroSeqVoltageCombo;
    ChannelComboBox *m_mvVoltageACombo;
    ChannelComboBox *m_mvVoltageBCombo;
    ChannelComboBox *m_mvVoltageCCombo;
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
    ChannelComboBox *m_lvZeroSeqCurrentCombo;
    ChannelComboBox *m_lvGapZeroSeqCurrentCombo;
    ChannelComboBox *m_lvZeroSeqVoltageCombo;
    ChannelComboBox *m_lvVoltageACombo;
    ChannelComboBox *m_lvVoltageBCombo;
    ChannelComboBox *m_lvVoltageCCombo;
    QWidget *m_lvBranchGroupWidget;
    QVBoxLayout *m_lvBranchLayout;
    QList<BranchControls> m_lvBranches;
    QList<QWidget*> m_lvBranchGroups;

    int m_componentId = -1;
    int m_configId = -1;
    QString m_frameStyle;  // 二级分组Frame样式
    QGroupBox *m_ratedGroupForWidthSync = nullptr;
    QGroupBox *m_basicGroupForWidthSync = nullptr;
};

#endif // TRANSFORMERCONFIGDIALOG_H
