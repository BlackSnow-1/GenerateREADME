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
    void loadCurrentConfig();  // 公开供回滚后刷新使用

private:
    void setupUI();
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
