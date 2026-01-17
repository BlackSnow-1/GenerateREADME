#include "vectorchart.h"
#include<QPalette>
#include <QPainter>
#include <QPen>
#include<QDebug>
VectorChart::VectorChart(QWidget *parent)
    : QWidget{parent}
{
    setAutoFillBackground(true);
    setPalette(QPalette(Qt::black));
    setMinimumSize(QSize(50,50));
}
void VectorChart::resizeEvent(QResizeEvent *event)
{
    int w = rect().width();
    int h = rect().height();
    int r = w<h?w/2-10:h/2-20;
    int r1 = r - 40;
    if(r1<=1)
    {
        m_rStep1 = m_rStep2 = m_rBaseStep1 = m_rBaseStep2 = 0;
    }
    else
    {
        m_rStep1 = m_rBaseStep1 = fabs((float)r1/m_MaxR1);
        m_rStep2 = m_rBaseStep2 = fabs((float)r1/m_MaxR2);
    }
}
void VectorChart::paintEvent(QPaintEvent *e)
{
    QPainter painter(this);
    int w = rect().width();
    int h = rect().height();
    int r = w<h?w/2-10:h/2-20;
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(Qt::white));
    QPoint O =rect().center();
    painter.drawEllipse(O,r,r);
    painter.drawLine(O.x()-r,O.y(),O.x()+r,O.y());
    painter.drawLine(O.x(),O.y()-r,O.x(),O.y()+r);
    //第一组
    if(m_rStep1 != 0 &&m_rBaseStep1 != 0)
    {
        for(QList<VectorUnit>::iterator iter = m_List1.begin();iter != m_List1.end();++iter)
        {
            if(iter->show==false)
                continue;
            painter.setPen(QPen(iter->col,1,m_LineType));
            if(iter->r*m_rStep1 <2)
                continue;
            painter.drawLine(O.x(),O.y(),O.x() + iter->p*m_rStep1,O.y() - iter->i*m_rStep1);
            float r2 = m_rStep1*iter->r + 15;
            float x1 =  r2 * iter->p/iter->r;
            float y1 =  r2* iter->i/iter->r;
            QRect rt(O.x()+x1-12,O.y() - y1-12,24,24);
            painter.drawText(rt,Qt::AlignVCenter|Qt::AlignHCenter,iter->strChnName);
    //        Qt::PenStyle
            QPen pen(QBrush(iter->col),5,Qt::SolidLine,Qt::RoundCap);
            painter.setPen(pen);
            painter.drawPoint(QPoint(O.x() + iter->p*m_rStep1,O.y() - iter->i*m_rStep1));
        }
    }

    if(m_rStep2 != 0 && m_rBaseStep2 != 0)
    {
        for(QList<VectorUnit>::iterator iter = m_List2.begin();iter != m_List2.end();++iter)
        {
            if(iter->show==false)
                continue;
            painter.setPen(QPen(iter->col,1,m_LineType));
            if(iter->r*m_rStep2 <2)
                continue;
            painter.drawLine(O.x(),O.y(),O.x() + iter->p*m_rStep2,O.y() - iter->i*m_rStep2);
            float r2 = m_rStep2*iter->r + 15;
            float x1 =  r2 * iter->p/iter->r;
            float y1 =  r2* iter->i/iter->r;
            QRect rt(O.x()+x1-12,O.y() - y1-12,24,24);
            painter.drawText(rt,Qt::AlignVCenter|Qt::AlignHCenter,iter->strChnName);

            QPen pen(QBrush(iter->col),5,Qt::SolidLine,Qt::RoundCap);
            painter.setPen(pen);
            painter.drawPoint(QPoint(O.x() + iter->p*m_rStep2,O.y() - iter->i*m_rStep2));
        }
    }

//    painter.drawEllipse()
}
void VectorChart::SetList(const QList<VectorUnit> &list1,const QList<VectorUnit>& list2,float max1,float max2,bool isChangeStep,Qt::PenStyle LineType)
{
    m_LineType = LineType;
    m_List1 = list1;
    m_List2 = list2;
    m_MaxR1 = max1;
    m_MaxR2 = max2;
    if(max1 == -10000)
    {
        for(int i = 0;i<m_List1.size();i++)
        {
            if(m_MaxR1 <m_List1[i].r)
                m_MaxR1 = m_List1[i].r;
        }
    }
    if(max2 == -10000)
    {
        for(int i = 0;i<m_List2.size();i++)
        {
            if(m_MaxR2 <m_List2[i].r)
                m_MaxR2 = m_List2[i].r;
        }
    }

    int w = rect().width();
    int h = rect().height();
    int r = w<h?w/2-10:h/2-20;
    int r1 = r - 40;
    if(r1<=1)
    {

        m_rStep1 = m_rStep2 = m_rBaseStep1 = m_rBaseStep2 = 0;
    }
    else
    {
        if(isChangeStep)
        {
            m_rStep1 = m_rBaseStep1 = fabs((float)r1/m_MaxR1);
            m_rStep2 = m_rBaseStep2 = fabs((float)r1/m_MaxR2);
        }
    }
    update();
}

void VectorChart::slotZoomIn_1()//第一组放大
{
    m_rStep1 *=1.09;
    update();
}
void VectorChart::slotZoomOut_1()//第一组缩小
{
    m_rStep1 /=1.1;
    if(m_rStep1 < m_rBaseStep1)
        m_rStep1 = m_rBaseStep1;
    update();
}
void VectorChart::slotZoomR_1()//第一组还原
{
    m_rStep1 = m_rBaseStep1;
    update();
}
void VectorChart::slotZoomIn_2()//第二组放大
{
    m_rStep2 *=1.09;
//    qDebug()<<m_rStep2<<m_rBaseStep2;
    update();
}
void VectorChart::slotZoomOut_2()//第二组缩小
{
    m_rStep2 /=1.1;
    if(m_rStep2 < m_rBaseStep2)
        m_rStep2 = m_rBaseStep2;
    update();
}
void VectorChart::slotZoomR_2()//第一组还原
{
    m_rStep2 = m_rBaseStep2;
    update();
}
