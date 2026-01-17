#ifndef SEQUENCEDLG_H
#define SEQUENCEDLG_H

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
#include <QToolButton>>
class SequenceUnit
{
public:
    QString strSeq;
    int chn;//通道
    double xr;//实部
    double xi;//虚部
    double r;//半径
    double val;//值
    double ang;//角度
    QString strUU;//单位
    SequenceUnit()
    {
        chn =xr=xi=val=ang =r= 0;
        strUU.clear();
        strSeq.clear();
    }
};

class SequenceTableRow
{
public:
    SequenceTableRow();
    QCheckBox *m_pBox;
    QTableWidgetItem m_Item[5];
    void SetItem(int index,const QString& str);
    void SetItem(const QStringList &strList);
};
class SequenceTableGrp
{
public:
    enum SequenceItem {L1=0,L2,L0};
    SequenceTableRow grp[3];
};

class SequenceGrp
{
public:
    enum SequenceItem {L1=0,L2,L0};
    bool bcal;
    SequenceUnit grp[3];
    SequenceGrp(){
        bcal =false;
    }
    void clear()
    {
        bcal = false;
    }
};

class SequenceDlg : public QWidget
{
    Q_OBJECT
public:
    explicit SequenceDlg(ComtradeInfo *pInfo,bool ps,QWidget *parent = nullptr);
    QStringList m_strChnListV;
    QStringList m_strChnListA;
    void SetAll(QStringList &listV,QStringList &listA);
    QPushButton *m_pHideBtn;
private:
    ComtradeInfo *m_pInfo;
    QPushButton *m_pChooseChn;
//    QComboBox *m_pBox;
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
    void SetMaxVal();
    int SetList(QStringList &listV,QStringList &listA);
    void GetValue(int LorR);//0 L 1 R
    void GetValueVA(int num,int T,QList<int>& chnListVA,SequenceGrp &grpVA);
    void RefreshTable(SequenceGrp *pRstGrp,SequenceTableGrp *pTableGrp);
    void ShowChart(SequenceGrp *pRstGrp,QList<VectorUnit> &l1,QList<VectorUnit> &l2,VectorChart *pChart,bool newList);
    int m_nPS;
    int m_lT;
    int m_rT;
    float m_MaxVal;
    QList<int>  m_ChnList;
    QList<int> m_ChnListV;
    QList<int> m_ChnListA;
    SequenceGrp m_SeqRstL[2];//0 V 1 A
    SequenceGrp m_SeqRstR[2];//0 V 1 A
    SequenceTableGrp m_TableGrpL[2];//0 V 1 A
    SequenceTableGrp m_TableGrpR[2];//0 V 1 A
    QList<VectorUnit> m_L1;
    QList<VectorUnit> m_L2;
    QList<VectorUnit> m_R1;
    QList<VectorUnit> m_R2;
public slots:
    void slotCheckBox(int c);
    void slotBtnSelectChn();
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

#endif // SEQUENCEDLG_H
