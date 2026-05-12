#ifndef SYSTEMCONFIGWIDGET_H
#define SYSTEMCONFIGWIDGET_H

#include <QWidget>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QGroupBox>
#include <QLabel>

class ConfigModel;  // 前向声明

class SystemConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SystemConfigWidget(QWidget *parent = nullptr);

private:
    void setupUI();
    void loadCurrentConfig();

    // 槽函数
    void onSaveClicked();
    void onResetClicked();
    void onLoadClicked();
    void onBrowsePathClicked();

    QLineEdit *m_configNameEdit;
    QSpinBox *m_abSegmentSamplingFreqSpin;
    QSpinBox *m_aSectionRecordingTimeSpin;
    QSpinBox *m_bSectionRecordingTimeSpin;
    QSpinBox *m_steadyStateSamplingFreqSpin;
    QSpinBox *m_steadyStateRecordingTimeSpin;
    QLineEdit *m_comtradeFilePathEdit;

    QPushButton *m_saveButton;
    QPushButton *m_resetButton;
    QPushButton *m_loadButton;

    ConfigModel *m_configModel = nullptr;
};

#endif // SYSTEMCONFIGWIDGET_H
