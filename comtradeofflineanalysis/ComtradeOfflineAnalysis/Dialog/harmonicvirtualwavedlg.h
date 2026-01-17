#ifndef HARMONICVIRTUALWAVEDLG_H
#define HARMONICVIRTUALWAVEDLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QLabel>
#include <QCheckBox>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>

class HarmonicVirtualWaveDlg : public QDialog
{
    Q_OBJECT
public:
    HarmonicVirtualWaveDlg(const QString &strName,int max);
    int m_Index;
    int m_Harm;
    QString m_rtStrName;
private:
    QString m_strName;
    QCheckBox *m_pChk;
    QLineEdit *m_pLineEdt;
    QSpinBox *m_pSpinBox;
    QComboBox *m_pComboBox;
    QString m_strItem[3];
public slots:
    void slotBox(int index);
    void slotChk(int);
    void slotBtnOK();
    void slotBtnCancel();
};

#endif // HARMONICVIRTUALWAVEDLG_H
