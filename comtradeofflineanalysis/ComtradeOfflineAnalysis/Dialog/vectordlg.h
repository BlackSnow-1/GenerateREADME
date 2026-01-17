#ifndef VECTORDLG_H
#define VECTORDLG_H

#include <QWidget>
#include "Dialog/vectorchart.h"
#include "DrawDefinition.h"
#include <QPushButton>
#include <QComboBox>
#include <QTableWidget>
#include <QGroupBox>
#include <QCheckBox>
#include <QTableWidgetItem>
#include <QGroupBox>
#include <QToolButton>
class VectorTable
{
public:
    VectorTable();
    QCheckBox *m_pBox;
    QTableWidgetItem m_Item[4];
    void SetItem(int index,const QString& str);
    void SetItem(const QStringList &strList);
};
class VectorResultUnit
{
public:
    int chn;//通道
    double xr;//实部
    double xi;//虚部
    double r;//半径
    double val;//值
    double ang;//角度
    QString strUU;//单位
    VectorResultUnit()
    {
        chn =r=xr=xi=val=ang = 0;
        strUU.clear();
    }
};

class VectorDlg : public QWidget
{
    Q_OBJECT
public:
    explicit VectorDlg(ComtradeInfo *pInfo,bool ps, QWidget *parent = nullptr);
    QStringList m_strChnList;
    void SetAll(QStringList &list);
    void SetMaxVal();
    QPushButton *m_pHideBtn;
private:
    ComtradeInfo *m_pInfo;
    QPushButton *m_pChooseChn;

    QComboBox *m_pBox;
    QCheckBox *m_pT2Chk;

    VectorChart *m_pL;
    QTableWidget *m_pTableL;
    QToolButton *m_pBtnL[6];
    QGroupBox *m_pLGrp;

    VectorChart *m_pR;
    QTableWidget *m_pTableR;
    QToolButton *m_pBtnR[6];
    QGroupBox *m_pRGrp;
    void SetTable(int LorR);//QTableWidget * table,QList<VectorTable>& list);
    int SetList(QStringList &list);
    void GetValue(int LorR);//0 L 1 R
    void CorrectVal(int index,QList<VectorResultUnit> &list);//修正数据
    void RefreshTable(QList<VectorResultUnit>& rst,QList<VectorTable>& table);
    void ShowChart(QList<VectorResultUnit> &rstList,QList<VectorUnit> &l1,QList<VectorUnit> &l2,VectorChart *pChart,bool newList);
    int m_nPS;
    int m_lT;
    int m_rT;
    QList<int>  m_ChnList;
    float m_MaxVal;
    QList<VectorResultUnit> m_ChnRstListL;
    QList<VectorResultUnit> m_ChnRstListR;
    QList<VectorTable> m_TableListL;
    QList<VectorTable> m_TableListR;
    QList<VectorUnit> m_L1;
    QList<VectorUnit> m_L2;
    QList<VectorUnit> m_R1;
    QList<VectorUnit> m_R2;
public slots:
    void slotCheckBox(int c);
    void slotBtnSelectChn();
    void slotBoxChanged(int index);
    void slotT2ChkBox(int c);
    void slotLT(int);
    void slotRT(int);
    void slotPS(bool);
    void slotBtnHide();
    void slotDockCloseBtn();
signals:
    void closeSignal();
    void hidelistSignal(int,QList<int>&);
};

#endif // VECTORDLG_H
