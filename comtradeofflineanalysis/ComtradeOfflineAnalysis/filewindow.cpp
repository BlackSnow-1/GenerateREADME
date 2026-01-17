#include "filewindow.h"
#include <QSplitter>
#include <QToolBar>
#include "waveinfowidget.h"
#include "wavewidget.h"
#include "Dialog/vectorselchndlg.h"
#include <QDockWidget>
#include <QDebug>
#include "Dialog/impedancedlg.h"
#include "Dialog/sequenceselchndlg.h"
#include "Dialog/useralgorithmdlg.h"

#include<QGuiApplication>
#include<QScreen>
#include <QMessageBox>
/////////////////////////////////////////////////////////////////////////////////////
MyDockWidget::MyDockWidget(const QString& titName,QWidget *parent):QDockWidget(parent)
{
    setWindowTitle(titName);
}
void MyDockWidget::closeEvent(QCloseEvent *event)
{
     emit closeSignal();
}
//bool MyDockWidget::event(QEvent *event)
//{
////    qDebug()<<"this";
//    return true;
//}
FileWindow::FileWindow(ComtradeInfo *pComtradeInfo,QWidget *parent) : QMainWindow(parent)
{
    m_DockIndex = DockNone;
    m_pInfo = pComtradeInfo;
    m_strFileName = m_pInfo->m_FileName;
    setWindowTitle(m_strFileName);
    setFocusPolicy(Qt::NoFocus);
    NewDialog();

//    QToolBar *pToolBar = new QToolBar;
//    pToolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
//    addToolBar(Qt::TopToolBarArea,pToolBar);
//    QAction *pActionZI = new QAction(QIcon(QPixmap(":res/Icon/ZoomCIn.ico")),tr("Zoom In"));
//    pToolBar->addAction(pActionZI);

//    QAction *pActionZO = new QAction(QIcon(QPixmap(":res/Icon/ZoomCAll.ico")),tr("Show All Point"));
//    pToolBar->addAction(pActionZO);
//    pToolBar->addSeparator();

//    m_pActnPS = new QAction(QIcon(QPixmap(":res/Icon/kV.ico")),tr("show P val"));//显示 一次值
//    m_pActnPS->setCheckable(true);
//    if(pComtradeInfo->m_Data.ChannelA.size() == 0)
//        m_pActnPS->setChecked(true);
//    else if(pComtradeInfo->m_Data.ChannelA[0].m_nPS == 0)
//        m_pActnPS->setChecked(true);
//    else
//        m_pActnPS->setChecked(false);
//    pToolBar->addAction(m_pActnPS);
//    m_pActnTrue = new QAction(QIcon(QPixmap(":res/Icon/Rms.ico")),tr("Show True"));//显示真有效值
//    m_pActnTrue->setCheckable(true);
//    m_pActnTrue->setChecked(false);
//    pToolBar->addAction(m_pActnTrue);
//    m_pActnBase = new QAction(QIcon(QPixmap(":res/Icon/Base.ico")),tr("Show Base"));//显示基波有效值
//    m_pActnBase->setCheckable(true);
//    m_pActnBase->setChecked(false);
//    pToolBar->addAction(m_pActnBase);

//    m_pActnAgn = new QAction(QIcon(QPixmap(":res/Icon/Angle.ico")),tr("Show Angle"));//显示相角
//    m_pActnAgn->setCheckable(true);
//    m_pActnAgn->setChecked(false);
//    pToolBar->addAction(m_pActnAgn);
//    pToolBar->addSeparator();

//    m_pActnVec = new QAction(QIcon(QPixmap(":res/Icon/Vector.ico")),tr("Vector"));//向量
//    m_pActnVec->setCheckable(true);
//    m_pActnVec->setChecked(false);
//    pToolBar->addAction(m_pActnVec);

//    m_pActnSque = new QAction(QIcon(QPixmap(":res/Icon/Sequence.ico")),tr("Sequence"));//序量
//    m_pActnSque->setCheckable(true);
//    m_pActnSque->setChecked(false);
//    pToolBar->addAction(m_pActnSque);

//    m_pActnHarm = new QAction(QIcon(QPixmap(":res/Icon/Harm.ico")),tr("Harmonious"));//谐波分析
//    m_pActnHarm->setCheckable(true);
//    m_pActnHarm->setChecked(false);
//    pToolBar->addAction(m_pActnHarm);

//    m_pActnImpe = new QAction(QIcon(QPixmap(":res/Icon/Impedance.ico")),tr("Impedance"));//阻抗分析
//    m_pActnImpe->setCheckable(true);
//    m_pActnImpe->setChecked(false);
//    pToolBar->addAction(m_pActnImpe);

//    m_pActnStatu = new QAction(QIcon(QPixmap(":res/Icon/DStatus.ico")),tr("Status"));//数字通道波形变化界面
//    m_pActnStatu->setCheckable(true);
//    m_pActnStatu->setChecked(false);
//    pToolBar->addAction(m_pActnStatu);
//    pToolBar->addSeparator();
//    m_pActnUserAlgor = new QAction(QIcon(QPixmap(":res/Icon/fX.ico")),tr("User Algor"));//用户设置曲线
//    m_pActnUserAlgor->setCheckable(true);
//    m_pActnUserAlgor->setChecked(false);
//    pToolBar->addAction(m_pActnUserAlgor);

//    m_pActnLabelInfo = new QAction(QIcon(QPixmap(":res/Icon/Label.ico")),tr("Marks"));//标签
//    m_pActnLabelInfo->setCheckable(true);
//    m_pActnLabelInfo->setChecked(false);
//    pToolBar->addAction(m_pActnLabelInfo);

//    QSplitter* pSplit = new QSplitter(Qt::Horizontal);
//    QList<int> lst;
//    lst<<436<<1435;
//    m_pL = new WaveInfoWidget(pComtradeInfo);
//    m_pR = new WaveWidget(pComtradeInfo);

//    //    MyDockWidget *m_pDockLabelInfo;
//    //    LabelInfoDlg *m_pLabelInfoDlg;
//    //    QAction *m_pActnLabelInfo;//标签

//    m_pLabelInfoDlg = new LabelInfoDlg(pComtradeInfo);
//    m_pDockLabelInfo = new MyDockWidget(tr("Marks"),this);
//    m_pDockLabelInfo->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
//    m_pDockLabelInfo->setAllowedAreas(Qt::BottomDockWidgetArea);
//    m_pDockLabelInfo->setWidget(m_pLabelInfoDlg);
//    addDockWidget(Qt::BottomDockWidgetArea,m_pDockLabelInfo);
//    m_pDockLabelInfo->hide();

//    m_pHADlg = new HADlg(pComtradeInfo,m_pActnPS->isChecked());
//    m_pDockHarm = new MyDockWidget(tr("Harmonious"),this);
//    m_pDockHarm->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
//    m_pDockHarm->setAllowedAreas(Qt::BottomDockWidgetArea);
//    m_pDockHarm->setWidget(m_pHADlg);
//    addDockWidget(Qt::BottomDockWidgetArea,m_pDockHarm);
//    m_pDockHarm->hide();

//    m_pVecDlg = new VectorDlg(pComtradeInfo,m_pActnPS->isChecked());
//    m_pDockVec = new MyDockWidget(tr("Vector"),this);
//    m_pDockVec->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
//    m_pDockVec->setAllowedAreas(Qt::BottomDockWidgetArea);
//    m_pDockVec->setWidget(m_pVecDlg);
//    addDockWidget(Qt::BottomDockWidgetArea,m_pDockVec);
//    m_pDockVec->hide();

//    m_pSequDlg = new SequenceDlg(pComtradeInfo,m_pActnPS->isChecked());
//    m_pDockSequ = new MyDockWidget(tr("Sequence"),this);
//    m_pDockSequ->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
//    m_pDockSequ->setAllowedAreas(Qt::BottomDockWidgetArea);
//    m_pDockSequ->setWidget(m_pSequDlg);
//    addDockWidget(Qt::BottomDockWidgetArea,m_pDockSequ);
//    m_pDockSequ->hide();

//    //  m_pDockImped;//阻抗
//    m_pImpeDlg = new ImpedanceDlg(pComtradeInfo,m_pActnPS->isChecked());
//    m_pDockImpe = new MyDockWidget(tr("Impedance"),this);
//    m_pDockImpe->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
//    m_pDockImpe->setAllowedAreas(Qt::BottomDockWidgetArea);
//    m_pDockImpe->setWidget(m_pImpeDlg);
//    addDockWidget(Qt::BottomDockWidgetArea,m_pDockImpe);
//    m_pDockImpe->hide();

//    m_pStatusDlg = new StatusEventListDlg(pComtradeInfo);
//    m_pDockStat = new MyDockWidget(tr("Status"),this);
//    m_pDockStat->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
//    m_pDockStat->setAllowedAreas(Qt::BottomDockWidgetArea);
//    m_pDockStat->setWidget(m_pStatusDlg);
//    addDockWidget(Qt::BottomDockWidgetArea,m_pDockStat);
//    if(m_pStatusDlg->m_bCanShow)
//    {
//        m_pActnStatu->setChecked(true);
//        m_pDockStat->show();
//        SetConnectStatus(true);
//    }
//    else
//        m_pDockStat->hide();

//    m_pUserAlgorDlg = new UserAlgorithmDlg(pComtradeInfo);
//    m_pDockUserAlgor = new MyDockWidget(tr("User Algor"),this);
//    m_pDockUserAlgor->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
//    m_pDockUserAlgor->setAllowedAreas(Qt::BottomDockWidgetArea);
//    m_pDockUserAlgor->setWidget(m_pUserAlgorDlg);
//    addDockWidget(Qt::BottomDockWidgetArea,m_pDockUserAlgor);
//    m_pDockUserAlgor->hide();

//    m_pHaSignleDlg = new HaSingleChnDlg(pComtradeInfo,m_pActnPS->isChecked());
//    m_pDockOneHarm = new MyDockWidget(tr("Harmonious"),this);
//    m_pDockOneHarm->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
//    m_pDockOneHarm->setAllowedAreas(Qt::BottomDockWidgetArea);
//    m_pDockOneHarm->setWidget(m_pHaSignleDlg);
//    addDockWidget(Qt::BottomDockWidgetArea,m_pDockOneHarm);
//    m_pDockOneHarm->hide();
////    HaSingleChnDlg *m_pHaSignleDlg;
////    void SetConnectHaSingle(bool b);
//    //    MyDockWidget *m_pDockUserAlgor;//数字通道波形变化界面
//    //    UserAlgorithmDlg *m_pUserAlgorDlg;
//    //    QAction *m_pActnUserAlgor;
//    pSplit->addWidget(m_pL);
//    pSplit->addWidget(m_pR);
//    pSplit->setSizes(lst);

//    setCentralWidget(pSplit);
//    setContentsMargins(0,0,0,0);


//    connect(m_pR,SIGNAL(scrHBarShowSingal(bool)),m_pL,SLOT(slotGetHState(bool)));//是否显示横向滚动条
//    //   connect(pR,SIGNAL(scrHBarSingal(int)),pL,SLOT(slotGetHState(int)));//横向滚动条
//    connect(m_pR,SIGNAL(scrVBarSingal(int)),m_pL,SLOT(slotGetVState(int)));//纵向滚动条
//    connect(m_pR,SIGNAL(leftT(int)),m_pL,SLOT(slotGetlT(int)));//鼠标左键的T时刻
//    connect(m_pR,SIGNAL(rightT(int)),m_pL,SLOT(slotGetrT(int)));//鼠标右键的T时刻
//    connect(m_pL,SIGNAL(updateWave()),m_pR,SLOT(slotUpdatePos()));
//    connect(m_pL,SIGNAL(signalShowT0(bool)),m_pR,SLOT(slotShowT0(bool)));//
//    connect(m_pL,SIGNAL(signalWheel(int)),m_pR,SLOT(slotVWheelMv(int)));
////emit updateWave();
//    connect(pActionZI,SIGNAL(triggered()),m_pR,SLOT(slotXZoomIn()));
//    connect(pActionZO,SIGNAL(triggered()),m_pR,SLOT(slotXZoomOut()));
//    connect(m_pActnPS,SIGNAL(toggled(bool)),m_pL,SLOT(slotShowPorS(bool)));
//    connect(m_pActnPS,SIGNAL(toggled(bool)),m_pR,SLOT(slotShowPorS(bool)));
//    connect(m_pL->m_pShowPVal,SIGNAL(toggled(bool)),this,SLOT(reslotShowP(bool)));

//    connect(m_pActnTrue,SIGNAL(toggled(bool)),m_pL,SLOT(slotShowTrue(bool)));
//    connect(m_pActnTrue,SIGNAL(toggled(bool)),this,SLOT(slotChangeTrue(bool)));
//    connect(m_pL->m_pShowActVal,SIGNAL(toggled(bool)),this,SLOT(reslotShowTrue(bool)));

//    connect(m_pActnBase,SIGNAL(toggled(bool)),m_pL,SLOT(slotShowBase(bool)));
//    connect(m_pActnBase,SIGNAL(toggled(bool)),this,SLOT(slotChangeBase(bool)));
//    connect(m_pL->m_pShowBaseVal,SIGNAL(toggled(bool)),this,SLOT(reslotShowBase(bool)));

//    connect(m_pActnAgn,SIGNAL(toggled(bool)),m_pL,SLOT(slotShowAng(bool)));
//    connect(m_pL->m_pShowAng,SIGNAL(toggled(bool)),this,SLOT(reslotShowAng(bool)));
////    void FileWindow::slotMark(bool b)
//    connect(m_pActnLabelInfo,SIGNAL(toggled(bool)),this,SLOT(slotMark(bool)));
//    connect(m_pActnHarm,SIGNAL(toggled(bool)),this,SLOT(slotShowHarmonious(bool)));
//    connect(m_pActnSque,SIGNAL(toggled(bool)),this,SLOT(slotShowSequence(bool)));
//    connect(m_pActnVec,SIGNAL(toggled(bool)),this,SLOT(slotShowVector(bool)));
//    connect(m_pActnImpe,SIGNAL(toggled(bool)),this,SLOT(slotShowImpedance(bool)));
//    connect(m_pActnStatu,SIGNAL(toggled(bool)),this,SLOT(slotShowStatus(bool)));
//    connect(m_pActnUserAlgor,SIGNAL(toggled(bool)),this,SLOT(slotShowUserAlgor(bool)));

//    connect(m_pDockVec,SIGNAL(closeSignal()),m_pVecDlg,SLOT(slotDockCloseBtn()));
//    connect(m_pDockSequ,SIGNAL(closeSignal()),m_pSequDlg,SLOT(slotDockCloseBtn()));
//    connect(m_pDockImpe,SIGNAL(closeSignal()),m_pImpeDlg,SLOT(slotDockCloseBtn()));

//    connect(m_pL,SIGNAL(singleHa(int,int)),this,SLOT(slotShowHaSingle(int,int)));
}
void FileWindow::SetConnectHa(bool b)
{
    if(b)
    {
        m_pHADlg->slotT(m_pR->m_lT);
        connect(m_pR,SIGNAL(leftT(int)),m_pHADlg,SLOT(slotT(int)));
        connect(m_pL,SIGNAL(showPSsingle(bool)),m_pHADlg,SLOT(slotPS(bool)));
        connect(m_pActnPS,SIGNAL(toggled(bool)),m_pHADlg,SLOT(slotPS(bool)));
        connect(m_pHADlg,SIGNAL(closeSignal()),this,SLOT(reslotHA()));
        connect(m_pDockHarm,SIGNAL(closeSignal()),this,SLOT(reslotHA()));
        m_DockIndex = DockHarmonious;
    }
    else
    {
        disconnect(m_pR,SIGNAL(leftT(int)),m_pHADlg,SLOT(slotT(int)));
        disconnect(m_pL,SIGNAL(showPSsingle(bool)),m_pHADlg,SLOT(slotPS(bool)));
        disconnect(m_pActnPS,SIGNAL(toggled(bool)),m_pHADlg,SLOT(slotPS(bool)));
        disconnect(m_pHADlg,SIGNAL(closeSignal()),this,SLOT(reslotHA()));
        disconnect(m_pDockHarm,SIGNAL(closeSignal()),this,SLOT(reslotHA()));
        if(m_DockIndex == DockHarmonious)
            m_DockIndex = DockNone;
    }
}
void FileWindow::NewDialog()
{
    QToolBar *pToolBar = new QToolBar;
    pToolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    addToolBar(Qt::TopToolBarArea,pToolBar);
    QAction *pActionZI1 = new QAction(QIcon(QPixmap(":res/Icon/ZoomP.ico")),tr("Zoom In"));
    pToolBar->addAction(pActionZI1);
    QAction *pActionZO1 = new QAction(QIcon(QPixmap(":res/Icon/ZoomS.ico")),tr("Zoom Out"));
    pToolBar->addAction(pActionZO1);
    QAction *pActionZR = new QAction(QIcon(QPixmap(":res/Icon/ZoomR.ico")),tr("Zoom Restore"));
    pToolBar->addAction(pActionZR);
    QAction *pActionZI = new QAction(QIcon(QPixmap(":res/Icon/ZoomCIn.ico")),tr("Horz Extend"));
    pToolBar->addAction(pActionZI);

    QAction *pActionZO = new QAction(QIcon(QPixmap(":res/Icon/ZoomCAll.ico")),tr("Show All Point"));
    pToolBar->addAction(pActionZO);


    m_pYPull = new QAction(QIcon(QPixmap(":res/Icon/YPull.ico")),tr("Vert Extend"));
    m_pYPull->setCheckable(true);
    pToolBar->addAction(m_pYPull);

    pToolBar->addSeparator();
    m_pActnPS = new QAction(QIcon(QPixmap(":res/Icon/kV.ico")),tr("show P val"));//显示 一次值
    m_pActnPS->setCheckable(true);
    if(m_pInfo->m_Data.ChannelA.size() == 0)
        m_pActnPS->setChecked(true);
    else if(m_pInfo->m_Data.ChannelA[0].m_nPS == 0)
        m_pActnPS->setChecked(true);
    else
        m_pActnPS->setChecked(false);
    pToolBar->addAction(m_pActnPS);
    m_pActnTrue = new QAction(QIcon(QPixmap(":res/Icon/Rms.ico")),tr("Show True"));//显示真有效值
    m_pActnTrue->setCheckable(true);
    m_pActnTrue->setChecked(false);
    pToolBar->addAction(m_pActnTrue);
    m_pActnBase = new QAction(QIcon(QPixmap(":res/Icon/Base.ico")),tr("Show Base"));//显示基波有效值
    m_pActnBase->setCheckable(true);
    m_pActnBase->setChecked(false);
    pToolBar->addAction(m_pActnBase);

    m_pActnAgn = new QAction(QIcon(QPixmap(":res/Icon/Angle.ico")),tr("Show Angle"));//显示相角
    m_pActnAgn->setCheckable(true);
    m_pActnAgn->setChecked(false);
    pToolBar->addAction(m_pActnAgn);
    pToolBar->addSeparator();

    QAction *pActnOrder = new QAction(QIcon(QPixmap(":res/Icon/Order.ico")),tr("Restore Channel Order"));//

    pToolBar->addAction(pActnOrder);

    QAction *pActnShowAll = new QAction(QIcon(QPixmap(":res/Icon/ShowAll.ico")),tr("Show All Hiden Channels"));

    pToolBar->addAction(pActnShowAll);

    QAction *pActnHideDChn = new QAction(QIcon(QPixmap(":res/Icon/HideD.ico")),tr("Hide D Channel unchanged"));

    pToolBar->addAction(pActnHideDChn);

    m_pShowT0 = new QAction(QIcon(QPixmap(":res/Icon/T0.ico")),tr("Show T0"));
    m_pShowT0->setCheckable(true);
    m_pShowT0->setChecked(false);
    pToolBar->addAction(m_pShowT0);
    pToolBar->addSeparator();

    m_pActnVec = new QAction(QIcon(QPixmap(":res/Icon/Vector.ico")),tr("Vector"));//向量
    m_pActnVec->setCheckable(true);
    m_pActnVec->setChecked(false);
    pToolBar->addAction(m_pActnVec);

    m_pActnSque = new QAction(QIcon(QPixmap(":res/Icon/Sequence.ico")),tr("Sequence"));//序量
    m_pActnSque->setCheckable(true);
    m_pActnSque->setChecked(false);
    pToolBar->addAction(m_pActnSque);

    m_pActnHarm = new QAction(QIcon(QPixmap(":res/Icon/Harm.ico")),tr("Harmonious"));//谐波分析
    m_pActnHarm->setCheckable(true);
    m_pActnHarm->setChecked(false);
    pToolBar->addAction(m_pActnHarm);

    m_pActnImpe = new QAction(QIcon(QPixmap(":res/Icon/Impedance.ico")),tr("Impedance"));//阻抗分析
    m_pActnImpe->setCheckable(true);
    m_pActnImpe->setChecked(false);
    pToolBar->addAction(m_pActnImpe);

    m_pActnStatu = new QAction(QIcon(QPixmap(":res/Icon/DStatus.ico")),tr("Status"));//数字通道波形变化界面
    m_pActnStatu->setCheckable(true);
    m_pActnStatu->setChecked(false);
    pToolBar->addAction(m_pActnStatu);
    pToolBar->addSeparator();
    m_pActnUserAlgor = new QAction(QIcon(QPixmap(":res/Icon/fX.ico")),tr("User Algor"));//用户设置曲线
    m_pActnUserAlgor->setCheckable(true);
    m_pActnUserAlgor->setChecked(false);
    pToolBar->addAction(m_pActnUserAlgor);

    m_pActnLabelInfo = new QAction(QIcon(QPixmap(":res/Icon/Label.ico")),tr("Marks"));//标签
    m_pActnLabelInfo->setCheckable(true);
    m_pActnLabelInfo->setChecked(false);
    pToolBar->addAction(m_pActnLabelInfo);

    QSplitter* pSplit = new QSplitter(Qt::Horizontal);
    QList<int> lst;
    lst<<436<<1435;
    m_pL = new WaveInfoWidget(m_pInfo,pSplit);
    m_pR = new WaveWidget(m_pInfo,pSplit);
    pSplit->addWidget(m_pL);
    pSplit->addWidget(m_pR);
    pSplit->setSizes(lst);

    setCentralWidget(pSplit);
    setContentsMargins(0,0,0,0);
    //    MyDockWidget *m_pDockLabelInfo;
    //    LabelInfoDlg *m_pLabelInfoDlg;
    //    QAction *m_pActnLabelInfo;//标签

    m_pLabelInfoDlg = new LabelInfoDlg(m_pInfo);
    m_pDockLabelInfo = new MyDockWidget(tr("Marks"),this);
    m_pDockLabelInfo->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
    m_pDockLabelInfo->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_pDockLabelInfo->setWidget(m_pLabelInfoDlg);
    addDockWidget(Qt::BottomDockWidgetArea,m_pDockLabelInfo);
    m_pDockLabelInfo->hide();

    m_pHADlg = new HADlg(m_pInfo,m_pActnPS->isChecked());
    m_pDockHarm = new MyDockWidget(tr("Harmonious"),this);
    m_pDockHarm->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
    m_pDockHarm->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_pDockHarm->setWidget(m_pHADlg);
    addDockWidget(Qt::BottomDockWidgetArea,m_pDockHarm);
    m_pDockHarm->hide();

    m_pVecDlg = new VectorDlg(m_pInfo,m_pActnPS->isChecked());
    m_pDockVec = new MyDockWidget(tr("Vector"),this);
    m_pDockVec->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
    m_pDockVec->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_pDockVec->setWidget(m_pVecDlg);
    addDockWidget(Qt::BottomDockWidgetArea,m_pDockVec);
    m_pDockVec->hide();

    m_pSequDlg = new SequenceDlg(m_pInfo,m_pActnPS->isChecked());
    m_pDockSequ = new MyDockWidget(tr("Sequence"),this);
    m_pDockSequ->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
    m_pDockSequ->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_pDockSequ->setWidget(m_pSequDlg);
    addDockWidget(Qt::BottomDockWidgetArea,m_pDockSequ);
    m_pDockSequ->hide();

    //  m_pDockImped;//阻抗
    m_pImpeDlg = new ImpedanceDlg(m_pInfo,m_pActnPS->isChecked());
    m_pDockImpe = new MyDockWidget(tr("Impedance"),this);
    m_pDockImpe->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
    m_pDockImpe->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_pDockImpe->setWidget(m_pImpeDlg);
    addDockWidget(Qt::BottomDockWidgetArea,m_pDockImpe);
    m_pDockImpe->hide();

    m_pStatusDlg = new StatusEventListDlg(m_pInfo);
    m_pDockStat = new MyDockWidget(tr("Status"),this);
    m_pDockStat->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
    m_pDockStat->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_pDockStat->setWidget(m_pStatusDlg);
    addDockWidget(Qt::BottomDockWidgetArea,m_pDockStat);
    if(m_pStatusDlg->m_bCanShow && g_SoftSetting.m_AutoShowD == 1)
    {
        m_pActnStatu->setChecked(true);
        m_pDockStat->show();
        SetConnectStatus(true);
    }
    else
        m_pDockStat->hide();

    m_pUserAlgorDlg = new UserAlgorithmDlg(m_pInfo);
    m_pDockUserAlgor = new MyDockWidget(tr("User Algor"),this);
    m_pDockUserAlgor->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
    m_pDockUserAlgor->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_pDockUserAlgor->setWidget(m_pUserAlgorDlg);
    addDockWidget(Qt::BottomDockWidgetArea,m_pDockUserAlgor);
    m_pDockUserAlgor->hide();

    m_pHaSignleDlg = new HaSingleChnDlg(m_pInfo,m_pActnPS->isChecked());
    m_pDockOneHarm = new MyDockWidget(tr("Harmonious"),this);
    m_pDockOneHarm->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetFloatable);
    m_pDockOneHarm->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_pDockOneHarm->setWidget(m_pHaSignleDlg);
    addDockWidget(Qt::BottomDockWidgetArea,m_pDockOneHarm);
    m_pDockOneHarm->hide();

    connect(pActnOrder,SIGNAL(triggered()),this,SLOT(slotRestoreOrder()));
    connect(pActnShowAll,SIGNAL(triggered()),this,SLOT(slotShowAllChn()));
    connect(pActnHideDChn,SIGNAL(triggered()),this,SLOT(slotHideDChn()));
    connect(this,SIGNAL(updateWave()),m_pR,SLOT(slotUpdatePos()));
    connect(m_pShowT0,SIGNAL(toggled(bool)),m_pL,SLOT(slotGetShowT0(bool)));
    connect(m_pShowT0,SIGNAL(toggled(bool)),m_pR,SLOT(slotShowT0(bool)));
    connect(m_pL,SIGNAL(signalShowT0(bool)),this,SLOT(slotGetShowT0(bool)));


    connect(m_pR,SIGNAL(scrHBarShowSingal(bool)),m_pL,SLOT(slotGetHState(bool)));//是否显示横向滚动条
    //   connect(pR,SIGNAL(scrHBarSingal(int)),pL,SLOT(slotGetHState(int)));//横向滚动条
    connect(m_pR,SIGNAL(scrVBarSingal(int)),m_pL,SLOT(slotGetVState(int)));//纵向滚动条
    connect(m_pR,SIGNAL(leftT(int)),m_pL,SLOT(slotGetlT(int)));//鼠标左键的T时刻
    connect(m_pR,SIGNAL(rightT(int)),m_pL,SLOT(slotGetrT(int)));//鼠标右键的T时刻
    connect(m_pL,SIGNAL(updateWave()),m_pR,SLOT(slotUpdatePos()));
    connect(m_pL,SIGNAL(signalShowT0(bool)),m_pR,SLOT(slotShowT0(bool)));//
    connect(m_pL,SIGNAL(signalWheel(int)),m_pR,SLOT(slotVWheelMv(int)));
    connect(m_pL,SIGNAL(signalYPull(int,int,bool)),m_pR,SLOT(slotYPull(int,int,bool)));
//emit updateWave();
    connect(pActionZI,SIGNAL(triggered()),m_pR,SLOT(slotXZoomIn()));
    connect(pActionZO,SIGNAL(triggered()),m_pR,SLOT(slotXZoomOut()));
    connect(pActionZI1,SIGNAL(triggered()),m_pR,SLOT(slotXZoomIn1()));
    connect(pActionZO1,SIGNAL(triggered()),m_pR,SLOT(slotXZoomOut1()));
    connect(pActionZR,SIGNAL(triggered()),m_pR,SLOT(slotXZoomR()));
    connect(m_pYPull,SIGNAL(toggled(bool)),m_pR,SLOT(slotAllYPull(bool)));
    connect(m_pActnPS,SIGNAL(toggled(bool)),m_pL,SLOT(slotShowPorS(bool)));
    connect(m_pActnPS,SIGNAL(toggled(bool)),m_pR,SLOT(slotShowPorS(bool)));
    connect(m_pL->m_pShowPVal,SIGNAL(toggled(bool)),this,SLOT(reslotShowP(bool)));

    connect(m_pActnTrue,SIGNAL(toggled(bool)),m_pL,SLOT(slotShowTrue(bool)));
    connect(m_pActnTrue,SIGNAL(toggled(bool)),this,SLOT(slotChangeTrue(bool)));
    connect(m_pL->m_pShowActVal,SIGNAL(toggled(bool)),this,SLOT(reslotShowTrue(bool)));

    connect(m_pActnBase,SIGNAL(toggled(bool)),m_pL,SLOT(slotShowBase(bool)));
    connect(m_pActnBase,SIGNAL(toggled(bool)),this,SLOT(slotChangeBase(bool)));
    connect(m_pL->m_pShowBaseVal,SIGNAL(toggled(bool)),this,SLOT(reslotShowBase(bool)));

    connect(m_pActnAgn,SIGNAL(toggled(bool)),m_pL,SLOT(slotShowAng(bool)));
    connect(m_pL->m_pShowAng,SIGNAL(toggled(bool)),this,SLOT(reslotShowAng(bool)));
//    void FileWindow::slotMark(bool b)
    connect(m_pActnLabelInfo,SIGNAL(toggled(bool)),this,SLOT(slotMark(bool)));
    connect(m_pActnHarm,SIGNAL(toggled(bool)),this,SLOT(slotShowHarmonious(bool)));
    connect(m_pActnSque,SIGNAL(toggled(bool)),this,SLOT(slotShowSequence(bool)));
    connect(m_pActnVec,SIGNAL(toggled(bool)),this,SLOT(slotShowVector(bool)));
    connect(m_pActnImpe,SIGNAL(toggled(bool)),this,SLOT(slotShowImpedance(bool)));
    connect(m_pActnStatu,SIGNAL(toggled(bool)),this,SLOT(slotShowStatus(bool)));
    connect(m_pActnUserAlgor,SIGNAL(toggled(bool)),this,SLOT(slotShowUserAlgor(bool)));

    connect(m_pDockVec,SIGNAL(closeSignal()),m_pVecDlg,SLOT(slotDockCloseBtn()));
    connect(m_pDockSequ,SIGNAL(closeSignal()),m_pSequDlg,SLOT(slotDockCloseBtn()));
    connect(m_pDockImpe,SIGNAL(closeSignal()),m_pImpeDlg,SLOT(slotDockCloseBtn()));

    connect(m_pL,SIGNAL(singleHa(int,int)),this,SLOT(slotShowHaSingle(int,int)));
}
void FileWindow::SetConnectVector(bool b)
{
    if(b)
    {
        connect(m_pR,SIGNAL(leftT(int)),m_pVecDlg,SLOT(slotLT(int)));
        connect(m_pR,SIGNAL(rightT(int)),m_pVecDlg,SLOT(slotRT(int)));

        connect(m_pL,SIGNAL(showPSsingle(bool)),m_pVecDlg,SLOT(slotPS(bool)));
        connect(m_pActnPS,SIGNAL(toggled(bool)),m_pVecDlg,SLOT(slotPS(bool)));
        connect(m_pVecDlg,SIGNAL(closeSignal()),this,SLOT(reslotVector()));
        connect(m_pDockVec,SIGNAL(closeSignal()),this,SLOT(reslotVector()));
        connect(m_pVecDlg,SIGNAL(hidelistSignal(int,QList<int>&)),m_pR,SLOT(slotShowChn(int,QList<int>&)));
        m_DockIndex = DockVector;
    }
    else
    {
        disconnect(m_pR,SIGNAL(leftT(int)),m_pVecDlg,SLOT(slotLT(int)));
        disconnect(m_pR,SIGNAL(rightT(int)),m_pVecDlg,SLOT(slotRT(int)));
        disconnect(m_pL,SIGNAL(showPSsingle(bool)),m_pVecDlg,SLOT(slotPS(bool)));
        disconnect(m_pActnPS,SIGNAL(toggled(bool)),m_pVecDlg,SLOT(slotPS(bool)));
        disconnect(m_pVecDlg,SIGNAL(closeSignal()),this,SLOT(reslotVector()));
        disconnect(m_pDockVec,SIGNAL(closeSignal()),this,SLOT(reSlotVector()));
        disconnect(m_pVecDlg,SIGNAL(hidelistSignal(int,QList<int>&)),m_pR,SLOT(slotShowChn(int,QList<int>&)));
        if(m_pVecDlg->m_pHideBtn)
            m_pVecDlg->m_pHideBtn->setChecked(false);
        QList<int> empty;
        m_pR->slotShowChn(0,empty);
        if(m_DockIndex == DockVector)
            m_DockIndex = DockNone;
    }
}
void FileWindow::SetConnectSequence(bool b)
{
    if(b)
    {
        connect(m_pR,SIGNAL(leftT(int)),m_pSequDlg,SLOT(slotLT(int)));
        connect(m_pR,SIGNAL(rightT(int)),m_pSequDlg,SLOT(slotRT(int)));

        connect(m_pL,SIGNAL(showPSsingle(bool)),m_pSequDlg,SLOT(slotPS(bool)));
        connect(m_pActnPS,SIGNAL(toggled(bool)),m_pSequDlg,SLOT(slotPS(bool)));
        connect(m_pSequDlg,SIGNAL(closeSignal()),this,SLOT(reslotSequence()));
        connect(m_pDockSequ,SIGNAL(closeSignal()),this,SLOT(reslotSequence()));
        connect(m_pSequDlg,SIGNAL(hidelistSignal(int,QList<int>&)),m_pR,SLOT(slotShowChn(int,QList<int>&)));
        m_DockIndex = DockSequence;
    }
    else
    {
        disconnect(m_pR,SIGNAL(leftT(int)),m_pSequDlg,SLOT(slotLT(int)));
        disconnect(m_pR,SIGNAL(rightT(int)),m_pSequDlg,SLOT(slotRT(int)));

        disconnect(m_pL,SIGNAL(showPSsingle(bool)),m_pSequDlg,SLOT(slotPS(bool)));
        disconnect(m_pActnPS,SIGNAL(toggled(bool)),m_pSequDlg,SLOT(slotPS(bool)));
        disconnect(m_pSequDlg,SIGNAL(closeSignal()),this,SLOT(reslotSequence()));
        disconnect(m_pDockSequ,SIGNAL(closeSignal()),this,SLOT(reslotSequence()));
        disconnect(m_pSequDlg,SIGNAL(hidelistSignal(int,QList<int>&)),m_pR,SLOT(slotShowChn(int,QList<int>&)));
        if(m_pSequDlg->m_pHideBtn)
            m_pSequDlg->m_pHideBtn->setChecked(false);
        QList<int> empty;
        m_pR->slotShowChn(0,empty);
        if(m_DockIndex == DockSequence)
            m_DockIndex = DockNone;
    }
}
void FileWindow::SetConnectImpedance(bool b)
{
    if(b)
    {
        connect(m_pR,SIGNAL(leftT(int)),m_pImpeDlg,SLOT(slotLT(int)));
        connect(m_pR,SIGNAL(rightT(int)),m_pImpeDlg,SLOT(slotRT(int)));

        connect(m_pL,SIGNAL(showPSsingle(bool)),m_pImpeDlg,SLOT(slotPS(bool)));
        connect(m_pActnPS,SIGNAL(toggled(bool)),m_pImpeDlg,SLOT(slotPS(bool)));
        connect(m_pImpeDlg,SIGNAL(closeSignal()),this,SLOT(reslotImpedance()));
        connect(m_pDockImpe,SIGNAL(closeSignal()),this,SLOT(reslotImpedance()));
        connect(m_pImpeDlg,SIGNAL(signalReLT(int)),m_pL,SLOT(slotGetlT(int)));
        connect(m_pImpeDlg,SIGNAL(signalReLT(int)),m_pR,SLOT(slotGetlT(int)));
        connect(m_pImpeDlg,SIGNAL(signalReRT(int)),m_pL,SLOT(slotGetrT(int)));
        connect(m_pImpeDlg,SIGNAL(signalReRT(int)),m_pR,SLOT(slotGetrT(int)));
        connect(m_pImpeDlg,SIGNAL(hidelistSignal(int,QList<int>&)),m_pR,SLOT(slotShowChn(int,QList<int>&)));
        m_DockIndex = DockImpedance;
    }
    else
    {
        disconnect(m_pR,SIGNAL(leftT(int)),m_pImpeDlg,SLOT(slotLT(int)));
        disconnect(m_pR,SIGNAL(rightT(int)),m_pImpeDlg,SLOT(slotRT(int)));

        disconnect(m_pL,SIGNAL(showPSsingle(bool)),m_pImpeDlg,SLOT(slotPS(bool)));
        disconnect(m_pActnPS,SIGNAL(toggled(bool)),m_pImpeDlg,SLOT(slotPS(bool)));
        disconnect(m_pImpeDlg,SIGNAL(closeSignal()),this,SLOT(reslotImpedance()));
        disconnect(m_pDockImpe,SIGNAL(closeSignal()),this,SLOT(reslotImpedance()));
        disconnect(m_pImpeDlg,SIGNAL(signalReLT(int)),m_pL,SLOT(slotGetlT(int)));
        disconnect(m_pImpeDlg,SIGNAL(signalReLT(int)),m_pR,SLOT(slotGetlT(int)));
        disconnect(m_pImpeDlg,SIGNAL(signalReRT(int)),m_pL,SLOT(slotGetrT(int)));
        disconnect(m_pImpeDlg,SIGNAL(signalReRT(int)),m_pR,SLOT(slotGetrT(int)));
        disconnect(m_pImpeDlg,SIGNAL(hidelistSignal(int,QList<int>&)),m_pR,SLOT(slotShowChn(int,QList<int>&)));
        if(m_pImpeDlg->m_pHideBtn)
            m_pImpeDlg->m_pHideBtn->setChecked(false);
        QList<int> empty;
        m_pR->slotShowChn(0,empty);
        if(m_DockIndex == DockImpedance)
            m_DockIndex = DockNone;
    }
}
void FileWindow::SetConnectStatus(bool b)
{
    if(b)
    {
        connect(m_pR,SIGNAL(leftT(int)),m_pStatusDlg,SLOT(slotLT(int)));
        connect(m_pDockStat,SIGNAL(closeSignal()),this,SLOT(reslotStatus()));
        m_DockIndex = DockStatus;
    }
    else
    {
        disconnect(m_pR,SIGNAL(leftT(int)),m_pStatusDlg,SLOT(slotLT(int)));
        disconnect(m_pDockStat,SIGNAL(closeSignal()),this,SLOT(reslotStatus()));
        if(m_DockIndex == DockStatus)
            m_DockIndex = DockNone;
    }
}
void FileWindow::SetConnectUserAlgor(bool b)
{
    if(b)
    {
        connect(m_pDockUserAlgor,SIGNAL(closeSignal()),this,SLOT(reslotUserAlgor()));
        connect(m_pUserAlgorDlg,SIGNAL(updateWave()),m_pR,SLOT(slotUpdate()));
        m_DockIndex = DockUserAlgor;
    }
    else
    {
        disconnect(m_pDockUserAlgor,SIGNAL(closeSignal()),this,SLOT(reslotUserAlgor()));
        disconnect(m_pUserAlgorDlg,SIGNAL(updateWave()),m_pR,SLOT(slotUpdate()));
        if(m_DockIndex == DockUserAlgor)
            m_DockIndex = DockNone;
    }
}
void FileWindow::SetConnectLabelInfo(bool b)
{
    if(b)
    {
        m_pLabelInfoDlg->slotlT(m_pR->m_lT);
        m_pLabelInfoDlg->slotrT(m_pR->m_rT);
        connect(m_pR,SIGNAL(leftT(int)),m_pLabelInfoDlg,SLOT(slotlT(int)));
        connect(m_pR,SIGNAL(rightT(int)),m_pLabelInfoDlg,SLOT(slotrT(int)));
        connect(m_pLabelInfoDlg,SIGNAL(updateWave()),m_pR,SLOT(slotUpdatePos()));
        connect(m_pDockLabelInfo,SIGNAL(closeSignal()),this,SLOT(reslotShowLabelInfo()));
        m_DockIndex = DockLabelInfo;
    }
    else
    {
        disconnect(m_pR,SIGNAL(leftT(int)),m_pLabelInfoDlg,SLOT(slotlT(int)));
        disconnect(m_pLabelInfoDlg,SIGNAL(updateWave()),m_pR,SLOT(slotUpdatePos()));
        disconnect(m_pDockLabelInfo,SIGNAL(closeSignal()),this,SLOT(reslotShowLabelInfo()));
        if(m_DockIndex == DockLabelInfo)
            m_DockIndex = DockNone;
    }
}
void FileWindow::SetConnectHaSingle(bool b)
{
    if(b)
    {
        connect(m_pR,SIGNAL(leftT(int)),m_pHaSignleDlg,SLOT(slotT(int)));
        connect(m_pL,SIGNAL(showPSsingle(bool)),m_pHaSignleDlg,SLOT(slotPS(bool)));
        connect(m_pActnPS,SIGNAL(toggled(bool)),m_pHaSignleDlg,SLOT(slotPS(bool)));
        connect(m_pDockOneHarm,SIGNAL(closeSignal()),this,SLOT(reslotHaSingle()));
        m_DockIndex = DockHarmSingle;
    }
    else
    {
        disconnect(m_pR,SIGNAL(leftT(int)),m_pHaSignleDlg,SLOT(slotT(int)));
        disconnect(m_pL,SIGNAL(showPSsingle(bool)),m_pHaSignleDlg,SLOT(slotPS(bool)));
        disconnect(m_pActnPS,SIGNAL(toggled(bool)),m_pHaSignleDlg,SLOT(slotPS(bool)));
        disconnect(m_pDockOneHarm,SIGNAL(closeSignal()),this,SLOT(reslotHaSingle()));
        if(m_DockIndex == DockHarmSingle)
            m_DockIndex = DockNone;

    }
}
void FileWindow::SetDockState(bool isShow)
{
    switch(m_DockIndex)
    {
        case DockNone:break;
        case DockVector:
        {
            if(isShow)
                m_pDockVec->show();
            else
                m_pDockVec->hide();
        }break;
        case DockSequence:
        {
            if(isShow)
                m_pDockSequ->show();
            else
                m_pDockSequ->hide();
        }break;
        case DockHarmonious:
        {
            if(isShow)
                m_pDockHarm->show();
            else
                m_pDockHarm->hide();
        }break;
        case DockImpedance:
        {
            if(isShow)
                m_pDockImpe->show();
            else
                m_pDockImpe->hide();
        }break;
        case DockStatus:
        {
            if(isShow)
                m_pDockStat->show();
            else
                m_pDockStat->hide();
        }break;
        case DockUserAlgor:
        {
            if(isShow)
                m_pDockUserAlgor->show();
            else
                m_pDockUserAlgor->hide();
        }break;
        case DockHarmSingle:
        {
            if(isShow)
                m_pDockOneHarm->show();
            else
                m_pDockOneHarm->hide();
        }break;
        case DockLabelInfo:
        {
            if(isShow)
                m_pDockLabelInfo->show();
            else
                m_pDockLabelInfo->hide();
        }break;
    }
}
void FileWindow::keyPressEvent(QKeyEvent *e)
{
}
void FileWindow::closeEvent(QCloseEvent *event)
{
//    qDebug()<<"close!";
    emit signalClose(m_strFileName);
}
void FileWindow::reslotShowP(bool b)
{
    m_pActnPS->setChecked(b);
}
void FileWindow::slotChangeTrue(bool b)
{
    if(b)
        m_pActnBase->setChecked(false);
}
void FileWindow::reslotShowTrue(bool b)
{
    m_pActnTrue->setChecked(b);
    if(b)
    {
        m_pActnBase->setChecked(false);
    }
}
void FileWindow::slotChangeBase(bool b)
{
    if(b)
        m_pActnTrue->setChecked(false);
}
void FileWindow::reslotShowBase(bool b)
{
    m_pActnBase->setChecked(b);
    if(b)
        m_pActnTrue->setChecked(false);
}
void FileWindow::reslotShowAng(bool b)
{
    m_pActnAgn->setChecked(b);
}
void FileWindow::slotRestoreOrder()//还原顺序
{
    m_pInfo->m_WaveDrawList.clear();
    m_pInfo->m_WaveDrawList = m_pInfo->m_WaveDrawOrginList;
    m_pInfo->SetPos();
    emit updateWave();
}

void FileWindow::slotShowAllChn()//显示所有通道
{
    for(int i = 0;i<m_pInfo->m_WaveList.size();i++)
    {
        int chn = m_pInfo->m_WaveList[i].m_Chn;
        int aord = m_pInfo->m_WaveList[i].m_AorD;
        m_pInfo->SetLineShow(chn,aord,true);
    }
    m_pInfo->SetPos();
    emit updateWave();
}

void FileWindow::slotHideDChn()//隐藏没有变位的通道
{
    for(int i = 0;i<m_pInfo->m_Data.ChannelD.size();i++)
    {
        if(m_pInfo->m_Data.ChannelD[i].m_bChange==false)
        {
            m_pInfo->SetLineShow(m_pInfo->m_Data.ChannelD[i].m_nDn,1,false);
        }
    }
    m_pInfo->SetPos();
    emit updateWave();
}

//void FileWindow::slotShowT0(bool b)//显示T0
//{
//    emit signalShowT0(b);
//}
void FileWindow::slotGetShowT0(bool b)
{
    m_pShowT0->setChecked(b);
}
void FileWindow::slotShowVector(bool b)
{
    if(b)
    {
        m_pActnSque->setChecked(false);
        m_pDockSequ->hide();
        SetConnectSequence(false);

        m_pActnHarm->setChecked(false);
        m_pDockHarm->hide();
        SetConnectHa(false);

        m_pActnImpe->setChecked(false);
        m_pDockImpe->hide();
        SetConnectImpedance(false);

        m_pActnStatu->setChecked(false);
        m_pDockStat->hide();
        SetConnectStatus(false);

        m_pActnUserAlgor->setChecked(false);
        m_pDockUserAlgor->hide();
        SetConnectUserAlgor(false);

        m_pDockOneHarm->hide();
        SetConnectHaSingle(false);

        m_pActnLabelInfo->setChecked(false);
        m_pDockLabelInfo->hide();
        SetConnectLabelInfo(false);

        SetConnectVector(b);
        if(m_pR->m_lT >=0 &&m_pR->m_lT < m_pInfo->m_Data.m_nTotalSection)
            m_pVecDlg->slotLT(m_pR->m_lT);
        if(m_pR->m_rT >=0 &&m_pR->m_rT < m_pInfo->m_Data.m_nTotalSection)
            m_pVecDlg->slotRT(m_pR->m_rT);
        m_pDockVec->show();
        auto list = QGuiApplication::screens();
        if(list.size()>1)
        {
            m_pDockVec->setFloating(true);
            QRect rect = list[1]->availableGeometry();
            m_pDockVec->setGeometry(rect.left(),rect.top()+30, rect.width(),rect.height()-30);
        }

        if(m_pVecDlg->m_strChnList.size() ==0)
        {
            //m_pVecDlg->slotBtnSelectChn();
            VectorSelChnDlg dlg(m_pInfo,m_pVecDlg->m_strChnList);
            if(dlg.exec()==QDialog::Accepted && !dlg.m_selList.empty())
            {
                m_pVecDlg->SetAll(dlg.m_selList);
            }
            else
            {
                m_pActnVec->setChecked(false);
                SetConnectVector(false);
                m_pDockVec->hide();
            }
        }
    }
    else
    {
        SetConnectVector(b);
        m_pDockVec->hide();
    }
}
void FileWindow::slotShowSequence(bool b)
{
    if(b)
    {
        m_pActnHarm->setChecked(false);
        m_pDockHarm->hide();
        SetConnectHa(false);

        m_pActnVec->setChecked(false);
        m_pDockVec->hide();
        SetConnectVector(false);

        m_pActnImpe->setChecked(false);
        m_pDockImpe->hide();
        SetConnectImpedance(false);

        m_pActnStatu->setChecked(false);
        m_pDockStat->hide();
        SetConnectStatus(false);

        m_pActnUserAlgor->setChecked(false);
        m_pDockUserAlgor->hide();
        SetConnectUserAlgor(false);

        m_pDockOneHarm->hide();
        SetConnectHaSingle(false);

        m_pActnLabelInfo->setChecked(false);
        m_pDockLabelInfo->hide();
        SetConnectLabelInfo(false);

        SetConnectSequence(true);
        if(m_pR->m_lT >=0 &&m_pR->m_lT < m_pInfo->m_Data.m_nTotalSection)
            m_pSequDlg->slotLT(m_pR->m_lT);
        if(m_pR->m_rT >=0 &&m_pR->m_rT < m_pInfo->m_Data.m_nTotalSection)
            m_pSequDlg->slotRT(m_pR->m_rT);
        m_pDockSequ->show();
        auto list = QGuiApplication::screens();
        if(list.size()>1)
        {
            m_pDockSequ->setFloating(true);
            QRect rect = list[1]->availableGeometry();
            m_pDockSequ->setGeometry(rect.left(),rect.top()+30, rect.width(),rect.height()-30);

        }

        QStringList m_strChnListV;
        QStringList m_strChnListA;
        if(m_pSequDlg->m_strChnListV.size() !=3 &&  m_pSequDlg->m_strChnListA.size() !=3)
        {
            //m_pVecDlg->slotBtnSelectChn();
            SequenceSelChnDlg dlg(m_pInfo,m_pSequDlg->m_strChnListV,m_pSequDlg->m_strChnListA);
            if(dlg.exec()==QDialog::Accepted && !(dlg.m_strListV.size() != 3 && dlg.m_strListA.size() != 3))
            {
                m_pSequDlg->SetAll(dlg.m_strListV,dlg.m_strListA);
            }
            else
            {
                m_pActnSque->setChecked(false);
                SetConnectSequence(false);
                m_pDockSequ->hide();
            }
        }
    }
    else
    {
        m_pDockSequ->hide();
        SetConnectSequence(false);
    }
}
void FileWindow::slotShowHarmonious(bool b)
{
    if(b)
    {
        m_pActnVec->setChecked(false);
        m_pDockVec->hide();
        SetConnectVector(false);

        m_pActnSque->setChecked(false);
        m_pDockSequ->hide();
        SetConnectSequence(false);

        m_pActnImpe->setChecked(false);
        m_pDockImpe->hide();
        SetConnectImpedance(false);

        m_pActnStatu->setChecked(false);
        m_pDockStat->hide();
        SetConnectStatus(false);

        m_pActnUserAlgor->setChecked(false);
        m_pDockUserAlgor->hide();
        SetConnectUserAlgor(false);

        m_pDockOneHarm->hide();
        SetConnectHaSingle(false);

        m_pActnLabelInfo->setChecked(false);
        m_pDockLabelInfo->hide();
        SetConnectLabelInfo(false);

        SetConnectHa(b);
        if(m_pR->m_lT >=0 &&m_pR->m_lT < m_pInfo->m_Data.m_nTotalSection)
            m_pHADlg->slotT(m_pR->m_lT);
        auto list = QGuiApplication::screens();
        m_pDockHarm->show();
        if(list.size()>1)
        {
            m_pDockHarm->setFloating(true);
            QRect rect = list[1]->availableGeometry();
            m_pDockHarm->setGeometry(rect.left(),rect.top()+30, rect.width(),rect.height()-30);
        }

    }
    else
    {
        SetConnectHa(b);
        m_pDockHarm->hide();
    }
}
void FileWindow::slotMark(bool b)
{
    if(b)
    {
        m_pActnVec->setChecked(false);
        m_pDockVec->hide();
        SetConnectVector(false);

        m_pActnSque->setChecked(false);
        m_pDockSequ->hide();
        SetConnectSequence(false);

        m_pActnHarm->setChecked(false);
        m_pDockHarm->hide();
        SetConnectHa(false);

        m_pActnStatu->setChecked(false);
        m_pDockStat->hide();
        SetConnectStatus(false);

        m_pActnUserAlgor->setChecked(false);
        m_pDockUserAlgor->hide();
        SetConnectUserAlgor(false);

        m_pDockOneHarm->hide();
        SetConnectHaSingle(false);

        m_pDockImpe->hide();
        SetConnectImpedance(false);

        m_pDockLabelInfo->show();
        SetConnectLabelInfo(b);
        //SetConnectImpedance(b);
    }
    else
    {
        SetConnectLabelInfo(b);
        m_pDockLabelInfo->hide();
    }
}
void FileWindow::slotShowImpedance(bool b)
{
    if(b)
    {
        m_pActnVec->setChecked(false);
        m_pDockVec->hide();
        SetConnectVector(false);

        m_pActnSque->setChecked(false);
        m_pDockSequ->hide();
        SetConnectSequence(false);

        m_pActnHarm->setChecked(false);
        m_pDockHarm->hide();
        SetConnectHa(false);

        m_pActnStatu->setChecked(false);
        m_pDockStat->hide();
        SetConnectStatus(false);

        m_pActnUserAlgor->setChecked(false);
        m_pDockUserAlgor->hide();
        SetConnectUserAlgor(false);

        m_pActnLabelInfo->setChecked(false);
        m_pDockLabelInfo->hide();
        SetConnectLabelInfo(false);

        m_pDockOneHarm->hide();
        SetConnectHaSingle(false);

        if(m_pR->m_lT >=0 &&m_pR->m_lT < m_pInfo->m_Data.m_nTotalSection)
            m_pImpeDlg->slotLT(m_pR->m_lT);
        if(m_pR->m_rT >=0 &&m_pR->m_rT < m_pInfo->m_Data.m_nTotalSection)
            m_pImpeDlg->slotRT(m_pR->m_rT);
        auto list = QGuiApplication::screens();
        if(list.size()>1)
        {
            m_pDockImpe->setFloating(true);
            QRect rect = list[1]->availableGeometry();
            m_pDockImpe->setGeometry(rect.left(),rect.top()+30, rect.width(),rect.height()-30);
        }
        m_pDockImpe->show();
        SetConnectImpedance(b);
    }
    else
    {
        SetConnectImpedance(b);
        m_pDockImpe->hide();
    }
}
void FileWindow::slotShowStatus(bool b)
{
    if(b)
    {
        m_pActnVec->setChecked(false);
        m_pDockVec->hide();
        SetConnectVector(false);

        m_pActnSque->setChecked(false);
        m_pDockSequ->hide();
        SetConnectSequence(false);

        m_pActnHarm->setChecked(false);
        m_pDockHarm->hide();
        SetConnectHa(false);

        m_pActnImpe->setChecked(false);
        m_pDockImpe->hide();
        SetConnectImpedance(false);

        m_pActnUserAlgor->setChecked(false);
        m_pDockUserAlgor->hide();
        SetConnectUserAlgor(false);

        m_pActnLabelInfo->setChecked(false);
        m_pDockLabelInfo->hide();
        SetConnectLabelInfo(false);

        m_pDockOneHarm->hide();
        SetConnectHaSingle(false);

        if(m_pStatusDlg->m_bCanShow)
        {
            if(m_pR->m_lT >=0 &&m_pR->m_lT < m_pInfo->m_Data.m_nTotalSection)
                m_pStatusDlg->slotLT(m_pR->m_lT);

            m_pDockStat->show();
//            m_pDockImpe->setFloating(true);
            SetConnectStatus(b);
        }
        else
        {
            SetConnectStatus(false);
            m_pDockStat->hide();
            m_pActnStatu->setChecked(false);
        }

    }
    else
    {
        SetConnectStatus(b);
        m_pDockStat->hide();
    }
}
void FileWindow::slotShowUserAlgor(bool b)
{
    if(b)
    {
        m_pActnVec->setChecked(false);
        m_pDockVec->hide();
        SetConnectVector(false);

        m_pActnSque->setChecked(false);
        m_pDockSequ->hide();
        SetConnectSequence(false);

        m_pActnHarm->setChecked(false);
        m_pDockHarm->hide();
        SetConnectHa(false);

        m_pActnImpe->setChecked(false);
        m_pDockImpe->hide();
        SetConnectImpedance(false);

        m_pActnStatu->setChecked(false);
        m_pDockStat->hide();
        SetConnectStatus(false);

        m_pDockOneHarm->hide();
        SetConnectHaSingle(false);

        m_pActnLabelInfo->setChecked(false);
        m_pDockLabelInfo->hide();
        SetConnectLabelInfo(false);

        auto list = QGuiApplication::screens();
        m_pDockUserAlgor->show();
        if(list.size()>1)
        {
            m_pDockUserAlgor->setFloating(true);
            QRect rect = list[1]->availableGeometry();
            m_pDockUserAlgor->setGeometry(rect.left(), rect.top()+30, rect.width(),rect.height()-30);
        }
        SetConnectUserAlgor(b);
    }
    else
    {
        SetConnectUserAlgor(b);
        m_pDockUserAlgor->hide();
    }
}
void FileWindow::slotShowHaSingle(int chn,int AorD)
{
    m_pActnVec->setChecked(false);
    m_pDockVec->hide();
    SetConnectVector(false);

    m_pActnSque->setChecked(false);
    m_pDockSequ->hide();
    SetConnectSequence(false);

    m_pActnHarm->setChecked(false);
    m_pDockHarm->hide();
    SetConnectHa(false);

    m_pActnImpe->setChecked(false);
    m_pDockImpe->hide();
    SetConnectImpedance(false);

    m_pActnStatu->setChecked(false);
    m_pDockStat->hide();
    SetConnectStatus(false);

    auto list = QGuiApplication::screens();
    m_pDockOneHarm->show();
    if(list.size()>1)
    {
        m_pDockOneHarm->setFloating(true);
        QRect rect = list[1]->availableGeometry();
        m_pDockOneHarm->setGeometry(rect.left(),rect.top()+30, rect.width(),rect.height()-30);
    }
    SetConnectHaSingle(true);

    m_pHaSignleDlg->slotSelectChn(chn,AorD);
}
void FileWindow::reslotHA()
{
    SetConnectHa(false);
    m_pActnHarm->setChecked(false);
}
void FileWindow::reslotVector()
{
    SetConnectVector(false);
    m_pActnVec->setChecked(false);
    QList<int> empty;
    m_pR->slotShowChn(0,empty);
}
void FileWindow::reslotSequence()
{
    m_pActnSque->setChecked(false);
    SetConnectSequence(false);
    QList<int> empty;
    m_pR->slotShowChn(0,empty);
}
void FileWindow::reslotImpedance()
{
    m_pActnImpe->setChecked(false);
    SetConnectImpedance(false);
    QList<int> empty;
    m_pR->slotShowChn(0,empty);
}
void FileWindow::reslotStatus()
{
    m_pActnStatu->setChecked(false);
    SetConnectStatus(false);
}
void FileWindow::reslotUserAlgor()
{
    m_pActnUserAlgor->setChecked(false);
    SetConnectUserAlgor(false);
}
void FileWindow::reslotHaSingle()
{
    SetConnectHaSingle(false);
}
void FileWindow::reslotShowLabelInfo()
{
    m_pActnLabelInfo->setChecked(false);
    SetConnectLabelInfo(false);
}
//void signalXZoomIn();//放大
//void signalXZoomOut();//全屏

//void FileWindow::slotXZoomIn()//放大
//{
//    signalXZoomIn();
//}
//void FileWindow::slotXZoomOut()//全屏
//{
//    signalXZoomOut();
//}
