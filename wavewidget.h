#ifndef WAVEWIDGET_H
#define WAVEWIDGET_H

#include "DrawDefinition.h"
#include <QWidget>
#include<QScrollBar>
#include<QWidget>
#include<QLabel>
#include<QPaintEvent>
#include<QPen>
#include <QKeyEvent>
#define     WAVE_PIX        1340.0
#define     RULE_INTERVAL   60.0
#define     RANGE_X         3000
#define     PIX_T           8
class RulerUnit
{
public:
    bool m_isDraw;//是否绘制
    int m_T;//当前标记的T点
    long long int m_Tus;//点给钱标记点T所对应的时间 单位us
    int m_x;//绘制的位置
    QString m_strMINSEC;//分秒
    QString m_strMS;//毫秒
    RulerUnit()
    {
        m_isDraw = false;
        m_T = -1;
        m_Tus = -1;
        m_x = 0;
        m_strMINSEC.clear();
        m_strMS.clear();
    }
};
class Ruler
{
public:
    QList<RulerUnit> m_RulerUnitList;
    void SetAbsolutelyRuler(double &xStep,double &pixinterval,ComtradeInfo *pComtradeInfo);//1x轴间隔 2两个标尺的间隔
    void SetShowRuler(QRect &rt,double &xStep,int& stT,int& endT);
    Ruler();
};
class WaveWidget:public QWidget
{
    Q_OBJECT
public:
    WaveWidget(ComtradeInfo *pComtradeInfo,QWidget *parent = nullptr);
    ~WaveWidget();
    QScrollBar *m_scrBarH;
    QScrollBar *m_scrBarV;
    void paintEvent(QPaintEvent *e);
    void resizeEvent(QResizeEvent *event);
    void mouseMoveEvent(QMouseEvent *ev);
    void mousePressEvent(QMouseEvent *ev);
    void wheelEvent(QWheelEvent *ev);
    void keyPressEvent(QKeyEvent *e);
 //   void mouseReleaseEvent(QMouseEvent *ev);
    int m_lT;//鼠标左键点下后画的竖线时间点
    int m_rT;//鼠标右键殿下后画的竖线时间点
private:
    ComtradeInfo *m_pComtradeInfo;
    void SetRect(bool isShowH,bool isShowV);
    void SetChnShow();
    void DrawUnitRt(QPainter &painter);
    void DrawRulerRt(QPainter &painter);
    void DrawWaveRt(QPainter &painter);
    void DrawChnRt(QPainter &painter);
    void DrawTRt(QPainter &painter);
    void DrawMark(QPainter &painter,const LabelInfo& info);
    void getXPoint();
    void getYChn();
//    void DrawDigitalWave(QPainter &painter,const int& y,const int &ystep,short *pData);
    int GetTfromPix(QPoint &pt);
    void SetRange();
    bool isRectInRect(QRect rt,QRect rtB);
    bool isRectInRectLR(int l,int r,QRect rt);
    QFont m_Font;
    QRect m_UnitRt;//时间单位矩形区
    QRect m_RulerRt;//时间标尺矩形区
    QRect m_WaveRt;//波形区域
    QRect m_ChnRt;//通道标记区
    QRect m_TRt;
    double m_xStep;
    double m_minStep;
    int m_nPS;//显示一次值 = 0 二次值1
    int m_posX;//像素位置，不是T位置，也不是滚动条位置
    int m_posY;//像素位置，不是T位置
    int m_xStT;//
    int m_xEndT;//m_xStT  m_xEndT 用于提供需要绘制的数据点的起始及终止，需要注意的是两个数值描述的为闭区间
    bool m_isShowL;
    bool m_isShowR;
    bool m_isShowT0;//显示T0
    QPen m_lPen;
    QPen m_rPen;
    QPen m_T0Pen;
    Ruler m_Ruler;

    int m_HideIndex;//0 show all  1 show vector hide other 2 show sequ hide other  3 show impe
    QList<int> m_VecShowChnList;
    QList<int> m_SequShowChnList;
    QList<int> m_ImpeShowChnList;
public slots:
    void slotHscrBar(int);
    void slotVscrBar(int);
    void slotXZoomIn();//放大T1-T2
    void slotXZoomIn1();//放大
    void slotXZoomOut();//全屏
    void slotXZoomOut1();//缩小
    void slotXZoomR();//换原显示
    void slotShowPorS(bool isP);
    void slotGetlT(int);
    void slotGetrT(int);
    void slotShowChn(int index,QList<int>& list);
    void slotUpdate();
    void slotUpdatePos();
    void slotShowT0(bool);
    void slotVWheelMv(int);
    void slotAllYPull(bool);
    void slotYPull(int,int,bool);
signals:
    void scrHBarShowSingal(bool);
    void scrHBarSingal(int);
    void scrVBarSingal(int);
    void leftT(int T);
    void rightT(int T);
    void showPSsingle(bool);
};

#endif // WAVEWIDGET_H
