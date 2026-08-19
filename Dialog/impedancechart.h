#ifndef IMPEDANCECHART_H
#define IMPEDANCECHART_H

#include "DrawDefinition.h"
#include <QWidget>
#include <QPaintEvent>
#include <QFont>
#include<QMouseEvent>
#define SIDE_WIDTH          60
#define MIN_GRIDPIX         24
#define MIN_P_RESVAL        25.0
#define MIN_S_RESVAL        55.0
class ImpedanceUnit
{
public:
    QString strName;
    double xR;
    double xJ;
    double R;
    double val;
    double angle;
    QColor col;
    ImpedanceUnit(){strName.clear();xR = xJ = val = angle = 0;}
};
class ImpedanceChart : public QWidget
{
    Q_OBJECT
public:
    explicit ImpedanceChart(QWidget *parent = nullptr);
    void paintEvent(QPaintEvent *e);
    void resizeEvent(QResizeEvent *event);
    void SetData(QList<ImpedanceUnit> &list);
    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
private:
    QFont m_Font;
//    QFont m_Font2;
    void SetRect();
    void DrawLeft(QPainter &painter);
    void DrawMid(QPainter &painter);
    void DrawBot(QPainter &painter);
    QRect m_LeftRt;
    QRect m_BotRt;
    QRect m_MidRt;
    QString m_strOM;
    int m_nPS;
    double m_MinVal;
    float m_Scarle;
    float m_Default1OM;//默认时1OM多少个像素点
    float m_ScarleOM;//实际绘制时使用的1OM 所用到的像素数
    QList<ImpedanceUnit> m_List;
public slots:
    void slotZoomIn();
    void slotZoomOut();
    void slotZoomR();
    void slotCutBmp();
signals:

};

#endif // IMPEDANCECHART_H
