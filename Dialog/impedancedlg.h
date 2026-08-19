#ifndef IMPEDANCEDLG_H
#define IMPEDANCEDLG_H

#include <QWidget>
#include "DrawDefinition.h"
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <QCheckBox>
#include <QTableWidget>
#include "Dialog/impedancechart.h"
#include <QTableWidgetItem>
#include <QToolButton>
#include <QMenu>
#include <QTimer>
#include <QToolButton>
//class ImpedanceTableRow
//{
//public:
//    ImpedanceTableRow();
//    QCheckBox *m_pBox;
//    QTableWidgetItem *m_pItem[3];
//    void CallMemory();
//    void SetItem(int index,const QString& str);
//    void SetColor(QColor col,QColor colbak=Qt::white);
//};

class ImpedanceDlg : public QWidget
{
    Q_OBJECT
public:
    explicit ImpedanceDlg(ComtradeInfo *pInfo,bool nPS,QWidget *parent = nullptr);
    QPushButton *m_pHideBtn;
private:
    ComtradeInfo *m_pInfo;
    int m_nPS;
    QMenu *m_pMenu;
    ImpedanceChart *m_pChart;
    QTableWidget *m_pTable1;
    QTableWidget *m_pTable2;
    int m_CurShow;
    QList<int> m_ChnList;
    //SEL1
    QStringList m_strListV1;
    QStringList m_strListA11;
    QStringList m_strListA12;
    QStringList m_strListA13;
    double m_Val[4]{};
    int m_nChk[3]{};
    bool m_startShow;
    int m_stT;
    int m_endT;
    //SEL2
    QStringList m_strListV2;
    QStringList m_strListA21;
    QStringList m_strListA22;
    QStringList m_strListA23;
    int m_lT;
    int m_rT;
    QList<ImpedanceUnit> m_RstList;
    QTimer *m_pTimer;
    QSpinBox *m_pSpinBox1;
    QSpinBox *m_pSpinBox2;
    QToolButton *m_pPlay;//
//    QPushButton *m_pPause;//
    QPushButton *m_pRePlay{};
//    ImpedanceTableRow m_Row[3];
    void RefreshTable1();
    void SetTable2(QStringList &list1,QStringList &list2,QStringList &list3,QStringList &list4);
    bool GetResult();
    void GetChnList(QStringList &listV,QStringList &listA1,QStringList &listA2,QStringList &listA3);
public slots:
    void slotChooseObjectBtn();
    void slotHideBtn();//隐藏
    void slotBoundaryBtn();//边界设置
    void slotZoomIn();
    void slotZoomOut();
    void slotZoomR();
    void slotRowCheck();
    void slotAction1();
    void slotAction2();
    void slotLT(int T);
    void slotRT(int T);
    void slotPS(int);
    void slotPlay(bool);
    void slotPause();
    void slotReplay();
    void slotTimerOut();
    void slotBtnHide();
    void slotDockCloseBtn();
signals:
    void signalZoomIn();
    void signalZoomOut();
    void signalZoomR();
    void signalReLT(int);
    void signalReRT(int);
    void hidelistSignal(int,QList<int>&);
};

#endif // IMPEDANCEDLG_H
