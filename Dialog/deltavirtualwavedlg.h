#ifndef DELTAVIRTUALWAVEDLG_H
#define DELTAVIRTUALWAVEDLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QLabel>
#include <QCheckBox>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>

class DeltaVirtualWaveDlg : public QDialog
{
    Q_OBJECT
public:
    DeltaVirtualWaveDlg(const QString &strName);
    int m_Index;

    QString m_rtStrName;
private:
    QString m_strName;
    QCheckBox *m_pChk;
    QLineEdit *m_pLineEdt;
    QComboBox *m_pBox;
public slots:
    void slotBox(int index);
    void slotChk(int);
    void slotBtnOK();
    void slotBtnCancel();

};

#endif // DELTAVIRTUALWAVEDLG_H
