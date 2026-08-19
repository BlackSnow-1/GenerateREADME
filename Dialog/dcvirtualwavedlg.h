#ifndef DCVIRTUALWAVEDLG_H
#define DCVIRTUALWAVEDLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QLabel>
#include <QCheckBox>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
class DCVirtualWaveDlg : public QDialog
{
    Q_OBJECT
public:
    DCVirtualWaveDlg(const QString &strName);
    QString m_rtStrName;
private:
    QString m_strName;
    QCheckBox *m_pChk;
    QLineEdit *m_pLineEdt;
public slots:
    void slotChk(int);
    void slotBtnOK();
    void slotBtnCancel();
};

#endif // DCVIRTUALWAVEDLG_H
