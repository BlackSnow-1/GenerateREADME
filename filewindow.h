#ifndef FILEWINDOW_H
#define FILEWINDOW_H

#include <QMainWindow>
#include "globaldefinition.h"
#include "DrawDefinition.h"
#include "Dialog/hadlg.h"
#include <QDockWidget>
#include <QAction>
#include <QEvent>
#include "wavewidget.h"
#include "waveinfowidget.h"
#include "Dialog/vectordlg.h"
#include "Dialog/sequencedlg.h"
#include "Dialog/impedancedlg.h"
#include "Dialog/statuseventlistdlg.h"
#include "Dialog/useralgorithmdlg.h"
#include "Dialog/hasinglechndlg.h"
#include "Dialog/labelinfodlg.h"

class MyDockWidget:public QDockWidget
{
    Q_OBJECT
public:
    MyDockWidget(const QString& titName,QWidget *parent = nullptr);
    void closeEvent(QCloseEvent *event);
//     bool event(QEvent *event);
signals:
    void closeSignal();
};
class FileWindow : public QMainWindow
{
    Q_OBJECT
public:
    enum DockIndex {
            DockNone =0,
            DockVector,
            DockSequence,
            DockHarmonious,
            DockImpedance,
            DockStatus,
            DockUserAlgor,
            DockHarmSingle,
            DockLabelInfo
    };
    enum WindowType {
        FileWindowType,
        ConfigWindowType
    };
    explicit FileWindow(ComtradeInfo *pComtradeInfo,QWidget *parent = nullptr);
    // 添加类型标识
    WindowType windowType() const { return FileWindowType; }

    void keyPressEvent(QKeyEvent *e);
    void SetDockState(bool isShow);
    void NewDialog();
    QString m_strFileName;
    void closeEvent(QCloseEvent *event);
private:
    bool m_isShowT0;
    QAction *m_pYPull;
    QAction *m_pActnPS;
    QAction *m_pActnTrue;
    QAction *m_pActnBase;
    QAction *m_pActnAgn;

    QAction *m_pShowT0;

    MyDockWidget *m_pDockLabelInfo;
    LabelInfoDlg *m_pLabelInfoDlg;
    QAction *m_pActnLabelInfo;//标签

    MyDockWidget *m_pDockVec;
    VectorDlg *m_pVecDlg;
    QAction *m_pActnVec;//向量


    MyDockWidget *m_pDockSequ;
    SequenceDlg *m_pSequDlg;
    QAction *m_pActnSque;//序量

    MyDockWidget *m_pDockHarm;
    HADlg *m_pHADlg;
    QAction *m_pActnHarm;//谐波

    MyDockWidget *m_pDockImpe;//阻抗
    ImpedanceDlg *m_pImpeDlg;
    QAction *m_pActnImpe;

    MyDockWidget *m_pDockStat;//数字通道波形变化界面
    StatusEventListDlg *m_pStatusDlg;
    QAction *m_pActnStatu;

    MyDockWidget *m_pDockUserAlgor;//用户设置曲线
    UserAlgorithmDlg *m_pUserAlgorDlg;
    QAction *m_pActnUserAlgor;

    MyDockWidget *m_pDockOneHarm;//谐波单通道
    HaSingleChnDlg *m_pHaSignleDlg;

    WaveInfoWidget *m_pL;
    WaveWidget *m_pR;
    ComtradeInfo *m_pInfo;
    DockIndex m_DockIndex;//0 all hide ; 1 vector 2 Sequence 3 Harmonious 4 Impedance 5Status 7 UserAlgor
    void SetConnectHa(bool b);
    void SetConnectVector(bool b);
    void SetConnectSequence(bool b);
    void SetConnectImpedance(bool b);
    void SetConnectStatus(bool b);
    void SetConnectUserAlgor(bool b);
    void SetConnectHaSingle(bool b);
    void SetConnectLabelInfo(bool b);
signals:
    void signalXZoomIn();//放大
    void signalXZoomOut();//全屏
    void signalisShowP(int);
    void signalClose(QString &strFileName);
    void updateWave();
    void signalShowT0(bool);
public slots:
    void reslotShowP(bool);
    void slotChangeTrue(bool);
    void reslotShowTrue(bool);
    void slotChangeBase(bool);
    void reslotShowBase(bool);
    void reslotShowAng(bool);

    void slotRestoreOrder();//还原顺序
    void slotShowAllChn();//显示所有通道
    void slotHideDChn();//隐藏没有变位的通道
//    void slotShowT0(bool);//显示T0
    void slotGetShowT0(bool b);
    void slotShowVector(bool b);
    void slotShowSequence(bool);
    void slotShowHarmonious(bool);
    void slotShowImpedance(bool b);
    void slotShowStatus(bool b);
    void slotShowUserAlgor(bool b);
    void slotShowHaSingle(int chn,int AorD);
    void slotMark(bool b);
    void reslotHA();
    void reslotVector();
    void reslotSequence();
    void reslotImpedance();
    void reslotStatus();
    void reslotUserAlgor();
    void reslotHaSingle();
    void reslotShowLabelInfo();
//    void slotXZoomIn();//放大
//    void slotXZoomOut();//全屏
};

#endif // FILEWINDOW_H
