#include "impedancechart.h"
#include <QPainter>
#include <QPalette>
#include <QPainterPath>
#include <QTransform>
ImpedanceChart::ImpedanceChart(QWidget *parent)
    : QWidget{parent}
{
    m_ScarleOM = m_Default1OM = 3.0;
    setMinimumHeight(350);
    setMinimumWidth(350);
    m_strOM = tr("-OM");
    if(m_nPS == 0)
    {
        m_MinVal = MIN_P_RESVAL;
    }
    else
    {
        m_MinVal = MIN_S_RESVAL;
    }
    setAutoFillBackground(true);
    setPalette(QPalette(Qt::black));
    m_Font.setFamily("Arial");
    m_Font.setPixelSize(FONT_HEIGHT);
//    m_Font2.setFamily("Arial");
//    m_Font2.setPixelSize(FONT_HEIGHT);
    SetRect();
}

void ImpedanceChart::SetRect()
{
    m_LeftRt.setRect(rect().left(),rect().top(),SIDE_WIDTH,rect().height()-SIDE_WIDTH);
    m_BotRt.setRect(m_LeftRt.right(),rect().bottom()-SIDE_WIDTH,rect().width()-m_LeftRt.width(),SIDE_WIDTH);
    m_MidRt.setLeft(m_LeftRt.right());
    m_MidRt.setTop(m_LeftRt.top());
    m_MidRt.setRight(rect().right());
    m_MidRt.setBottom(m_BotRt.top());
}
void ImpedanceChart::mousePressEvent(QMouseEvent *event)
{

}
void ImpedanceChart::mouseReleaseEvent(QMouseEvent *event)
{

}
void ImpedanceChart::mouseMoveEvent(QMouseEvent *event)
{

}
void ImpedanceChart::resizeEvent(QResizeEvent *event)
{
    SetRect();
}
void ImpedanceChart::SetData(QList<ImpedanceUnit> &list)
{
    m_List = list;
    update();
}
void ImpedanceChart::DrawLeft(QPainter &painter)
{
    painter.fillRect(m_LeftRt,QBrush(QColor(64,64,64)));
    painter.setPen(QPen(Qt::white));
    painter.drawLine(m_LeftRt.right()-1,m_LeftRt.top(),m_LeftRt.right()-1,m_LeftRt.bottom());
    int index = 0;
    int centerY = m_LeftRt.center().y();
    float chk = (float)MIN_GRIDPIX/m_ScarleOM;
    while(1)
    {
        int h = index*MIN_GRIDPIX;
        int y1 = centerY - h;
        if(y1 <= m_LeftRt.top())
            break;
        painter.drawLine(m_LeftRt.right()-4,y1,m_LeftRt.right()-1,y1);
        double numom = (double)h/m_ScarleOM;
        QString strom;
        if(numom>=10)
            strom = QString::number((int)numom);
        else
        {
            if(numom == (int)numom)
                strom = QString::number((int)numom);
            else
                strom = QString::number(numom,'f',1);
        }
        QString str =QString("%1%2").arg(strom).arg(m_strOM);
        painter.drawText(QRect(m_LeftRt.left(),y1-8,m_LeftRt.width()-5,16),Qt::AlignRight|Qt::AlignVCenter,str);
        index++;
    }
    index = 1;
    while(1)
    {
        int h = index*MIN_GRIDPIX;
        int y1 = centerY + h;
        if(y1 >= m_LeftRt.bottom())
            break;
        painter.drawLine(m_LeftRt.right()-4,y1,m_LeftRt.right()-1,y1);
        double numom = (double)h/m_ScarleOM;
        QString strom;
        if(numom>=10)
            strom = QString::number((int)numom);
        else
        {
            if(numom == (int)numom)
                strom = QString::number((int)numom);
            else
                strom = QString::number(numom,'f',1);
        }
        QString str =QString("-%1%2").arg(strom).arg(m_strOM);
        painter.drawText(QRect(m_LeftRt.left(),y1-8,m_LeftRt.width()-5,16),Qt::AlignRight|Qt::AlignVCenter,str);
        index++;
    }
}
void ImpedanceChart::DrawMid(QPainter &painter)
{
 //   painter.fillRect(m_MidRt,QBrush(Qt::black));
    painter.setPen(QPen(QColor(60,60,60)));
    QPoint O(m_MidRt.center());
    int index = 1;
    while(1)
    {
        int y1 = O.y()-index*MIN_GRIDPIX;
        if(y1 <=m_MidRt.top())
            break;
        painter.drawLine(m_MidRt.left(),y1,m_MidRt.right(),y1);
        index++;
    }
    index = 1;
    while(1)
    {
        int y1 = O.y() + index*MIN_GRIDPIX;
        if(y1 >=m_MidRt.bottom())
            break;
        painter.drawLine(m_MidRt.left(),y1,m_MidRt.right(),y1);
        index++;
    }
    index = 1;
    while(1)
    {
        int x1 = O.x() - index*MIN_GRIDPIX;
        if(x1 <=m_MidRt.left())
            break;
        painter.drawLine(x1,m_MidRt.top(),x1,m_MidRt.bottom());
        index++;
    }
    index = 1;
    while(1)
    {
        int x1 = O.x() + index*MIN_GRIDPIX;
        if(x1 >=m_MidRt.right())
            break;
        painter.drawLine(x1,m_MidRt.top(),x1,m_MidRt.bottom());
        index++;
    }
    painter.setPen(QPen(Qt::white));
    painter.drawLine(m_MidRt.left(),O.y(),m_MidRt.right(),O.y());
    painter.drawLine(O.x(),m_MidRt.top(),O.x(),m_MidRt.bottom());
    QPainterPath path;
    path.moveTo(O.x(),m_MidRt.top());
    path.lineTo(O.x()-3,m_MidRt.top()+8);
    path.lineTo(O.x()+3,m_MidRt.top()+8);
    path.lineTo(O.x(),m_MidRt.top());
    painter.drawPath(path);
    painter.fillPath(path,Qt::white);
    painter.drawText(QRect(O.x()+4,m_MidRt.top(),60,60),Qt::AlignLeft|Qt::AlignTop,"jX");
    path.clear();
    path.moveTo(m_MidRt.right(),O.y());
    path.lineTo(m_MidRt.right()-8,O.y()-3);
    path.lineTo(m_MidRt.right()-8,O.y()+3);
    path.lineTo(m_MidRt.right(),O.y());
    painter.drawPath(path);
    painter.fillPath(path,Qt::white);
    painter.drawText(QRect(m_MidRt.right()-50,O.y()-50,49,47),Qt::AlignRight|Qt::AlignBottom,"R");

    for(int i = 0;i<m_List.size();i++)
    {
        QPen pen(QBrush(m_List[i].col),1,Qt::DashLine);
        int x1 = O.x()+m_List[i].xR*m_ScarleOM;
        int y1 = O.y()-m_List[i].xJ*m_ScarleOM;
        painter.setPen(pen);
        painter.drawLine(O.x(),O.y(),x1,y1);
        QPen pen1(QBrush(m_List[i].col),5,Qt::SolidLine);
        painter.setPen(pen1);
        painter.drawPoint(x1,y1);
        int x2 = O.x() + (m_List[i].R + 8)*m_ScarleOM*m_List[i].xR/m_List[i].R;
        int y2 = O.y() - (m_List[i].R + 8)*m_ScarleOM*m_List[i].xJ/m_List[i].R;

//        if(m_List[i].xR == 0)
//            y2 = y1;
//        else
//            y2 = y1 - 6*m_List[i].xJ/m_List[i].xR;
        painter.setPen(QPen(m_List[i].col));
        painter.drawText(QRect(x2-8,y2-8,16,16),Qt::AlignCenter,m_List[i].strName);
    }
}
void ImpedanceChart::DrawBot(QPainter &painter)
{
    painter.fillRect(m_BotRt,QBrush(QColor(64,64,64)));
    painter.save();
//    painter.rotate(+10);//旋转90度
    painter.rotate(-90);//旋转90度
    int ww1 = m_MidRt.center().x()- rect().left();
    int ww2 = m_MidRt.height()/2;
    int mvY = ww1-ww2;
    painter.translate(-1*m_MidRt.height(),0);
    painter.setPen(QPen(Qt::white));
//    painter.translate(10,10);
    int ww = m_BotRt.width();
    painter.drawLine(rect().left(),m_BotRt.left(),rect().left(),m_BotRt.right());

    int index = 1;
    int centerY = m_BotRt.center().x();
    while(1)
    {
        int h = index*MIN_GRIDPIX;
        int y1 = centerY - h;
        if(y1 <= m_BotRt.left())
            break;
        painter.drawLine(rect().left()-4,y1,rect().left()-1,y1);
        double numom = (double)h/m_ScarleOM;
        QString strom;
        if(numom>=10)
            strom = QString::number((int)numom);
        else
        {
            if(numom == (int)numom)
                strom = QString::number((int)numom);
            else
                strom = QString::number(numom,'f',1);
        }
        QString str =QString("-%1%2").arg(strom).arg(m_strOM);
        painter.drawText(QRect(rect().left()-SIDE_WIDTH,y1-8,SIDE_WIDTH-5,16),Qt::AlignRight|Qt::AlignVCenter,str);
        index++;
    }
    index = 0;
    while(1)
    {
        int h = index*MIN_GRIDPIX;
        int y1 = centerY + h;
        if(y1 >= m_BotRt.right())
            break;
        painter.drawLine(rect().left()-4,y1,rect().left()-1,y1);
        double numom = (double)h/m_ScarleOM;
        QString strom;
        if(numom>=10)
            strom = QString::number((int)numom);
        else
        {
            if(numom == (int)numom)
                strom = QString::number((int)numom);
            else
                strom = QString::number(numom,'f',1);
        }
        QString str =QString("%1%2").arg(strom).arg(m_strOM);
        painter.drawText(QRect(rect().left()-SIDE_WIDTH,y1-8,SIDE_WIDTH-5,16),Qt::AlignRight|Qt::AlignVCenter,str);
        index++;
    }
    painter.restore();
}
void ImpedanceChart::paintEvent(QPaintEvent *e)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing,true);
//    painter.setFont(m_Font);
    DrawMid(painter);
    QRect rt(rect().left(),m_LeftRt.bottom(),m_LeftRt.width()+2,m_BotRt.height()+2);
    painter.fillRect(rt,QBrush(QColor(64,64,64)));
    DrawBot(painter);
    DrawLeft(painter);
}
void ImpedanceChart::slotZoomIn()
{
    m_ScarleOM *= 1.07;
    update();
}
void ImpedanceChart::slotZoomOut()
{
    m_ScarleOM /= 1.07;
    update();
}
void ImpedanceChart::slotZoomR()
{
    m_ScarleOM = m_Default1OM;
    update();
}
void ImpedanceChart::slotCutBmp()
{

}
