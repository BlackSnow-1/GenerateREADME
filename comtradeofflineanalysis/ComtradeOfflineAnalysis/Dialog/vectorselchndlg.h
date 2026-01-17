#ifndef VECTORSELCHNDLG_H
#define VECTORSELCHNDLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QTableWidget>
#include <QPushButton>
#include <QListWidgetItem>
class VectorSelChnDlg : public QDialog
{
    Q_OBJECT
public:
    VectorSelChnDlg(ComtradeInfo *pInfo,const QStringList &list);
    ComtradeInfo *m_pInfo;
    QTableWidget *m_pL;
    QTableWidget *m_pR;
    void SetTableL();
    void SetTableR();
    QPushButton *m_pBtn[4];
    QStringList m_selList;

public slots:
    void slotTableDoubleClickedL(int row,int column);
    void slotTableDoubleClickedR(int row,int column);
    void slotReChooseAllBtn();
    void slotMoveUp();
    void slotOK();
    void slotCancel();
};

#endif // VECTORSELCHNDLG_H
