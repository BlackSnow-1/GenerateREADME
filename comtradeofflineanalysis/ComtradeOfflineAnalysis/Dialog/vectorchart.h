#ifndef VECTORCHART_H
#define VECTORCHART_H

#include <QWidget>
#include <QPaintEvent>
#include "DrawDefinition.h"
class VectorUnit
{
public:
    int show;
    double p;//实部
    double i;//虚部
    double r;
    int nChn;
    QString strChnName;
    QColor col;
    VectorUnit(){show = 2;p = i = r=0;nChn=0;strChnName.clear();}
};
class VectorChart : public QWidget
{
    Q_OBJECT
public:
    explicit VectorChart(QWidget *parent = nullptr);
    void resizeEvent(QResizeEvent *event);
    void paintEvent(QPaintEvent *e);
    void SetList(const QList<VectorUnit> &list1,const QList<VectorUnit>& list2,float max1,float max2,bool isChangeStep,Qt::PenStyle LineType = Qt::SolidLine);
private:
    Qt::PenStyle m_LineType;
    float m_rStep1;
    float m_rStep2;
    float m_rBaseStep1;
    float m_rBaseStep2;
    QList<VectorUnit> m_List1;
    QList<VectorUnit> m_List2;
    double m_MaxR1;
    double m_MaxR2;
signals:

public slots:
    void slotZoomIn_1();//第一组放大
    void slotZoomOut_1();//第一组缩小
    void slotZoomR_1();//第一组还原
    void slotZoomIn_2();//第二组放大
    void slotZoomOut_2();//第二组缩小
    void slotZoomR_2();//第二组还原
};

#endif // VECTORCHART_H
