#ifndef WAVEINFOWIDGET_H
#define WAVEINFOWIDGET_H

#include <QWidget>
#include <QPainter>
#include <QPen>
#include <QMenu>
#include <QAction>
#include "DrawDefinition.h"
#include "Dialog/choosechnshowdlg.h"
#include "Dialog/channelacsetdlg.h"
#include "Dialog/channeldsetdlg.h"
#include "Dialog/deltavirtualwavedlg.h"
#include "Dialog/dcvirtualwavedlg.h"
#include "Dialog/harmonicvirtualwavedlg.h"
class WaveInfoWidget : public QWidget
{
    Q_OBJECT
public:
    explicit WaveInfoWidget(ComtradeInfo *pComtradeInfo,QWidget *parent = nullptr);
    void paintEvent(QPaintEvent *e);
    void resizeEvent(QResizeEvent *e);
    void mousePressEvent(QMouseEvent *ev);
    void wheelEvent(QWheelEvent *ev);
private:
    ComtradeInfo *m_pComtradeInfo;
    bool m_isH;//横向滚动条是否存在
    int m_posX;
    int m_posY;//像素位置，不是T位置
    int m_lT;//鼠标左键点下后画的竖线时间点
    int m_rT;//鼠标右键殿下后画的竖线时间点
    int m_nPS;//显示一次值 = 0 二次值1
    int m_nShowVal;//都不显示0 显示真有效值1  显示基波有效值2
    int m_nShowAng;
    double m_AngleVal;//基波有效值
    bool m_isShowT0;
    QFont m_Font;
    QRect m_InfoRt;//时间单位矩形区
    QRect m_ChnRt;//时间标尺矩形区
    QRect m_TRt;//波形区域
    QString m_strT;
    QPen m_lPen;
    QPen m_rPen;
    QPoint m_lPt;
    //左键选中的通道
    bool m_bInsertNext;
    int m_SelChn;
    int m_SelAorD;
    int m_FocusChn;
    int m_FocusAorD;
    bool m_isCutting;
    int m_CuttingChn;
    int m_CuttingAorD;
public:
//左键菜单
    QMenu *m_pLMenu;
    QAction *m_pGetChn;//拾取通道
    QAction *m_pRevokSelChn;//撤销选择
    QAction *m_pOverlap;//重叠通道
    QAction *m_pInsertChn;//粘贴通道
    QAction *m_pHideChn;//隐藏通道
    QAction *m_pRestore;//还原
    QAction *m_pSetCol;//设置颜色
    QAction *m_pShowD;//显示离散点
    QAction *m_pYPull;//纵向展开
    QAction *m_pReverse;//反向展示
    QAction *m_pWaveAny;//谐波频谱分析
    QAction *m_pUnCircAny;//非周期洗分量分析
    QAction *m_pFindVal;//查找瞬时值
    QAction *m_pSetChnPar;//设置交流通道参数
    QAction *m_pSetUnChnPar;//设置非交流通道参数
    QAction *m_pSetDigPar;//设置开关量通道参数

    QMenu *m_pLMenu2;//衍生虚通道
    QAction *m_pDelta;//突变量
    QAction *m_pDCPart;//直流分量
    QAction *m_pHarmCompt;//谐波
    QAction *m_pWHWF;//海明窗滤波
    QAction *m_pOPDF;//一点差分滤波
    QAction *m_pSignalFreq;//信号频率（零交越法）
    QAction *m_pBaseFreq;//基波频率（DFT插值修正法）
//右键菜单
    QMenu *m_pRMenu;
    QAction *m_pShowPVal;//显示一次值
    QAction *m_pShowActVal;//显示有效值
    QAction *m_pShowBaseVal;//显示基波有效值
    QAction *m_pShowAng;//显示相角
    QAction *m_pSelChn;//选择显示通道
    QAction *m_pReduction;//还原通道排列次序
    QAction *m_pShowAll;//显示所有隐藏的通道
    QAction *m_pHideDChn;//隐藏没有变位的开关量通道
    QAction *m_pShowT0;//显示录波触发点T0时标

    int m_HideIndex;//0 show all  1 show vector hide other 2 show sequ hide other  3 show impe
    QList<int> m_VecShowChnList;
    QList<int> m_SequShowChnList;
    QList<int> m_ImpeShowChnList;
private:
    void SetAction();
    bool SetMouseMenuL(int index,bool yPull);//b点中 通道 true
    void SetMouseMenuR();
//    void SetMouseMenu();
    void SetRect();
    void DrawInfoRt(QPainter &painter);
    void DrawChnRt(QPainter &painter);
    void DrawTRt(QPainter &painter);
//    void getXPoint();
//    void getYChn(WaveInfo &info);
    void SetChnShow();
    void CreateDeltaVirtualWave(int index,const QString& name);
    void CreateDCVirtualWave(const QString& name);
    void CreateHarmonicVirtualWave(int harm,const QString& name);
signals:
    void updateWave();
    void singleHa(int,int);
    void signalShowT0(bool);
    void signalWheel(int);
    void signalYPull(int,int,bool);
public slots:
    void slotGetHState(bool b);
    void slotGetHState(int t);
    void slotGetVState(int t);
    void slotGetlT(int t);
    void slotGetrT(int t);

    //左键消息
    void slotGetChn();//拾取通道
    void slotHideChn();//隐藏通道
    void slotOverlapChn();//重叠通道
    void slotPastChn();//插入通道
    void slotRevoke();//撤销选择
    void slotSetCol();//设置颜色
    void slotShowD();//显示离散点
    void slotYPull(bool b);//纵向站看
    void slotReverse();//反向展示
    void slotWaveAnalysis();//谐波频谱分析
    void slotUnCircAnalysis();//非周期分量分析
    void slotFindVal();//查找瞬时值
    void slotSetChnPar();//设置交流通道参数
    void slotSetUnChnPar();//设置非交流通道参数
    void slotSetDigitalPar();//设置数字通道参数
    //左键子菜单 衍生虚通道
    void slotDelta();//突变量
    void slotDCPart();//直流分量
    void slotHarmCompt();//谐波
    void slotWHWF();//海明窗滤波
    void slotOPDF();//一点差分滤波
    void slotSignalFreq();//信号频率（零交越法）
    void slotBaseFreq();//基波频率（DFT插值修正法）

    //右键消息
    void slotShowPorS(bool isP);//显示一次通道
    void slotShowTrue(bool b);//显示真有效值
    void slotShowBase(bool b);//显示基波有效值
    void slotShowAng(bool b);//显示相角
    void slotSelChn();//选择显示通道
    void slotRestore();//还原为最初状态//还原通道排列次序
    void slotShowAll();//显示所有隐藏的通道
    void slotHideDChn();//移仓没有变位的开关量通道
    void slotShowT0(bool);//显示录波触发点T0时标
    void slotGetShowT0(bool b);
};

#endif // WAVEINFOWIDGET_H
