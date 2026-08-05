#include "wavewidget.h"
#include <QPainter>
#include <QDebug>
#include <QPainterPath>
#include "DrawDefinition.h"
#include <QFontMetrics>
Ruler::Ruler()
{

}
void Ruler::SetAbsolutelyRuler(double &xStep,double &pixinterval,ComtradeInfo *pComtradeInfo)
{
    if(pComtradeInfo->m_pTm==nullptr)
        return;
    m_RulerUnitList.clear();
    double dT = pixinterval/xStep;
    if(dT*xStep != pixinterval)
        dT++;
    if(dT<200)
    {
        dT = 200;
    }
    double i = 0;
    while(i*dT < pComtradeInfo->m_Data.m_nTotalSection)
    {
        RulerUnit tmp;
        tmp.m_T = dT*i;
        tmp.m_Tus = pComtradeInfo->m_pTm[tmp.m_T];
        double ms4 = (double)tmp.m_Tus/1000.0f;
        int ms1 = tmp.m_Tus/1000;
        int ms2 = ms1%1000;
        double ms3 = ms4-ms1;
        double ms = ms2+ms3;
        int ms0 = tmp.m_Tus/1000;
        int tmsec = (ms0/1000)%60;
        int tmmin = ((ms0/1000)/60)%60;
        int tmhour = ((ms0/1000)/60)/60;
        tmp.m_strMS = QString::number(ms,'f',2);
        if(tmsec == 0 && tmmin == 0 && tmhour == 0)
        {
            tmp.m_strMINSEC.clear();
        }
        else
        {
            if(tmhour == 0)
            {
                tmp.m_strMINSEC = QString("%1:%2").arg(tmmin,2,10,QChar('0')).arg(tmsec,2,10,QChar('0'));
            }
            else
            {
                tmp.m_strMINSEC = QString("%1:%2:3").arg(tmhour).arg(tmmin,2,10,QChar('0')).arg(tmsec,2,10,QChar('0'));
            }
        }
        m_RulerUnitList.push_back(tmp);
        i += 1.0f;
    }
}
void Ruler::SetShowRuler(QRect &rt,double &xStep,int& stT,int& endT)
{
   // double dT = pixinterval/xStep;
   for(QList<RulerUnit>::iterator iter = m_RulerUnitList.begin();iter != m_RulerUnitList.end();++iter)
   {
       if(iter->m_T>=stT && iter->m_T <=endT)
       {
           iter->m_isDraw = true;
           iter->m_x = rt.left() + (iter->m_T-stT)*xStep;
       }
       else
       {
           iter->m_isDraw = false;
       }
   }
}

WaveWidget::WaveWidget(ComtradeInfo *pComtradeInfo,QWidget *parent)
{
    setFocusPolicy(Qt::WheelFocus);
    if(pComtradeInfo == nullptr)
        return;
    m_pComtradeInfo = pComtradeInfo;
    setMouseTracking(false);
    m_xStep = 1.0;
    m_isShowT0 = false;
    m_posX = m_posY = 0;
    m_lT = m_rT = 0;
    m_isShowL = false;
    m_isShowR = true;
    m_lPen = QPen(QBrush(QColor(255,0,255)),1,Qt::DashLine);
    m_rPen = QPen(QBrush(QColor(254,127,0)),1,Qt::DashLine);
    m_T0Pen = QPen(QBrush(QColor(0,162,232)),1,Qt::DashLine);
    if(pComtradeInfo->m_Data.ChannelA.size() == 0)
        m_nPS=0;//显示一次值 = 0 二次值1;
    else
        m_nPS= pComtradeInfo->m_Data.ChannelA[0].m_nPS;
    m_pComtradeInfo->SetPos();
    m_minStep = double(WAVE_PIX)/(double)m_pComtradeInfo->m_Data.m_nTotalSection;
    if(m_xStep < m_minStep)
        m_xStep = m_minStep;
    double rulerinterval = RULE_INTERVAL;
    m_Ruler.SetAbsolutelyRuler(m_xStep,rulerinterval,m_pComtradeInfo);
    setMinimumHeight(SCRBAR_WIDTH+RULER_HEIGHT+T_HEIGHT+SCRBAR_WIDTH+20);
    setMinimumWidth(CHN_WIDTH+SCRBAR_WIDTH+80);
    m_scrBarH = new QScrollBar(Qt::Horizontal,this);
    m_scrBarH->setMinimumHeight(SCRBAR_WIDTH);
    m_scrBarH->setMaximumHeight(SCRBAR_WIDTH);
    m_scrBarV = new QScrollBar(Qt::Vertical,this);
    m_scrBarV->setMinimumWidth(SCRBAR_WIDTH);
    m_scrBarV->setMaximumWidth(SCRBAR_WIDTH);
    showMaximized();
    m_Font.setFamily("Arial");
    m_Font.setPixelSize(FONT_HEIGHT);
    connect(m_scrBarH,SIGNAL(valueChanged(int)),this,SLOT(slotHscrBar(int)));
    connect(m_scrBarV,SIGNAL(valueChanged(int)),this,SLOT(slotVscrBar(int)));
}

WaveWidget::~WaveWidget()
{

}
void WaveWidget::SetRect(bool isShowH,bool isShowV)
{
    m_UnitRt.setRect(rect().left(),rect().top(),CHN_WIDTH,RULER_HEIGHT);//时间单位矩形区

    m_RulerRt.setLeft(m_UnitRt.right());
    m_RulerRt.setTop(m_UnitRt.top());
    int rectright = rect().right();
    if(isShowV)
        m_RulerRt.setRight(rect().right()-SCRBAR_WIDTH);
    else
        m_RulerRt.setRight(rect().right());
    m_RulerRt.setBottom(m_UnitRt.bottom());

    m_TRt.setLeft(m_UnitRt.left());
    if(isShowH)
    {
        m_TRt.setTop(rect().bottom()-SCRBAR_WIDTH*2);
        m_TRt.setBottom(rect().bottom()-SCRBAR_WIDTH);
    }
    else
    {
        m_TRt.setTop(rect().bottom()-SCRBAR_WIDTH);
        m_TRt.setBottom(rect().bottom());
    }
    m_TRt.setRight(m_RulerRt.right());

    m_ChnRt.setLeft(m_UnitRt.left());
    m_ChnRt.setTop(m_UnitRt.bottom());
    m_ChnRt.setRight(m_UnitRt.right());
    m_ChnRt.setBottom(m_TRt.top());

    m_WaveRt.setLeft(m_ChnRt.right());
    m_WaveRt.setTop(m_RulerRt.bottom());
    m_WaveRt.setRight(m_RulerRt.right());
    m_WaveRt.setBottom(m_TRt.top());
}

void WaveWidget::DrawUnitRt(QPainter &painter)
{
    painter.fillRect(m_UnitRt,QBrush(QColor(64,64,64)));
    painter.setPen(QColor(225,225,225));
    painter.drawLine(m_UnitRt.left(),m_UnitRt.bottom()-1,m_UnitRt.right(),m_UnitRt.bottom()-1);
//    painter.drawText(1,1,1,1,1,"");
    painter.drawText(QRect(m_UnitRt.left()+3,m_UnitRt.top(),m_UnitRt.width()-3,m_UnitRt.height()/2-3),Qt::AlignLeft|Qt::AlignVCenter,"m:s");
    painter.drawText(QRect(m_UnitRt.left()+3,m_UnitRt.top()+m_UnitRt.height()/2-3,m_UnitRt.width()-3,m_UnitRt.height()/2-3),Qt::AlignLeft|Qt::AlignVCenter,"ms");
}
void WaveWidget::DrawRulerRt(QPainter &painter)
{
    painter.fillRect(m_RulerRt,QBrush(QColor(64,64,64)));
    QPen pen(QColor(225,225,225));
    double rulerinterval = RULE_INTERVAL;
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
    painter.drawLine(m_RulerRt.left(),m_RulerRt.bottom()-1,m_RulerRt.right(),m_RulerRt.bottom()-1);
    int y1 = m_RulerRt.top();
    int y2 = m_RulerRt.top()+m_RulerRt.height()/2-3;
    int height1_2 = m_RulerRt.height()/2-3;
    int wdth = RULE_INTERVAL;
    for(QList<RulerUnit>::iterator iter = m_Ruler.m_RulerUnitList.begin();iter != m_Ruler.m_RulerUnitList.end();++iter)
    {
        if(iter->m_isDraw)
        {
            painter.drawText(QRect(iter->m_x- wdth/2,y1,wdth,height1_2),Qt::AlignCenter,iter->m_strMINSEC);
            painter.drawText(QRect(iter->m_x- wdth/2,y2,wdth,height1_2),Qt::AlignCenter,iter->m_strMS);
            painter.drawLine(iter->m_x,m_RulerRt.bottom()-4,iter->m_x,m_RulerRt.bottom()-1);
        }
    }
}
bool WaveWidget::isRectInRect(QRect rt,QRect rtB)
{
    QPoint  pt[4];
    pt[0] = rt.topLeft();
    pt[1] = rt.topRight();
    pt[2] = rt.bottomLeft();
    pt[3] = rt.bottomRight();
    for(int i = 0;i<4;i++)
    {
        if(!rtB.contains(pt[i]))
            return false;
    }
    return true;
}
bool WaveWidget::isRectInRectLR(int l,int r,QRect rt)
{
//    QPoint pt(l,rt.center().y());
    return false;
}
void WaveWidget::DrawMark(QPainter &painter,const LabelInfo& info)
{
    bool isDraw = true;
    if(!info.m_isShow)
        return;
    if(info.m_T <m_xStT ||info.m_T > m_xEndT)
        return;
    QList<WaveDrawInfo>::iterator iter = m_pComtradeInfo->GetLineShowIndexIter(info.m_Chn,info.m_AorD);
    if(iter == m_pComtradeInfo->m_WaveDrawList.end())
        return;
    if(!iter->m_isDraw)
        return;
    int index = -1;
    for(int i = 0;iter->m_DrawList.size();i++)
    {
        if(iter->m_DrawList[i].m_Chn == info.m_Chn && iter->m_DrawList[i].m_AorD == info.m_AorD)
        {
            index = i;
            break;
        }
    }
    if(index == -1)
        return;
    if(!iter->m_DrawList[index].m_isShow)
        return;
    int xPt = (info.m_T- m_xStT)*m_xStep + m_WaveRt.left();
    int yPt =-1000;
    float yValue = -1;
    QList<WaveInfo>::iterator iter2 =  m_pComtradeInfo->GetWaveUnit(info.m_Chn,info.m_AorD);
    if(iter2 == m_pComtradeInfo->m_WaveList.end())
        return;
    double tmpScale = iter2->m_yBaseStep * iter2->m_yUserScale;
    if(info.m_AorD == 0)
    {
        vector<ChnDataA>::iterator iter1 = m_pComtradeInfo->m_Data.GetChnA(info.m_Chn);
        yValue = iter1->m_pFData[info.m_T];
    }
    else if(info.m_AorD == 1)
    {
        vector<ChnDataD>::iterator iter1 = m_pComtradeInfo->m_Data.GetChnD(info.m_Chn);
        int a = info.m_T/16;
        int b = info.m_T%16;
        short v =  (iter1->m_pBasicData[a]>>b)&0x0001;
        yValue = v;
    }
    else if(info.m_AorD == 2)
    {
        vector<ChnDataA>::iterator iter1 = m_pComtradeInfo->GetAddList(info.m_Chn);
        yValue = iter1->m_pFData[info.m_T];
    }
    else
        return;

    yPt = iter->m_yMidView - yValue * tmpScale;
    if(!m_WaveRt.contains(xPt,yPt))
        return;

    QFontMetrics fm(font());
    int width = fm.horizontalAdvance(info.m_strInfo) + 4;
    int height = fm.height()+4;

    QRect rtMark;
    int ytop = iter->m_yTopView +1 + info.m_yAdd;
    QPoint ptM;
//    qDebug()<<xPt<<info.m_xAdd<<width<<xPt+30+info.m_xAdd + width<<m_WaveRt;
//    qDebug()<<xPt<<info.m_xAdd<<width<<xPt-30-info.m_xAdd -width<<m_WaveRt;
    if(m_WaveRt.contains(xPt+30+info.m_xAdd + width,m_WaveRt.center().y()))
    {
        int xl = xPt+30+info.m_xAdd;
        rtMark.setRect(xl,ytop,width,height);
        ptM.setX(rtMark.left());
        ptM.setY(rtMark.center().y());
    }
    else if(m_WaveRt.contains(xPt-30-info.m_xAdd-width,m_WaveRt.center().y()))
    {
        int xl = xPt-30-info.m_xAdd-width;
        rtMark.setRect(xl,ytop,width,height);
        ptM.setX(rtMark.right());
        ptM.setY(rtMark.center().y());
    }
    else
        return;
//    QRect rtMark(xPt+30+info.m_xAdd,iter->m_y)
    QBrush bsh(QColor(64,64,64,140));
    painter.fillRect(rtMark,bsh);
    QPen pen(iter2->m_LineCol);
    painter.setPen(pen);
    painter.drawRect(rtMark);
    painter.drawText(rtMark,Qt::AlignCenter,info.m_strInfo);
    painter.drawLine(ptM,QPoint(xPt,yPt));
    QPen pen1(QBrush(iter2->m_LineCol),5,Qt::SolidLine);
    painter.setPen(pen1);
    painter.drawPoint(QPoint(xPt,yPt));
}
void WaveWidget::DrawWaveRt(QPainter &painter)
{
    painter.fillRect(m_WaveRt,QBrush(QColor(0,0,0)));
    for(int i = 0;i<m_pComtradeInfo->m_WaveDrawList.size();i++)
    {
        bool b = m_pComtradeInfo->m_WaveDrawList[i].isAllHide();
        if(!b && m_pComtradeInfo->m_WaveDrawList[i].m_isDraw)//存在曲线
        {
            painter.setPen(Qt::gray);
            int curyMid = m_pComtradeInfo->m_WaveDrawList[i].m_yMidView;
            painter.drawLine(m_WaveRt.left(),curyMid,m_WaveRt.right(),curyMid);
            int x0=0,y0=0;
            int xold = 0,yold = 0;
            int pixT = 1.0f/m_xStep;
            for(int j = 0;j<m_pComtradeInfo->m_WaveDrawList[i].m_DrawList.size();j++)
            {
                QPainterPath path;
                if(!m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_isShow)
                    continue;
                int curdrawAorD = m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_AorD;
                int curdrawChn = m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_Chn;
                if(curdrawAorD == 0 || curdrawAorD == 2)
                {
                    vector<ChnDataA>::iterator iter;
                    if(curdrawAorD == 0)
                    {
                        iter = m_pComtradeInfo->m_Data.GetChnA(curdrawChn);
                        if(iter == m_pComtradeInfo->m_Data.ChannelA.end())
                            continue;
                    }
                    else
                    {
                        iter = m_pComtradeInfo->GetAddList(curdrawChn);
                        if(iter == m_pComtradeInfo->m_addList.end())
                            continue;
                    }

                    double tmpScale=1;// = m_pComtradeInfo->GetWaveUnit(curdrawChn,curdrawAorD)->m_yBaseStep
                                    //  * m_pComtradeInfo->GetWaveUnit(curdrawChn,curdrawAorD)->m_yUserScale;

                    QList<WaveInfo>::iterator iterTmp = m_pComtradeInfo->GetWaveUnit(curdrawChn,curdrawAorD);
                    if(iterTmp == m_pComtradeInfo->m_WaveList.end())
                        continue;
                    if(iterTmp->m_bYPull)
                        tmpScale = iterTmp->m_yBaseStepYPull *iterTmp->m_yUserScale;
                    else
                        tmpScale = iterTmp->m_yBaseStep * iterTmp->m_yUserScale;
//                    qDebug()<<tmpScale<<iterTmp->m_yBaseStep<<iterTmp->m_yUserScale;
                    if(pixT<PIX_T)
                    {
                        for(int k = m_xStT;k<=m_xEndT;k++)
                        {
                            if(k==m_xStT)
                            {
                                x0 = m_WaveRt.left()+m_xStep*(k-m_xStT);
                                y0 = curyMid - iter->m_pFData[k] * tmpScale;
                                path.moveTo(QPointF(x0,y0));
                            }
                            else
                            {
                                x0 = m_WaveRt.left()+m_xStep*(k-m_xStT);
                                y0 = curyMid - iter->m_pFData[k]* tmpScale;
                                path.lineTo(QPoint(x0,y0));
                            }
                        }
                    }
                    else
                    {
                        for(int k = m_xStT;k<=m_xEndT;k += pixT)
                        {
                            if(k==m_xStT)
                            {
                                x0 = m_WaveRt.left()+m_xStep*(k-m_xStT);
                                y0 = curyMid - iter->m_pFData[k] * tmpScale;
                                path.moveTo(QPointF(x0,y0));
                                for(int m = 1;m<PIX_T;m++)
                                {
                                    x0 = m_WaveRt.left()+m_xStep*(k-m_xStT+m);
                                    y0 = curyMid - iter->m_pFData[k+m] * tmpScale;
                                    path.lineTo(QPoint(x0,y0));
                                }
                            }
                            else
                            {

                                for(int m = 1;m<PIX_T;m++)
                                {
                                    if(k+m<=m_xEndT)
                                    {
                                        x0 = m_WaveRt.left()+m_xStep*(k-m_xStT+m);
                                        y0 = curyMid - iter->m_pFData[k+m]* tmpScale;
                                        path.lineTo(QPoint(x0,y0));
                                    }
                                }
                            }
                        }
                    }
//                    qDebug()<<curdrawChn<<curdrawAorD<<m_pComtradeInfo->GetWaveUnit(curdrawChn,curdrawAorD)->m_LineCol;
                    painter.setPen(QPen(m_pComtradeInfo->GetWaveUnit(curdrawChn,curdrawAorD)->m_LineCol));
                    painter.drawPath(path);
                }//if(curdrawAorD == 0 || curdrawAorD == 2)
                else if(curdrawAorD == 1)
                {
                    vector<ChnDataD>::iterator iter = m_pComtradeInfo->m_Data.GetChnD(curdrawChn);
                    if(iter == m_pComtradeInfo->m_Data.ChannelD.end())
                        continue;
                    //绘制数字
                    painter.setPen(m_pComtradeInfo->m_WaveList[i].m_LineCol);
                    int index = 0;
                    int add = 0;
                    QPainterPath path;
                    int stepY = m_pComtradeInfo->GetWaveUnit(curdrawChn,curdrawAorD)->m_yBaseStep;
                    if(pixT<2)
                    {
                        for(int k = m_xStT;k<=m_xEndT;k++)
                        {
                            index = k/16;
                            add = k%16;
                            short val = (iter->m_pBasicData[index]>>add)&0x0001;
                            if(k == m_xStT)
                                path.moveTo(m_WaveRt.left(),curyMid - stepY*val);
                            else
                                path.lineTo(m_WaveRt.left()+(k-m_xStT)*m_xStep,curyMid - stepY*val);
                        }
                    }
                    else
                    {
                        short oldval = 0;
                        short val = 0;
                        for(int k = m_xStT;k<=m_xEndT;k+= pixT)
                        {
                            if(k==m_xStT)
                            {
                                index = k/16;
                                add = k%16;
                                oldval = val = (iter->m_pBasicData[index]>>add)&0x0001;
                                path.moveTo(m_WaveRt.left(),curyMid - stepY*val);
                                if(k+pixT-1 <=m_xEndT)
                                {
                                    index = (k+pixT-1)/16;
                                    add = (k+pixT-1)%16;
                                    val = (iter->m_pBasicData[index]>>add)&0x0001;
                                    path.lineTo(m_WaveRt.left()+(k+pixT-1-m_xStT)*m_xStep,curyMid - stepY*val);
                                }
                            }
                            else
                            {
                                index = k/16;
                                add = k%16;
                                oldval = val = (iter->m_pBasicData[index]>>add)&0x0001;
                                path.lineTo(m_WaveRt.left()+(k-m_xStT)*m_xStep,curyMid - stepY*val);
                                if(k+pixT-1<=m_xEndT)
                                {
                                    index = (k+pixT-1)/16;
                                    add = (k+pixT-1)%16;

                                    short val = (iter->m_pBasicData[index]>>add)&0x0001;
                                    path.lineTo(m_WaveRt.left()+(k+pixT-1-m_xStT)*m_xStep,curyMid- stepY*val);
                                }
                            }
                        }
                    }
                    painter.setPen(QPen(m_pComtradeInfo->GetWaveUnit(curdrawChn,curdrawAorD)->m_LineCol));
                    painter.drawPath(path);
                }//(curdrawAorD == 1)
            }//for(int j = 0;j<m_pComtradeInfo->m_WaveDrawList[i].m_DrawList.size();j++)
        }//if(!b && m_pComtradeInfo->m_WaveDrawList[i].m_isDraw)//存在曲线
    }//for(int i = 0;i<m_pComtradeInfo->m_WaveDrawList.size();i++)
    if(m_isShowL)
    {
        painter.setPen(m_lPen);
        int x = (m_lT-m_xStT)*m_xStep + m_WaveRt.left();
        painter.drawLine(x,m_WaveRt.top(),x,m_WaveRt.bottom());
    }
    if(m_isShowR)
    {
        painter.setPen(m_rPen);
        int x = (m_rT-m_xStT)*m_xStep + m_WaveRt.left();
        painter.drawLine(x,m_WaveRt.top(),x,m_WaveRt.bottom());
    }
    if(m_isShowT0)
    {
        painter.setPen(m_T0Pen);
        int x = (m_pComtradeInfo->m_nT0 - m_xStT)*m_xStep +m_WaveRt.left();
        painter.drawLine(x,m_WaveRt.top(),x,m_WaveRt.bottom());
    }
    for(int i = 0;i<m_pComtradeInfo->m_LabelInfoList.size();i++)
    {
        DrawMark(painter,m_pComtradeInfo->m_LabelInfoList[i]);
    }

}
void WaveWidget::DrawChnRt(QPainter &painter)
{
    painter.fillRect(m_ChnRt,QBrush(QColor(64,64,64)));
    painter.setPen(QColor(225,225,225));
    painter.drawLine(m_ChnRt.right()-1,m_ChnRt.top(),m_ChnRt.right()-1,m_ChnRt.bottom());
    for(int i = 0;i<m_pComtradeInfo->m_WaveDrawList.size();i++)
    {
        if(m_pComtradeInfo->m_WaveDrawList[i].isAllHide())
            continue;
        int yMid = m_pComtradeInfo->m_WaveDrawList[i].m_yMidView;
        if(m_pComtradeInfo->m_WaveDrawList[i].m_isDraw && m_pComtradeInfo->m_WaveDrawList[i].m_DrawList.size() == 1)
        {
            if(!m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[0].m_isShow)
                continue;
            int curChn = m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[0].m_Chn;
            int curAorD = m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[0].m_AorD;
            if(curAorD == 0 || curAorD == 2)
            {
                double valMax = 0;
                double valMin = 0;
                QString strU;
                vector<ChnDataA>::iterator iter;
                QList<WaveInfo>::iterator iterW = m_pComtradeInfo->GetWaveUnit(curChn,curAorD);
                if(iterW == m_pComtradeInfo->m_WaveList.end())
                    continue;
                if(curAorD == 0)
                {
                    iter = m_pComtradeInfo->m_Data.GetChnA(curChn);
                    if(iter == m_pComtradeInfo->m_Data.ChannelA.end())
                        continue;
                }
                else
                {
                    iter = m_pComtradeInfo->GetAddList(curChn);
                    if(iter == m_pComtradeInfo->m_addList.end())
                        continue;
                }
                if(m_nPS == 0)
                {
                    if(iter->m_nPS == 0)
                    {
                        valMax = iter->m_valMax;
                        valMin = iter->m_valMin;
                    }
                    else
                    {
                        valMax = ComtradeInfo::GetPfromS(iter->m_valMax,iter->m_fPrimary,iter->m_fSecondary);
                        valMin = ComtradeInfo::GetPfromS(iter->m_valMin,iter->m_fPrimary,iter->m_fSecondary);
                    }
                    strU = "k"+iter->m_strUu;
                    valMax /=1000.0f;
                    valMin /=1000.0f;
                }
                else
                {
                    if(iter->m_nPS == 0)
                    {
                        valMax = ComtradeInfo::GetSfromP(iter->m_valMax,iter->m_fPrimary,iter->m_fSecondary);
                        valMin = ComtradeInfo::GetSfromP(iter->m_valMin,iter->m_fPrimary,iter->m_fSecondary);
                    }
                    else
                    {
                        valMax = iter->m_valMax;
                        valMin = iter->m_valMin;
                    }
                    strU= iter->m_strUu;
                }
                QString strMax = QString("%1 %2").arg(QString::number(valMax,'f',3)).arg(strU);
                QString strMin = QString("%1 %2").arg(QString::number(valMin,'f',3)).arg(strU);
                painter.setPen(iterW->m_LineCol);
                painter.drawText(QRect(m_ChnRt.left(),yMid-23,m_ChnRt.width()-5,20),Qt::AlignRight|Qt::AlignBottom,strMax);
                painter.drawText(QRect(m_ChnRt.left(),yMid+3,m_ChnRt.width()-5,20),Qt::AlignRight|Qt::AlignTop,strMin);
            }
        }   
    }
}
void WaveWidget::DrawTRt(QPainter &painter)
{
    painter.fillRect(m_TRt,QBrush(QColor(64,64,64)));
    painter.setPen(QColor(225,225,225));
    painter.drawLine(m_TRt.left(),m_TRt.top(),m_TRt.right(),m_TRt.top());
    if(m_isShowL)
    {
        painter.setPen(m_lPen);
        int x = (m_lT-m_xStT)*m_xStep + m_WaveRt.left();
        if(x>=m_WaveRt.left())
            painter.drawText(QRect(x-30,m_TRt.top(),60,m_TRt.height()),Qt::AlignCenter|Qt::AlignHCenter,"T1");
    }
    if(m_isShowR)
    {
        painter.setPen(m_rPen);
        int x = (m_rT-m_xStT)*m_xStep + m_WaveRt.left();
        if(x>=m_WaveRt.left())
            painter.drawText(QRect(x-30,m_TRt.top(),60,m_TRt.height()),Qt::AlignCenter|Qt::AlignHCenter,"T2");
    }
    if(m_isShowT0)
    {
        painter.setPen(m_T0Pen);
        int x = (m_pComtradeInfo->m_nT0-m_xStT)*m_xStep + m_WaveRt.left();
        if(x>=m_WaveRt.left())
            painter.drawText(QRect(x-30,m_TRt.top(),60,m_TRt.height()),Qt::AlignCenter|Qt::AlignHCenter,"T0");
    }
}
//void WaveWidget::DrawDigitalWave(QPainter &painter,const int& y,const int &ystep,short *pData)
//{
//    int index = 0;
//    int add = 0;
//    QPainterPath path;
//    for(int i = m_xStT;i<=m_xEndT;i++)
//    {
//        index = i/16;
//        add = i%16;
//        short val = (pData[index]>>add)&0x0001;
//        if(i == m_xStT)
//        {
//            path.moveTo(m_WaveRt.left(),y - ystep*val);
//            path.lineTo(m_WaveRt.left()+m_xStep/2.0f,y-ystep*val);
//        }
//        else if(i == m_xEndT)
//        {
//            path.lineTo(m_WaveRt.left()+(i-1-m_xStT)*m_xStep+m_xStep/2.0f,y-ystep*val);
//            path.lineTo(m_WaveRt.left()+(i-m_xStT)*m_xStep,y-ystep*val);
//        }
//        else
//        {
//            path.lineTo(m_WaveRt.left()+(i-1-m_xStT)*m_xStep+m_xStep/2.0f,y-ystep*val);
//            path.lineTo(m_WaveRt.left()+(i-m_xStT)*m_xStep+m_xStep/2.0f,y-ystep*val);
//        }
//    }
//    painter.drawPath(path);
//}
//void
void WaveWidget::paintEvent(QPaintEvent *e)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setFont(m_Font);

    DrawWaveRt(painter);
    DrawChnRt(painter);
    DrawUnitRt(painter);
    DrawRulerRt(painter);


    DrawTRt(painter);
}
void WaveWidget::SetRange()
{
    bool showV = false;
    bool showH = false;
    int wavex = rect().width()- CHN_WIDTH;

    if(m_pComtradeInfo->m_Data.m_nTotalSection*m_xStep<=wavex)
        showH = false;
    else
        showH = true;
    int wavey = 0;
    if(showH)
        wavey = rect().height() - RULER_HEIGHT - T_HEIGHT-SCRBAR_WIDTH;
    else
        wavey = rect().height() - RULER_HEIGHT - T_HEIGHT;
    if(m_pComtradeInfo->m_TotalPix < wavey)
        showV = false;
    else
        showV = true;
    int xPP = double(m_pComtradeInfo->m_Data.m_nTotalSection)*m_xStep;

    if(showH && showV)
    {
        int rangeX = 0;
        if(xPP- wavex+50 >RANGE_X)
            rangeX = RANGE_X;
        else
            rangeX = xPP- wavex + SCRBAR_WIDTH+50;
        m_scrBarH->show();
        m_scrBarH->setGeometry(rect().left(),rect().bottom()-SCRBAR_WIDTH,rect().right()-SCRBAR_WIDTH,rect().bottom());
        m_scrBarH->setRange(0,rangeX);

        m_scrBarV->show();
        m_scrBarV->setGeometry(rect().right()-SCRBAR_WIDTH,rect().top(),rect().right(),rect().bottom()-SCRBAR_WIDTH);
        m_scrBarV->setRange(0,m_pComtradeInfo->m_TotalPix - wavey + SCRBAR_WIDTH+1);
    }
    else
    {
        if(showH && !showV)
        {
            int rangeX = 0;
            if(xPP- wavex+50 >RANGE_X)
                rangeX = RANGE_X;
            else
                rangeX = xPP- wavex+50;
            m_scrBarH->show();
            m_scrBarH->setGeometry(rect().left(),rect().bottom()-SCRBAR_WIDTH,rect().right(),rect().bottom());
            m_scrBarH->setRange(0,rangeX);

            m_scrBarV->hide();
        }
        else if(!showH && showV)
        {
            m_scrBarH->hide();

            m_scrBarV->show();
            m_scrBarV->setGeometry(rect().right()-SCRBAR_WIDTH,rect().top(),rect().right(),rect().bottom());
            m_scrBarV->setRange(0,m_pComtradeInfo->m_TotalPix - wavey);
        }
        else
        {
            m_scrBarV->hide();
            m_scrBarH->hide();
        }
    }
    SetRect(showH,showV);
    emit scrHBarShowSingal(showH);
}
void WaveWidget::resizeEvent(QResizeEvent *event)
{
    SetRange();
    getXPoint();
    getYChn();
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
}
void WaveWidget::mouseMoveEvent(QMouseEvent *ev)
{

    if(ev->buttons () == Qt::LeftButton)
    {
        QPoint pt = ev->pos();
        if(m_WaveRt.contains(pt))
        {
            m_lT = GetTfromPix(pt);
            if(m_lT>=0)
                m_isShowL = true;
            else
                m_isShowL = false;
            emit leftT(m_lT);
            update();
        }

    }
    else if(ev->buttons() == Qt::RightButton)
    {
        QPoint pt = ev->pos();
        if(m_WaveRt.contains(ev->pos()))
        {
            m_rT = GetTfromPix(pt);
            if(m_rT>=0)
                m_isShowR = true;
            else
                m_isShowR = false;
            emit rightT(m_rT);
            update();
        }
    }

}
void WaveWidget::keyPressEvent(QKeyEvent *e)
{
    int k = e->key();
    Qt::KeyboardModifiers modifiers = e->modifiers();
    if(modifiers == Qt::ShiftModifier)
    {
        if(k == Qt::Key_Left)
        {
            m_rT--;
            if(m_rT<0)
                m_rT = 0;
            m_isShowR = true;
            emit rightT(m_rT);
            update();
        }
        if(k == Qt::Key_Right)
        {
            m_rT++;
            if(m_rT>m_pComtradeInfo->m_Data.m_nTotalSection-1)
                m_rT = m_pComtradeInfo->m_Data.m_nTotalSection-1;
            m_isShowR = true;
            emit rightT(m_rT);
            update();
        }
    }
    else
    {
        if(k == Qt::Key_Left)
        {
            m_lT--;
            if(m_lT<0)
                m_lT = 0;
            m_isShowL = true;
            emit leftT(m_lT);
            update();
        }
        if(k == Qt::Key_Right)
        {
            m_lT++;
            if(m_lT>m_pComtradeInfo->m_Data.m_nTotalSection-1)
                m_lT = m_pComtradeInfo->m_Data.m_nTotalSection-1;
            m_isShowL = true;
            emit leftT(m_lT);
            update();
        }
    }
//    if(k == Qt::Key_Left)
//    {
//        m_lT--;
//        if(m_lT<0)
//            m_lT = 0;
//        m_isShowL = true;
//        emit leftT(m_lT);
//        update();
//    }
//    if(k == Qt::Key_Right)
//    {
//        m_lT++;
//        if(m_lT>m_pComtradeInfo->m_Data.m_nTotalSection-1)
//            m_lT = m_pComtradeInfo->m_Data.m_nTotalSection-1;
//        m_isShowL = true;
//        emit leftT(m_lT);
//        update();
//    }
//    if(k == Qt::Key_Left & Qt::Key_Control)
//    {
//        m_rT--;
//        if(m_rT<0)
//            m_rT = 0;
//        m_isShowR = true;
//        emit rightT(m_rT);
//        update();
//    }
//    if(k == Qt::Key_Right & Qt::Key_Control)
//    {
//        m_rT++;
//        if(m_rT>m_pComtradeInfo->m_Data.m_nTotalSection-1)
//            m_rT = m_pComtradeInfo->m_Data.m_nTotalSection-1;
//        m_isShowR = true;
//        emit rightT(m_rT);
//        update();
//    }
}
void WaveWidget::mousePressEvent(QMouseEvent *ev)
{
    if(ev->buttons () == Qt::LeftButton)
    {
        if(m_WaveRt.contains(ev->pos()))
        {
            QPoint pt = ev->pos();
            if(m_WaveRt.contains(pt))
            {
                m_lT = GetTfromPix(pt);
                if(m_lT>=0)
                    m_isShowL = true;
                else
                    m_isShowL = false;
                emit leftT(m_lT);
                update();
            }
        }

    }
    else if(ev->buttons() == Qt::RightButton)
    {
        if(m_WaveRt.contains(ev->pos()))
        {
            QPoint pt = ev->pos();
            if(m_WaveRt.contains(ev->pos()))
            {
                m_rT = GetTfromPix(pt);
                if(m_rT>=0)
                    m_isShowR = true;
                else
                    m_isShowR = false;
                emit rightT(m_rT);
                update();
            }
        }
    }
}
void WaveWidget::slotVWheelMv(int delta)
{
    if(m_scrBarV->isHidden())
        return;
    int range = m_scrBarV->maximum();
    int mv = DEFAULT_WAVE_HEIGHT_A/3;
    if(delta>0)
    {
        int ps = m_scrBarV->value();
        ps -=mv;
        if(ps<0)ps=0;
        m_scrBarV->setValue(ps);
        slotVscrBar(ps);
    }
    else
    {
        int ps = m_scrBarV->value();
        ps +=mv;
        if(ps>=range)ps=range;
        m_scrBarV->setValue(ps);
        slotVscrBar(ps);
    }
}
void WaveWidget::slotAllYPull(bool bPull)
{
    m_pComtradeInfo->SetYPull(bPull);
    update();
}
void WaveWidget::slotYPull(int chn,int AorD,bool bPull)
{
    bool b = m_pComtradeInfo->SetYPull(chn,AorD,bPull);
    if(b)
        update();
}
void WaveWidget::wheelEvent(QWheelEvent *ev)
{
    // 【Qt6 新写法】提取 Y 轴的滚动量
    if(ev->angleDelta().y() > 0)
    {
        slotVWheelMv(1);
    }
    else if(ev->angleDelta().y() < 0) // 最好明确判断小于 0，因为有极小概率等于 0
    {
        slotVWheelMv(-1);
    }
}


int WaveWidget::GetTfromPix(QPoint &pt)
{
    if(!m_WaveRt.contains(pt))
    {
        return -1;
    }
    int xw = pt.x() - m_WaveRt.left();
    if(xw<0)
        return -1;
    int T = xw/m_xStep+m_xStT;
    if(T >m_xEndT)
        T = m_xEndT;
    return T;
}
void WaveWidget::SetChnShow()
{
    switch (m_HideIndex)
    {
    case 0:
        for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
        {
            m_pComtradeInfo->SetLineShow(m_pComtradeInfo->m_WaveList[i].m_Chn,m_pComtradeInfo->m_WaveList[i].m_AorD,true);
        }
        break;
    case 1://vector
        if(m_VecShowChnList.size() != 0)
        {
            for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
            {
                m_pComtradeInfo->SetLineShow(m_pComtradeInfo->m_WaveList[i].m_Chn,m_pComtradeInfo->m_WaveList[i].m_AorD,false);
            }
            for(int i = 0;i<m_VecShowChnList.size();i++)
            {
                m_pComtradeInfo->SetLineShow(m_VecShowChnList[i],m_pComtradeInfo->GetAorDFromChn02(m_VecShowChnList[i]),true);
            }
        }
        break;
    case 2://sequ m_SequShowChnList
        if(m_SequShowChnList.size() != 0)
        {
            for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
            {
                m_pComtradeInfo->SetLineShow(m_pComtradeInfo->m_WaveList[i].m_Chn,m_pComtradeInfo->m_WaveList[i].m_AorD,false);
            }
            for(int i = 0;i<m_SequShowChnList.size();i++)
            {
                m_pComtradeInfo->SetLineShow(m_SequShowChnList[i],m_pComtradeInfo->GetAorDFromChn02(m_SequShowChnList[i]),true);
            }
        }
        break;
    case 3://impe
        if(m_ImpeShowChnList.size() != 0)
        {
            for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
            {
                m_pComtradeInfo->SetLineShow(m_pComtradeInfo->m_WaveList[i].m_Chn,m_pComtradeInfo->m_WaveList[i].m_AorD,false);
            }
            for(int i = 0;i<m_SequShowChnList.size();i++)
            {
                m_pComtradeInfo->SetLineShow(m_ImpeShowChnList[i],m_pComtradeInfo->GetAorDFromChn02(m_ImpeShowChnList[i]),true);
            }
        }
        break;
    default:
        return;
    }
    m_pComtradeInfo->SetPos();
    SetRange();
    getXPoint();
    getYChn();

    m_posY = 0;
    if(!m_scrBarV->isHidden())
        m_scrBarV->setValue(0);
    emit scrVBarSingal(m_posY);
    update();
}
void WaveWidget::slotHscrBar(int val)
{
    if(m_scrBarH->maximum()<RANGE_X)
        m_posX = val;
    else
    {
        int xPP = double(m_pComtradeInfo->m_Data.m_nTotalSection)*m_xStep;
        bool b = m_scrBarV->isHidden();
        double pis = (double)(xPP - m_WaveRt.width() +50)/(double)m_scrBarH->maximum();
        m_posX = val*pis;
//            if(xPP- wavex+50 >RANGE_X)
//                rangeX = RANGE_X;
//            else
//                rangeX = xPP- wavex + SCRBAR_WIDTH+50;
//            m_scrBarH->show();
//            m_scrBarH->setGeometry(rect().left(),rect().bottom()-SCRBAR_WIDTH,rect().right()-SCRBAR_WIDTH,rect().bottom());
//            m_scrBarH->setRange(0,rangeX);

//            m_scrBarV->show();
//            m_scrBarV->setGeometry(rect().right()-SCRBAR_WIDTH,rect().top(),rect().right(),rect().bottom()-SCRBAR_WIDTH);
//            m_scrBarV->setRange(0,m_pComtradeInfo->m_TotalPix - wavey + SCRBAR_WIDTH+1);
//        }
//        else
//        {
//            if(showH && !showV)
//            {
//                int rangeX = 0;
//                if(xPP- wavex+50 >RANGE_X)
//                    rangeX = RANGE_X;
//                else
//                    rangeX = xPP- wavex+50;

    }
    getXPoint();
//    for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
//    {
//        getYChn(m_pComtradeInfo->m_WaveList[i]);
//    }
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
//    emit scrHBarSingal(m_posX);
    update();
}
void WaveWidget::slotVscrBar(int val)
{
    m_posY = val;
//    getXPoint();
    getYChn();
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
    emit scrVBarSingal(val);
    update();
}
void WaveWidget::slotXZoomIn()//放大
{
    int ptnum = abs(m_lT-m_rT);
    if(ptnum <=0 || ptnum >m_pComtradeInfo->m_Data.m_nTotalSection)
        return;
    double width = m_WaveRt.width();
    m_xStep  = width/(double)ptnum;

    SetRange();
    /*int pixPos */
    m_posX= m_lT<m_rT?m_lT*m_xStep:m_rT*m_xStep;
//    int allsize = m_xStep*m_pComtradeInfo->m_Data.m_nTotalSection;
    if(m_scrBarH->maximum()<RANGE_X)
    {
        m_scrBarH->setValue(m_posX);
    }
    else
    {
        int xPP = double(m_pComtradeInfo->m_Data.m_nTotalSection)*m_xStep;
        bool b = m_scrBarV->isHidden();
        double pis = (double)(xPP - m_WaveRt.width() +50)/(double)m_scrBarH->maximum();//这里的maximum 就是RANGE_X

        m_scrBarH->setValue(m_posX/pis);
    }
    getXPoint();
//    for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
//    {
//        getYChn(m_pComtradeInfo->m_WaveList[i]);
//    }
    double rulerinterval = RULE_INTERVAL;
    m_Ruler.SetAbsolutelyRuler(m_xStep,rulerinterval,m_pComtradeInfo);
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
    update();
}
void WaveWidget::slotXZoomIn1()
{
    m_xStep = m_xStep*1.1;
    if(m_xStep>100)
        m_xStep = 100;
    m_posX= m_xStT*m_xStep;
//    int allsize = m_xStep*m_pComtradeInfo->m_Data.m_nTotalSection;
    SetRange();
    if(m_scrBarH->maximum()<RANGE_X)
    {
        m_scrBarH->setValue(m_posX);
    }
    else
    {
        int xPP = double(m_pComtradeInfo->m_Data.m_nTotalSection)*m_xStep;
        bool b = m_scrBarV->isHidden();
        double pis = (double)(xPP - m_WaveRt.width() +50)/(double)m_scrBarH->maximum();//这里的maximum 就是RANGE_X

        m_scrBarH->setValue(m_posX/pis);
    }
    getXPoint();
    double rulerinterval = RULE_INTERVAL;
    m_Ruler.SetAbsolutelyRuler(m_xStep,rulerinterval,m_pComtradeInfo);
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
    update();
}

void WaveWidget::slotShowPorS(bool isP)
{
    if(isP)
        m_nPS = 0;
    else
        m_nPS = 1;
    emit showPSsingle(isP);
    update();
}
void WaveWidget::slotXZoomOut()//全屏
{
    m_xStep = m_minStep;
    m_posX = m_posY = 0;
    SetRange();
    getXPoint();
    double rulerinterval = RULE_INTERVAL;
    m_Ruler.SetAbsolutelyRuler(m_xStep,rulerinterval,m_pComtradeInfo);
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
    update();
}
void WaveWidget::slotXZoomOut1()//
{
    m_xStep = m_xStep/1.1;
    if(m_xStep<m_minStep)
        m_xStep = m_minStep;
    SetRange();
//    m_posX= m_xStT*m_xStep;
//    int allsize = m_xStep*m_pComtradeInfo->m_Data.m_nTotalSection;
    if(m_scrBarH->isHidden())
    {
        m_posX = 0;
        m_scrBarH->setValue(0);
    }
    else
    {
        m_posX /=1.1;
        if(m_posX<1)
            m_posX = 0;
        if(m_scrBarH->maximum()<RANGE_X)
        {
            m_scrBarH->setValue(m_posX);
        }
        else
        {
            int xPP = double(m_pComtradeInfo->m_Data.m_nTotalSection)*m_xStep;
            double pis = (double)(xPP - m_WaveRt.width() +50)/(double)m_scrBarH->maximum();//这里的maximum 就是RANGE_X
            int v = m_posX/pis;
            if(v >= m_scrBarH->maximum())
            {
                v = m_scrBarH->maximum();
            }
            m_scrBarH->setValue(v);
            m_posX = v*pis;
        }
    }

    getXPoint();
    double rulerinterval = RULE_INTERVAL;
    m_Ruler.SetAbsolutelyRuler(m_xStep,rulerinterval,m_pComtradeInfo);
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
    update();
}
void WaveWidget::slotXZoomR()
{
    m_xStep =1;
    SetRange();
    m_posX= m_xStT*m_xStep;
//    int allsize = m_xStep*m_pComtradeInfo->m_Data.m_nTotalSection;
    if(m_scrBarH->isHidden())
    {
        m_posX = 0;
        m_scrBarH->setValue(0);
    }
    else
    {
        if(m_posX<1)
            m_posX = 0;
        if(m_scrBarH->maximum()<RANGE_X)
        {
            m_scrBarH->setValue(m_posX);
        }
        else
        {
            int xPP = double(m_pComtradeInfo->m_Data.m_nTotalSection)*m_xStep;
            double pis = (double)(xPP - m_WaveRt.width() +50)/(double)m_scrBarH->maximum();//这里的maximum 就是RANGE_X
            int v = m_posX/pis;
            if(v >= m_scrBarH->maximum())
            {
                v = m_scrBarH->maximum();
            }
            m_scrBarH->setValue(v);
            m_posX = v*pis;
        }
    }

    getXPoint();
    double rulerinterval = RULE_INTERVAL;
    m_Ruler.SetAbsolutelyRuler(m_xStep,rulerinterval,m_pComtradeInfo);
    m_Ruler.SetShowRuler(m_RulerRt,m_xStep,m_xStT,m_xEndT);
    update();
}
void WaveWidget::getXPoint()
{
    m_xStT = (double)m_posX/m_xStep;
//    xSt = double(m_X/m_xRange.getSize())/step;

    double width = m_WaveRt.width();
    m_xEndT = m_xStT + width/m_xStep + 1;
    if(m_xEndT>m_pComtradeInfo->m_Data.m_nTotalSection-1)
        m_xEndT = m_pComtradeInfo->m_Data.m_nTotalSection-1;
//    qDebug()<<m_WaveRt.width()<< m_scrBarH->maximum()<<m_posX<<m_xStT<<m_xEndT;
}
void WaveWidget::getYChn()
{
    int yTop = m_posY;
    int yBot = m_posY + m_WaveRt.height();
    for(int i = 0;i<m_pComtradeInfo->m_WaveDrawList.size();i++)
    {
        m_pComtradeInfo->m_WaveDrawList[i].m_isDraw = false;

        if(m_pComtradeInfo->m_WaveDrawList[i].isAllHide())
            continue;

        if(
            (m_pComtradeInfo->m_WaveDrawList[i].m_yTop >= yTop && m_pComtradeInfo->m_WaveDrawList[i].m_yTop <=yBot) ||
            (m_pComtradeInfo->m_WaveDrawList[i].m_yMid >= yTop && m_pComtradeInfo->m_WaveDrawList[i].m_yMid <=yBot) ||
            (m_pComtradeInfo->m_WaveDrawList[i].m_yBot >= yTop && m_pComtradeInfo->m_WaveDrawList[i].m_yBot <=yBot)
          )
        {
            m_pComtradeInfo->m_WaveDrawList[i].m_isDraw = true;
            m_pComtradeInfo->m_WaveDrawList[i].m_yTopView = m_WaveRt.top() + m_pComtradeInfo->m_WaveDrawList[i].m_yTop - m_posY;
            m_pComtradeInfo->m_WaveDrawList[i].m_yMidView = m_WaveRt.top() + m_pComtradeInfo->m_WaveDrawList[i].m_yMid - m_posY;
            m_pComtradeInfo->m_WaveDrawList[i].m_yBotView = m_WaveRt.top() + m_pComtradeInfo->m_WaveDrawList[i].m_yBot - m_posY;
            for(int j = 0;j<m_pComtradeInfo->m_WaveDrawList[i].m_DrawList.size();j++)
            {
                m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_TitleDrawMid = m_WaveRt.top() + m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_TitleMid - m_posY;
            }
        }
    }


}
void WaveWidget::slotGetlT(int T)
{
    m_lT = T;
    m_isShowL = true;
    update();
}
void WaveWidget::slotGetrT(int T)
{
    m_rT = T;
    m_isShowR = true;
    update();
}

void WaveWidget::slotShowChn(int index,QList<int>& list)
{
    switch(index)
    {
        case 1:m_VecShowChnList = list;break;
        case 2:m_SequShowChnList = list;break;
        case 3:m_ImpeShowChnList = list;break;
        break;
    }
    m_HideIndex = index;
    SetChnShow();
}
void WaveWidget::slotUpdatePos()
{
    SetRange();
    m_scrBarV->setValue(m_posY);
    getYChn();
    emit scrVBarSingal(m_posY);
    update();
}
void WaveWidget::slotUpdate()
{
    SetRange();
    m_posY = m_scrBarV->maximum();
    m_scrBarV->setValue(m_posY);
    getYChn();
    emit scrVBarSingal(m_posY);
    update();
}
void WaveWidget::slotShowT0(bool b)
{
    m_isShowT0 = b;
    update();
}
