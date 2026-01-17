#ifndef SYSTEMCONFIGWIDGET_H
#define SYSTEMCONFIGWIDGET_H

#include <QWidget>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QGroupBox>
#include <QLabel>

class SystemConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SystemConfigWidget(QWidget *parent = nullptr);

private:
    void setupUI();

    QLineEdit *m_configNameEdit;
    QSpinBox *m_abSegmentSamplingFreqSpin;
    QSpinBox *m_aSectionRecordingTimeSpin;
    QSpinBox *m_bSectionRecordingTimeSpin;
    QSpinBox *m_steadyStateSamplingFreqSpin;
    QSpinBox *m_steadyStateRecordingTimeSpin;

    QPushButton *m_saveButton;
    QPushButton *m_resetButton;
};

#endif // SYSTEMCONFIGWIDGET_H
