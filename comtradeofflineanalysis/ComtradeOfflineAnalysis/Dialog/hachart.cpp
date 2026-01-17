#include "hachart.h"
#include <QPalette>
#include "DrawDefinition.h"
HAChart::HAChart(QWidget *parent)
    : QWidget{parent}
{
    m_Pos = 0;
    m_Max=0;
    m_pScrBarH = new QScrollBar(Qt::Horizontal,this);
    m_pScrBarH->setMinimumHeight(SCRBAR_WIDTH);
    setAutoFillBackground(true);
//    setPalette(QPalette(Qt::black));
    setMinimumHeight(180);
    m_Font.setFamily("Arial");
    m_Font.setPixelSize(FONT_HEIGHT);
    connect(m_pScrBarH,SIGNAL(valueChanged(int)),this,SLOT(slotHscrBar(int)));
}
void HAChart::setData(const QList<double> &list,const QColor &col)
{
    m_Pos = 0;
    m_Col = col;
    m_list.clear();
    m_Max = -999999;
    for(int i = 0;i<list.size();i++)
    {
        ChartUnit tmp;
        tmp.x = (i+1)*UNIT_W-CHART_W/2;
        tmp.id = i+2;
        tmp.val = list[i];
        if(m_Max<tmp.val)
            m_Max =tmp.val;
//        if( (tmp.x-CHART_W/2>=m_ChartRt.left() && tmp.x-CHART_W/2<m_ChartRt.right()) ||
//            (tmp.x+CHART_W/2>=m_ChartRt.left() && tmp.x+CHART_W/2<m_ChartRt.right())
//            )
//        {
//            tmp.bDraw =true;
//            tmp.xact = m_ChartRt.left()+tmp.x- m_Pos;
//        }
//        else
//            tmp.bDraw = false;
        m_list.push_back(tmp);
    }
    m_Max *=1.5;
    SetRect();
    update();
}
void HAChart::SetShow()
{
    int w = m_ChartRt.width();
    for(int i = 0;i<m_list.size();i++)
    {
        if( (m_list[i].x-CHART_W/2-m_Pos>=0 && m_list[i].x-CHART_W/2-m_Pos<w) ||
            (m_list[i].x+CHART_W/2-m_Pos>=0 && m_list[i].x+CHART_W/2-m_Pos<w)
            )
        {
            m_list[i].bDraw =true;
            m_list[i].xact = m_ChartRt.left()+ m_list[i].x- m_Pos;
        }
        else
            m_list[i].bDraw = false;
    }
}
void HAChart::paintEvent(QPaintEvent *e)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    SetShow();
//    QPoint zero(rect().left()+LEFT_W,rect().bottom()-BOT_H);
//    QRect rt0(rect().left(),rect().top(),LEFT_W,rect().height());
//    QRect rt1(rect().left(),zero.y(),rect().width(),BOT_H);
//    painter.fillRect(rt0,QBrush(QColor(64,64,64)));
//    painter.fillRect(rt1,QBrush(QColor(64,64,64)));
    double h = m_ChartRt.height();
    //图表
    painter.fillRect(m_ChartRt,QBrush(QColor(0,0,0)));
    painter.fillRect(m_FFtRt,QBrush(QColor(64,64,64)));
    if(m_Max >0)
    {

        for(int i = 0;i<m_list.size();i++)
        {
            if(m_list[i].bDraw)
            {
                QRect rt;//(zero.x()+UNIT_W-8,zero.y() - h * m_list[i]/m_Max,);
                rt.setLeft(m_list[i].xact-CHART_W/2);
                rt.setTop(m_ChartRt.bottom() - h*m_list[i].val/m_Max);
                rt.setRight(m_list[i].xact+CHART_W/2);
                rt.setBottom(m_ChartRt.bottom()-1);
                painter.fillRect(rt,QBrush(m_Col));
            }
        }
    }
    //下标
    painter.setPen(QPen(QColor(255,255,255)));
    painter.drawLine(m_FFtRt.left(),m_FFtRt.top(),m_FFtRt.right(),m_FFtRt.top());
    for(int i = 0;i<m_list.size();i++)
    {
        if(m_list[i].bDraw)
        {
            QRect rt;//(zero.x()+UNIT_W-8,zero.y() - h * m_list[i]/m_Max,);
            rt.setLeft(m_list[i].xact-CHART_W/2-5);
            rt.setTop(m_FFtRt.top());
            rt.setRight(m_list[i].xact+CHART_W/2+5);
            rt.setBottom(m_FFtRt.bottom()-1);
            painter.drawText(rt,Qt::AlignVCenter|Qt::AlignHCenter,QString::number(m_list[i].id));
        }
    }
    //尺
    painter.fillRect(m_RulerRt,QBrush(QColor(64,64,64)));
    painter.setPen(QPen(QColor(255,255,255)));
    painter.drawLine(m_RulerRt.right(),m_RulerRt.top(),m_RulerRt.right(),m_RulerRt.bottom());

    int index = 0;
    double pp = m_Max/h;
    if(m_Max>0)
    {
        while(1)
        {
           int h1 = index*RULER_H;
           int y = m_RulerRt.bottom()-h1;
           int y1 = rect().top();
           if(y-FONT_HEIGHT/2-2 >= y1)
           {
               QRect rt;
               rt.setLeft(rect().left());
               rt.setTop(y-FONT_HEIGHT/2-2);
               rt.setRight(rect().left()+LEFT_W-8);
               rt.setBottom(y+FONT_HEIGHT/2+2);
               painter.drawLine(rt.right()+4,y,rt.right()+8,y);
               painter.drawText(rt,Qt::AlignRight|Qt::AlignVCenter,QString("%1%").arg(QString::number(h1*pp,'f',3)));
           }
           else
               break;
           index++;
        }
    }
}
void HAChart::SetRect()
{
    int sz = m_list.size();
    int ww = (sz+2)*UNIT_W+LEFT_W;
    bool b=false;
    if(rect().width() < (sz+3)*UNIT_W+LEFT_W)
        b = true;
    else
        b = false;
    if(b)
    {
        m_pScrBarH->setRange(0,ww-rect().width());
        m_pScrBarH->setGeometry(rect().left(),rect().bottom()-SCRBAR_WIDTH,rect().width(),SCRBAR_WIDTH);
        m_pScrBarH->show();
        m_FFtRt.setRect(rect().left(),rect().bottom()-SCRBAR_WIDTH-BOT_H,rect().width(),BOT_H);
        m_RulerRt.setLeft(rect().left());
        m_RulerRt.setTop(rect().top());
        m_RulerRt.setRight(rect().left()+LEFT_W);
        m_RulerRt.setBottom(m_FFtRt.top());

    }
    else
    {
        m_FFtRt.setRect(rect().left(),rect().bottom()-BOT_H,rect().width(),BOT_H);
        m_pScrBarH->hide();
    }
    m_RulerRt.setLeft(rect().left());
    m_RulerRt.setTop(rect().top());
    m_RulerRt.setRight(rect().left()+LEFT_W);
    m_RulerRt.setBottom(m_FFtRt.top());
    m_ChartRt.setLeft(m_RulerRt.right());
    m_ChartRt.setTop(m_RulerRt.top());
    m_ChartRt.setRight(m_FFtRt.right());
    m_ChartRt.setBottom(m_FFtRt.top());
}
void HAChart::resizeEvent(QResizeEvent *event)
{
    SetRect();
}
void HAChart::slotHscrBar(int val)
{
    m_Pos = val;
    SetShow();
    update();
}
