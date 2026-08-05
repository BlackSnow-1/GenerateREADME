#ifndef IMPEDANCESELCHN1DLG_H
#define IMPEDANCESELCHN1DLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
class ImpedanceSelChn1Dlg : public QDialog
{
    Q_OBJECT
public:
    ImpedanceSelChn1Dlg(ComtradeInfo *pInfo,QStringList &listV,QStringList &listA1,QStringList &listA2,QStringList &listA3,double *pVal,int *pChk);
    QStringList m_ListV;
    QStringList m_ListA1;
    QStringList m_ListA2;
    QStringList m_ListA3;
    double m_Val[4]{};// R1  jX1   R0  jX0
    int m_Chk[3]{};//A1 A2 A3 Countercurrent
private:
    ComtradeInfo *m_pInfo;
    QComboBox *m_pBoxV[3]{};
    QComboBox *m_pBoxA1[3]{};
    QComboBox *m_pBoxA2[3]{};
    QComboBox *m_pBoxA3[3]{};
    QLineEdit *m_pEdit[4]{};
    QCheckBox *m_pChkA[3]{};
    void AddItems(QComboBox **pBox,int index);
    void CheckList(QComboBox **pBox,QStringList &list);
public slots:
    void slotComBoxV(int);
    void slotComBoxA1(int);
    void slotComBoxA2(int);
    void slotComBoxA3(int);
    void slotChkA1(int);
    void slotChkA2(int);
    void slotChkA3(int);
    void slotBtnOK();
    void slotBtnCancel();
};

#endif // IMPEDANCESELCHN1DLG_H
