#ifndef HACHART_H
#define HACHART_H

#include <QWidget>
#include<QPainter>
#include<QPaintEvent>
#include<QFont>
#include <QScrollBar>
#define LEFT_W 60
#define BOT_H       17
#define UNIT_W      20
#define CHART_W     8
#define RULER_H     50
class ChartUnit
{
public:
    ChartUnit(){bDraw=false;}
    bool bDraw;
    double val;
    int x;
    int xact;
    int id;
};
class HAChart : public QWidget
{
    Q_OBJECT
public:
    explicit HAChart(QWidget *parent = nullptr);
    void setData(const QList<double> &list,const QColor &col);
    void paintEvent(QPaintEvent *e);
    void resizeEvent(QResizeEvent *event);
private:
    double m_Max;
    int m_Pos;
    QColor m_Col;
    QList<ChartUnit> m_list;
    QFont m_Font;
    QScrollBar *m_pScrBarH;
    QRect m_RulerRt;
    QRect m_ChartRt;
    QRect m_FFtRt;
    void SetShow();
    void SetRect();
public slots:
    void slotHscrBar(int val);
signals:

};

#endif // HACHART_H
