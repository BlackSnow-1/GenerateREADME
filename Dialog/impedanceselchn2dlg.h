#ifndef IMPEDANCESELCHN2DLG_H
#define IMPEDANCESELCHN2DLG_H
#include <QDialog>
#include "DrawDefinition.h"
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
class ImpedanceSelChn2Dlg : public QDialog
{
    Q_OBJECT
public:
    ImpedanceSelChn2Dlg(ComtradeInfo *pInfo,QStringList &listV,QStringList &listA1,QStringList &listA2,QStringList &listA3);
    QStringList m_ListV;
    QStringList m_ListA1;
    QStringList m_ListA2;
    QStringList m_ListA3;
private:
    ComtradeInfo *m_pInfo;
    QComboBox *m_pBoxV[3];
    QComboBox *m_pBoxA1[3];
    QComboBox *m_pBoxA2[3];
    QComboBox *m_pBoxA3[3];
    void AddItems(QComboBox **pBox,int index);
    void CheckList(QComboBox **pBox,QStringList &list);
public slots:
    void slotComBoxV(int);
    void slotComBoxA1(int);
    void slotComBoxA2(int);
    void slotComBoxA3(int);
    void slotBtnOK();
    void slotBtnCancel();
};

#endif // IMPEDANCESELCHN2DLG_H
