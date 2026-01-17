#ifndef LABELINFODLG_H
#define LABELINFODLG_H

#include <QWidget>
#include "DrawDefinition.h"
#include <QTableWidget>
#include <QPushButton>
#include <QCheckBox>

class LabelInfoDlg : public QWidget
{
    Q_OBJECT
public:
    explicit LabelInfoDlg(ComtradeInfo *pInfo,QWidget *parent = nullptr);

private:
    ComtradeInfo *m_pInfo;
    QTableWidget *m_pTable;
    int m_T;
    int m_rT;
    void SetTable();
public slots:
    void slotChk(int state);
    void slotBtnAdd();
    void slotBtnAdd2();
    void slotBtnModify();
    void slotBtnDel();
    void slotTableClicked(int row,int column);
    void slotTableDoubleClicked(int row,int column);
    void slotlT(int T);
    void slotrT(int T);
signals:
    void updateWave();
};

#endif // LABELINFODLG_H
