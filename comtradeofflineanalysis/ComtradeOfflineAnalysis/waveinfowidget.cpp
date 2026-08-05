#include "waveinfowidget.h"
#include <QMessageBox>
#include <QMouseEvent>
#include <QDebug>

WaveInfoWidget::WaveInfoWidget(ComtradeInfo *pComtradeInfo,QWidget *parent) : QWidget(parent)
{
    setFocusPolicy(Qt::NoFocus);
    m_isCutting = false;
    m_isShowT0 =false;
    m_CuttingChn = m_CuttingAorD = m_FocusAorD = m_FocusChn = m_SelChn = -1;
    m_bInsertNext= false;
    m_lT = m_rT = -1;
    m_posX = m_posY = 0;
    m_pComtradeInfo = pComtradeInfo;
    m_isH =false;
    m_AngleVal = 0;
    m_nShowVal = 0;
    m_nShowAng =0;
    if(pComtradeInfo->m_Data.ChannelA.size() == 0)
        m_nPS=0;//显示一次值 = 0 二次值1;
    else
        m_nPS= pComtradeInfo->m_Data.ChannelA[0].m_nPS;
    setAutoFillBackground(true);
    QPalette plt(Qt::black);
    setPalette(plt);
    m_Font.setFamily("Arial");
    m_Font.setPixelSize(FONT_HEIGHT);
    m_lPen = QPen(QBrush(QColor(255,0,255)),1,Qt::DashLine);
    m_rPen = QPen(QBrush(QColor(254,127,0)),1,Qt::DashLine);
    long long int tUs = m_pComtradeInfo->m_pTm[m_pComtradeInfo->m_Data.m_nTotalSection-1];
    int ms0 = tUs/1000;
    int ms = ms0%1000;
    int tmsec = (ms0/1000)%60;
    int tmmin = ((ms0/1000)/60)%60;
    int tmhour = ((ms0/1000)/60)/60;
    QString strMS = QString("%1").arg(ms,3,10,QChar('0'));
    QString strMINSEC;
    if(tmsec == 0 && tmmin == 0 && tmhour == 0)
    {
        strMINSEC.clear();
    }
    else
    {
        if(tmhour == 0)
        {
            strMINSEC = QString("%1:%2").arg(tmmin,2,10,QChar('0')).arg(tmsec,2,10,QChar('0'));
        }
        else
        {
            strMINSEC = QString("%1:%2:3").arg(tmhour).arg(tmmin,2,10,QChar('0')).arg(tmsec,2,10,QChar('0'));
        }
    }
    m_strT = QString("TT[%1.%2](%3%4)").arg(strMINSEC).arg(strMS).arg(m_pComtradeInfo->m_Data.m_nTotalSection).arg(tr("Points"));
    SetAction();
    SetMouseMenuR();
}
void WaveInfoWidget::SetAction()
{
    m_pLMenu = new QMenu;
    m_pGetChn = new QAction(QIcon(QPixmap(":res/Icon/CutWave.ico")),tr("Select this Channel"));//拾取通道
    connect(m_pGetChn,SIGNAL(triggered()),this,SLOT(slotGetChn()));

//    QAction *m_pRevokSelChn;//撤销选择
//    QAction *m_pOverlap;//重叠通道
//    QAction *m_pInsertChn;//粘贴通道
//    QAction *m_pHideChn;//隐藏通道
//    QAction *m_pRestore;//还原
//    void slotRevoke();//撤销选择
//    void slotRestore();//还原为最初状态
    m_pOverlap = new QAction(QIcon(QPixmap(":res/Icon/Overlap.ico")),tr("Overlap the Selected Channel on this Channel"));
    connect(m_pOverlap,SIGNAL(triggered()),this,SLOT(slotOverlapChn()));
    m_pInsertChn = new QAction(QIcon(QPixmap(":res/Icon/Insert.ico")),tr("Insert the Selected Channel"));
    connect(m_pInsertChn,SIGNAL(triggered()),this,SLOT(slotPastChn()));
    m_pRevokSelChn = new QAction(QIcon(QPixmap(":res/Icon/Revoke.ico")),tr("Revok Slected"));
    connect(m_pRevokSelChn,SIGNAL(triggered()),this,SLOT(slotRevoke()));
    m_pHideChn = new QAction(QIcon(QPixmap(":res/Icon/HideCurve.ico")),tr("Hide this Channel"));//隐藏通道
    connect(m_pHideChn,SIGNAL(triggered()),this,SLOT(slotHideChn()));
    m_pSetCol = new QAction(tr("Setup Color of this Channel"));//设置颜色
    connect(m_pSetCol,SIGNAL(triggered()),this,SLOT(slotSetCol()));
    m_pShowD = new QAction(tr("Dot Mode"));//显示离散点
    connect(m_pShowD,SIGNAL(triggered()),this,SLOT(slotShowD()));
    m_pYPull = new QAction(QIcon(QPixmap(":res/Icon/YPull.ico")),tr("Vert Extend"));//纵向展开
    m_pYPull->setCheckable(true);
    m_pYPull->setChecked(false);
    connect(m_pYPull,SIGNAL(toggled(bool)),this,SLOT(slotYPull(bool)));
    m_pReverse = new QAction(tr("Reverse"));//反向展示
    connect(m_pReverse,SIGNAL(triggered()),this,SLOT(slotReverse()));
    m_pWaveAny = new QAction(QIcon(QPixmap(":res/Icon/Harm.ico")),tr("Harmonic Graph"));//谐波频谱分析
    connect(m_pWaveAny,SIGNAL(triggered()),this,SLOT(slotWaveAnalysis()));
    m_pUnCircAny = new QAction(tr("APT"));//非周期分量分析
    connect(m_pUnCircAny,SIGNAL(triggered()),this,SLOT(slotUnCircAnalysis()));
    m_pFindVal = new QAction(tr("Value Search"));//查找瞬时值
    connect(m_pFindVal,SIGNAL(triggered()),this,SLOT(slotFindVal()));
    m_pSetChnPar = new QAction(QIcon(QPixmap(":res/Icon/ASet.ico")),tr("AC Channel Setup"));//设置交流通道参数
    connect(m_pSetChnPar,SIGNAL(triggered()),this,SLOT(slotSetChnPar()));
    m_pSetUnChnPar = new QAction(tr("DC Channel Setup"));//设置非交流通道参数
    connect(m_pSetUnChnPar,SIGNAL(triggered()),this,SLOT(slotSetUnChnPar()));
    m_pSetDigPar = new QAction(QIcon(QPixmap(":res/Icon/DSet.ico")),tr("Digital Channel Setup"));//设置数字通道参数
    connect(m_pSetDigPar,SIGNAL(triggered()),this,SLOT(slotSetDigitalPar()));

    m_pLMenu2 = new QMenu(tr("Derive Virtual Channel from this Channel"));
    m_pLMenu2->setIcon(QIcon(QPixmap(":res/Icon/Virtual.ico")));
    m_pDelta = new QAction(tr("Delta"));
    connect(m_pDelta,SIGNAL(triggered()),this,SLOT(slotDelta()));
    m_pDCPart = new QAction(tr("DC Part"));
    connect(m_pDCPart,SIGNAL(triggered()),this,SLOT(slotDCPart()));
    m_pHarmCompt = new QAction(tr("Harmonic Component"));
    connect(m_pHarmCompt,SIGNAL(triggered()),this,SLOT(slotHarmCompt()));
    m_pWHWF = new QAction(tr("With Hamming-Window Filter"));
    connect(m_pWHWF,SIGNAL(triggered()),this,SLOT(slotWHWF()));
    m_pOPDF = new QAction(tr("One-Point-Diff. Filter"));
    connect(m_pOPDF,SIGNAL(triggered()),this,SLOT(slotOPDF()));
    m_pSignalFreq = new QAction(tr("Signal Freq.(Cross 0 Method)"));
    connect(m_pSignalFreq,SIGNAL(triggered()),this,SLOT(slotSignalFreq()));
    m_pBaseFreq = new QAction(tr("Base Freq.(DFT Insert Method)"));
    connect(m_pBaseFreq,SIGNAL(triggered()),this,SLOT(slotBaseFreq()));

    m_pLMenu2->addAction(m_pDelta);
    m_pLMenu2->addAction(m_pDCPart);
    m_pLMenu2->addAction(m_pHarmCompt);
////右键菜单
    m_pRMenu = new QMenu;
    m_pShowPVal = new QAction(QIcon(QPixmap(":res/Icon/kV.ico")),tr("Prim. Value"));//显示一次通道
    m_pShowPVal->setCheckable(true);
    m_pShowPVal->setChecked(false);
    connect(m_pShowPVal,SIGNAL(toggled(bool)),this,SLOT(slotShowPorS(bool)));
    m_pShowActVal = new QAction(QIcon(QPixmap(":res/Icon/Rms.ico")),tr("Real Effective Value"));//显示真有效值
    m_pShowActVal->setCheckable(true);
    m_pShowActVal->setChecked(false);
    connect(m_pShowActVal,SIGNAL(toggled(bool)),this,SLOT(slotShowTrue(bool)));
    m_pShowBaseVal = new QAction(QIcon(QPixmap(":res/Icon/Base.ico")),tr("Base Effective Value"));//显示基波有效值
    m_pShowBaseVal->setCheckable(true);
    m_pShowBaseVal->setChecked(false);
    connect(m_pShowBaseVal,SIGNAL(toggled(bool)),this,SLOT(slotShowBase(bool)));
    m_pShowAng = new QAction(QIcon(QPixmap(":res/Icon/Angle.ico")),tr("Phase Angle"));//显示相角
    m_pShowAng->setCheckable(true);
    m_pShowAng->setChecked(false);
    connect(m_pShowAng,SIGNAL(toggled(bool)),this,SLOT(slotShowAng(bool)));
    m_pSelChn = new QAction(QIcon(QPixmap(":res/Icon/HideCurve.ico")),tr("Choose Visible Channels"));//选择显示通道
    connect(m_pSelChn,SIGNAL(triggered()),this,SLOT(slotSelChn()));
    m_pReduction = new QAction(QIcon(QPixmap(":res/Icon/Order.ico")),tr("Reset Channels Order"));//还原通道排列次序
    connect(m_pReduction,SIGNAL(triggered()),this,SLOT(slotRestore()));
    m_pShowAll = new QAction(QIcon(QPixmap(":res/Icon/ShowAll.ico")),tr("Show All Hidded Channels"));//显示所有隐藏的通道
    connect(m_pShowAll,SIGNAL(triggered()),this,SLOT(slotShowAll()));
    m_pHideDChn = new QAction(QIcon(QPixmap(":res/Icon/HideD.ico")),tr("Hide Status Channels that NOT SHIFT"));//隐藏没有变位的开关量通道
    connect(m_pHideDChn,SIGNAL(triggered()),this,SLOT(slotHideDChn()));
    m_pShowT0 = new QAction(QIcon(QPixmap(":res/Icon/T0.ico")),tr("Show T0 Cursor"));//显示录波触发点T0时标
    m_pShowT0->setCheckable(true);
    m_pShowT0->setChecked(false);
    connect(m_pShowT0,SIGNAL(toggled(bool)),this,SLOT(slotShowT0(bool)));

}
bool WaveInfoWidget::SetMouseMenuL(int index,bool yPull)// 0 不显示  1 模拟通道点击焦点  2 数字通道  3插入
{
    m_pLMenu->clear();
    if(index == 1)//A
    {
        m_pLMenu->addAction(m_pGetChn);
        if(m_isCutting)
        {
            m_pLMenu->addAction(m_pRevokSelChn);
            m_pLMenu->addAction(m_pOverlap);
//            m_pLMenu->addAction(m_pInsertChn);
        }
        m_pLMenu->addAction(m_pHideChn);
        m_pYPull->setChecked(yPull);
        m_pLMenu->addAction(m_pYPull);//Y向拉伸
        m_pLMenu->addSeparator();
//        m_pLMenu->addAction(m_pSetCol);//设置颜色
//        m_pLMenu->addAction(m_pShowD);//点

//        m_pLMenu->addAction(m_pReverse);//还原
//        m_pLMenu->addSeparator();
        m_pLMenu->addAction(m_pWaveAny);//谐波
//        m_pLMenu->addAction(m_pUnCircAny);//非周期
//        m_pLMenu->addAction(m_pFindVal);
        m_pLMenu->addSeparator();
        m_pLMenu->addAction(m_pSetChnPar);
//        m_pLMenu->addAction(m_pSetUnChnPar);
        m_pLMenu->addSeparator();
        m_pLMenu->addMenu(m_pLMenu2);
        return true;
    }
    else if(index == 3)// INSERT
    {
        if(m_isCutting)
        {
            m_pLMenu->addAction(m_pRevokSelChn);
            m_pLMenu->addAction(m_pInsertChn);
            return true;
        }
    }
    else if(index == 2)//D
    {
        m_pLMenu->addAction(m_pGetChn);
        if(m_isCutting)
        {
            m_pLMenu->addAction(m_pRevokSelChn);
            m_pLMenu->addAction(m_pOverlap);
//            m_pLMenu->addAction(m_pInsertChn);
        }
        m_pLMenu->addAction(m_pHideChn);
        m_pLMenu->addSeparator();
        m_pLMenu->addAction(m_pSetDigPar);
        return true;
    }
    else if(index == 4)// focus
    {
        if(m_isCutting)
        {
            m_pLMenu->addAction(m_pRevokSelChn);
            return true;
        }
    }
    else if(index == 5)// A 1
    {
        m_pLMenu->addAction(m_pGetChn);
        if(m_isCutting)
        {
            m_pLMenu->addAction(m_pRevokSelChn);
//            m_pLMenu->addAction(m_pOverlap);
//            m_pLMenu->addAction(m_pInsertChn);
        }
        m_pLMenu->addAction(m_pHideChn);
        m_pYPull->setChecked(yPull);
        m_pLMenu->addAction(m_pYPull);//Y向拉伸
        m_pLMenu->addSeparator();
//        m_pLMenu->addAction(m_pSetCol);//设置颜色
//        m_pLMenu->addAction(m_pShowD);//点
//        m_pLMenu->addAction(m_pReverse);//还原
//        m_pLMenu->addSeparator();
        m_pLMenu->addAction(m_pWaveAny);//谐波
//        m_pLMenu->addAction(m_pUnCircAny);//非周期
//        m_pLMenu->addAction(m_pFindVal);
        m_pLMenu->addSeparator();
        m_pLMenu->addAction(m_pSetChnPar);
//        m_pLMenu->addAction(m_pSetUnChnPar);
        m_pLMenu->addSeparator();
        m_pLMenu->addMenu(m_pLMenu2);
        return true;
    }
    else if(index == 6)//D1
    {
        m_pLMenu->addAction(m_pGetChn);
        if(m_isCutting)
        {
            m_pLMenu->addAction(m_pRevokSelChn);
//            m_pLMenu->addAction(m_pOverlap);
//            m_pLMenu->addAction(m_pInsertChn);
        }
        m_pLMenu->addAction(m_pHideChn);
        m_pLMenu->addSeparator();
        m_pLMenu->addAction(m_pSetDigPar);
        return true;
    }
    return false;
}
void WaveInfoWidget::SetMouseMenuR()
{
    m_pRMenu->clear();
    m_pRMenu->addAction(m_pShowPVal);
    m_pRMenu->addAction(m_pShowActVal);
    m_pRMenu->addAction(m_pShowBaseVal);
    m_pRMenu->addAction(m_pShowAng);
    m_pRMenu->addSeparator();
    m_pRMenu->addAction(m_pSelChn);
    m_pRMenu->addAction(m_pReduction);
    m_pRMenu->addAction(m_pShowAll);
    m_pRMenu->addAction(m_pHideDChn);
    m_pRMenu->addAction(m_pShowT0);
}
void WaveInfoWidget::wheelEvent(QWheelEvent *ev)
{
    // 【Qt6 新写法】提取 Y 轴的滚动量
    if(ev->angleDelta().y() > 0)
    {
        emit signalWheel(1);
    }
    else if(ev->angleDelta().y() < 0) // 最好明确判断小于 0，因为有极小概率等于 0
    {
        emit signalWheel(-1);
    }
}
void WaveInfoWidget::mousePressEvent(QMouseEvent *ev)
{
    if(ev->buttons () == Qt::LeftButton)
    {
        int oldChn = m_FocusChn;
        int oldAorD = m_FocusAorD;
        m_lPt = ev->pos();
        if(!m_ChnRt.contains(m_lPt))
            return;
//        m_SelChn = m_SelAorD = -1;
        m_FocusChn=m_FocusAorD=-1;
        int indexL = 0;
//        for(QList<WaveDrawInfo>::iterator iter = m_pComtradeInfo->m_WaveDrawList.begin();iter != m_pComtradeInfo->m_WaveDrawList.end();++iter)
        for(int i = 0;i<m_pComtradeInfo->m_WaveDrawList.size();i++)
        {
            QList<WaveDrawInfo>::iterator iter = m_pComtradeInfo->m_WaveDrawList.begin()+i;
            if(iter->m_isDraw)
            {
                QRect rt1(m_ChnRt.left(),iter->m_yTopView,m_ChnRt.width(),iter->m_yBotView-iter->m_yTopView);
                if(rt1.contains(m_lPt))
                {
                    if(iter->m_DrawList.size() != 0)
                    {
                        m_SelChn = iter->m_DrawList[0].m_Chn;
                        m_SelAorD = iter->m_DrawList[0].m_AorD;
                    }
                    else
                    {
                        m_SelChn = m_SelAorD = -1;
                    }
                    if(m_lPt.y()<rt1.center().y())
                        m_bInsertNext = false;
                    else
                        m_bInsertNext = true;
                    indexL = 3;
                }
                for(int j = 0;j<iter->m_DrawList.size();j++)
                {
                    QRect rt(m_ChnRt.left(),iter->m_DrawList[j].m_TitleDrawMid-FONT_HEIGHT/2-1,m_ChnRt.width(),FONT_HEIGHT+2);
                    if(rt.contains(m_lPt))
                    {
                        m_FocusChn =iter->m_DrawList[j].m_Chn;
                        m_FocusAorD = iter->m_DrawList[j].m_AorD;
//                        qDebug()<<m_FocusChn<<m_FocusAorD;
                        if(m_FocusAorD == 0 || m_FocusAorD == 2)
                            indexL = 1;
                        else if(m_FocusAorD == 1)
                            indexL = 2;
                        break;
                    }
                }
            }
        }
        if(indexL == 3)
        {
            if(m_isCutting && m_SelChn == m_CuttingChn && m_SelAorD == m_CuttingAorD)
                indexL = 4;
        }
        else if(indexL == 1)
        {
            if(m_isCutting && m_FocusChn == m_CuttingChn && m_FocusAorD == m_CuttingAorD)
                indexL = 5;
        }
        else if(indexL == 2)
        {
            if(m_isCutting && m_FocusChn == m_CuttingChn && m_FocusAorD == m_CuttingAorD)
                indexL = 6;
        }
        QList<WaveInfo>::iterator tmpIter = m_pComtradeInfo->GetWaveUnit(m_FocusChn,m_FocusAorD);
        bool bY = false;
        if(tmpIter == m_pComtradeInfo->m_WaveList.end())
            bY = false;
        else
            bY = tmpIter->m_bYPull;
        bool b = SetMouseMenuL(indexL,bY);
        if(oldChn!= m_FocusChn || oldAorD != m_FocusAorD)
        {
            update();
        }
        if(b)
        {
            m_pLMenu->exec(QCursor::pos());
        }
    }
    else if(ev->buttons() == Qt::RightButton)
    {
        QPoint pt = ev->pos();
        if(!m_ChnRt.contains(pt))
            return;
        m_pRMenu->exec(QCursor::pos());
    }
}
void WaveInfoWidget::SetRect()
{
    m_InfoRt.setRect(rect().left(),rect().top(),rect().width(),RULER_HEIGHT);
    if(m_isH)
        m_TRt.setRect(rect().left(),rect().bottom()-SCRBAR_WIDTH*2,rect().width(),SCRBAR_WIDTH*2+1);
    else
        m_TRt.setRect(rect().left(),rect().bottom()-SCRBAR_WIDTH,rect().width(),SCRBAR_WIDTH);
    m_ChnRt.setLeft(rect().left());
    m_ChnRt.setTop(m_InfoRt.bottom());
    m_ChnRt.setRight(rect().right());
    m_ChnRt.setBottom(m_TRt.top());
}
void WaveInfoWidget::DrawInfoRt(QPainter &painter)
{
    painter.fillRect(m_InfoRt,QBrush(QColor(64,64,64)));
    painter.setPen(QColor(225,225,225));
    painter.drawLine(m_InfoRt.left(),m_InfoRt.bottom()-1,m_InfoRt.right(),m_InfoRt.bottom()-1);
    //鼠标左键
    if(m_lT >=0)
    {
        TTime tt = TTime::getTmFromT(m_lT,m_pComtradeInfo->m_pTm);
        QString strL;
        int hz =0;
        for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
        {
            if(m_lT<m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum)
            {
                hz = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nFreq;
                break;
            }
        }
        strL = QString("%1[%2:%3:%4.%5]/%6%7%8,%9=%10ms,%11=%12Hz").arg(tr("T1")).arg(tt.hour).arg(tt.min,2,10,QChar('0')).arg(tt.sec,2,10,QChar('0')).arg(tt.us,6,10,QChar('0'))
                                            .arg(tr("Point ")).arg(m_lT+1).arg(tr(" "))
                                            .arg(tr("dT")).arg(tt.totalMS).arg(tr("Sample-Rate")).arg(hz);
        painter.setPen(m_lPen);
        painter.drawText(QRect(m_InfoRt.left()+3,m_InfoRt.top(),m_InfoRt.width()-3,m_InfoRt.height()/2 -3),Qt::AlignLeft|Qt::AlignVCenter,strL);
    }
    if(m_rT >=0)
    {
        TTime tt = TTime::getTmFromT(m_rT,m_pComtradeInfo->m_pTm);
        QString strR;
        int hz =0;
        for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
        {
            if(m_rT<m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum)
            {
                hz = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nFreq;
                break;
            }
        }
        strR = QString("%1[%2:%3:%4.%5]/%6%7%8,%9=%10ms,%11=%12Hz").arg(tr("T2")).arg(tt.hour).arg(tt.min,2,10,QChar('0')).arg(tt.sec,2,10,QChar('0')).arg(tt.us,6,10,QChar('0'))
                                            .arg(tr("Point ")).arg(m_rT+1).arg(tr(" "))
                                            .arg(tr("dT")).arg(tt.totalMS).arg(tr("Sample-Rate")).arg(hz);
        painter.setPen(m_rPen);
        painter.drawText(QRect(m_InfoRt.left()+3,m_InfoRt.top()+m_InfoRt.height()/2 -3,m_InfoRt.width()-3,m_InfoRt.height()/2 -3),Qt::AlignLeft|Qt::AlignVCenter,strR);
    }
}

void WaveInfoWidget::DrawChnRt(QPainter &painter)
{
    int numL,numR;
    for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
    {
        if(m_lT<m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum)
        {
            numL = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nFreq/m_pComtradeInfo->m_Data.m_nLineFreq;
            break;
        }
    }
    for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
    {
        if(m_rT<m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum)
        {
            numR = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nFreq/m_pComtradeInfo->m_Data.m_nLineFreq;
            break;
        }
    }
    double *pL = (double*)calloc(numL,sizeof(double));
    double *pR = (double*)calloc(numR,sizeof(double));

    for(int i = 0;i<m_pComtradeInfo->m_WaveDrawList.size();i++)
    {
        if(m_pComtradeInfo->m_WaveDrawList[i].m_isDraw)
        {
            for(int j = 0;j<m_pComtradeInfo->m_WaveDrawList[i].m_DrawList.size();j++)
            {
                if(m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_isShow == true)
                {
                    int chn = m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_Chn;
                    int aord = m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_AorD;
                    int yMid = m_pComtradeInfo->m_WaveDrawList[i].m_DrawList[j].m_TitleDrawMid;
                    double x0=0,y0=0;
                    if(aord == 0 || aord == 2)
                    {
                        vector<ChnDataA>::iterator iter;
                        if(aord == 0)
                        {
                            iter = m_pComtradeInfo->m_Data.GetChnA(chn);
                            if(iter == m_pComtradeInfo->m_Data.ChannelA.end())
                                continue;
                        }
                        else
                        {
                            iter = m_pComtradeInfo->GetAddList(chn);
                            if(iter == m_pComtradeInfo->m_addList.end())
                                continue;
                        }
                        QString strVal1(""),strVal2("");
                        if(m_lT>=0 && m_lT < m_pComtradeInfo->m_Data.m_nTotalSection)//左鼠标T
                        {
                            //选择算法
                            double ValAng;
                            double ValPS;
                            QString strU;
                            int t = GetCalPoint(m_pComtradeInfo,m_lT,iter->m_pFData,numL,pL);
                            if(t ==-1)
                                break;
                            if(m_nShowVal == 1)//真有效值
                                ValPS = calc_rms_value(numL,pL);

                            if(m_nShowVal == 2||m_nShowAng == 1)
                            {
                                double xr,xi;
                                get_wave_base_value(numL,pL,xr,xi);
                                get_complex_amp_ang(xr,xi,ValPS,ValAng);
                                if(t != m_lT)//边界问题
                                {
                                    double unit = 360.0/numL;
                                    ValAng = getAngle(ValAng + (m_lT-t)*unit );
                                }
                            }

                            if(m_nShowVal == 0)
                                ValPS = iter->m_pFData[m_lT];

                            if(m_nPS == 0)
                            {
                                if(iter->m_nPS == 0)
                                    ValPS = ValPS;
                                else
                                    ValPS = ComtradeInfo::GetPfromS(ValPS,iter->m_fPrimary,iter->m_fSecondary);
                                ValPS = ValPS/1000.0f;
                            }
                            else
                            {
                                if(iter->m_nPS == 0)
                                    ValPS = ComtradeInfo::GetSfromP(ValPS,iter->m_fPrimary,iter->m_fSecondary);
                                else
                                    ValPS = ValPS;
                            }

                            if(m_nPS == 0)//单位
                                strU = "k"+iter->m_strUu;
                            else
                                strU = iter->m_strUu;
                            QString strNum = QString::number(ValPS,'f',3);
                            if(m_nShowAng==1)
                            {
                                QString strAng = QString::number(ValAng,'f',3);
                                strVal1 = QString("[T1 = %1%2%3%4%5]").arg(strNum).arg(strU).arg(tr("ang")).arg(strAng).arg(tr("deg"));
                            }
                            else
                                strVal1 = QString("[T1 = %1%2]").arg(strNum).arg(strU);
                        }
                        if(m_rT>=0 && m_rT < m_pComtradeInfo->m_Data.m_nTotalSection)//右鼠标T
                        {
                            //选择算法
                            double ValAng;
                            double ValPS;
                            QString strU;
                            int t = GetCalPoint(m_pComtradeInfo,m_rT,iter->m_pFData,numR,pR);
                            if(t ==-1)
                                break;
                            if(m_nShowVal == 1)//真有效值
                                ValPS = calc_rms_value(numR,pR);

                            if(m_nShowVal == 2||m_nShowAng == 1)
                            {
                                double xr,xi;
                                get_wave_base_value(numR,pR,xr,xi);
                                get_complex_amp_ang(xr,xi,ValPS,ValAng);
                                if(t != m_rT)//边界问题
                                {
                                    double unit = 360.0/numR;
                                    ValAng = getAngle(ValAng + (m_rT-t)*unit );
                                }
                            }

                            if(m_nShowVal == 0)
                                ValPS = iter->m_pFData[m_rT];

                            if(m_nPS == 0)
                            {
                                if(iter->m_nPS == 0)
                                    ValPS = ValPS;
                                else
                                    ValPS = ComtradeInfo::GetPfromS(ValPS,iter->m_fPrimary,iter->m_fSecondary);
                                ValPS = ValPS/1000.0f;
                            }
                            else
                            {
                                if(iter->m_nPS == 0)
                                    ValPS = ComtradeInfo::GetSfromP(ValPS,iter->m_fPrimary,iter->m_fSecondary);
                                else
                                    ValPS = ValPS;
                            }

                            if(m_nPS == 0)//单位
                                strU = "k"+iter->m_strUu;
                            else
                                strU = iter->m_strUu;
                            QString strNum = QString::number(ValPS,'f',3);
                            if(m_nShowAng==1)
                            {
                                QString strAng = QString::number(ValAng,'f',3);
                                strVal2 = QString("[T2 = %1%2%3%4%5]").arg(strNum).arg(strU).arg(tr("ang")).arg(strAng).arg(tr("deg"));
                            }
                            else
                                strVal2 = QString("[T2 = %1%2]").arg(strNum).arg(strU);
                        }
                        QString strChnName = QString("  %1:  %2  %3  %4").arg(iter->m_nAn).arg(iter->m_strChnName).arg(strVal1).arg(strVal2);

                        QRect rt0(m_ChnRt.left(),yMid-FONT_HEIGHT/2-1,m_ChnRt.width(),FONT_HEIGHT+2);
                        if(m_isCutting && m_CuttingChn == chn && m_CuttingAorD == aord)
                        {
                            painter.fillRect(rt0,QBrush(QColor(112,112,112)));
                        }
                        QList<WaveInfo>::iterator iterColor = m_pComtradeInfo->GetWaveUnit(chn,aord);
                        if(m_FocusChn == chn && m_FocusAorD == aord)
                        {
                            painter.fillRect(rt0,QBrush(iterColor->m_LineCol));
                            painter.setPen(QPen(Qt::black));
                        }
                        else
                            painter.setPen(QPen(iterColor->m_LineCol));
                        painter.drawText(rt0,Qt::AlignLeft|Qt::AlignVCenter,strChnName);

                    }//(aord == 0 || aord == 2)
                    else if(aord == 1)
                    {
                        vector<ChnDataD>::iterator iter = m_pComtradeInfo->m_Data.GetChnD(chn);
                        if(iter == m_pComtradeInfo->m_Data.ChannelD.end())
                            continue;
                        //绘制数字
                        QString strChnName = QString("  %1: %2 ").arg(iter->m_nDn).arg(iter->m_strChnName);
                        QRect rt0(m_ChnRt.left(),yMid-FONT_HEIGHT/2-1,m_ChnRt.width(),FONT_HEIGHT+2);
                        QList<WaveInfo>::iterator iterColor = m_pComtradeInfo->GetWaveUnit(chn,aord);
                        if(m_isCutting && m_CuttingChn == chn && m_CuttingAorD == aord)
                        {
                            painter.fillRect(rt0,QBrush(QColor(112,112,112)));
                        }
                        if(m_FocusChn == chn && m_FocusAorD == aord)
                        {
                            painter.fillRect(rt0,QBrush(iterColor->m_LineCol));
                            painter.setPen(QPen(Qt::black));
                        }
                        else
                        {
                            painter.setPen(QPen(iterColor->m_LineCol));
                        }
                        painter.drawText(rt0,Qt::AlignLeft|Qt::AlignVCenter,strChnName);
                    }
                }
            }

        }
    }
    if(pL)free(pL);
    if(pR)free(pR);
}
void WaveInfoWidget::DrawTRt(QPainter &painter)
{
    painter.fillRect(m_TRt,QBrush(QColor(64,64,64)));
    painter.setPen(QColor(225,225,225));
    painter.drawLine(m_TRt.left(),m_TRt.top(),m_TRt.right(),m_TRt.top());
    painter.drawText(m_TRt.left()+3,m_TRt.bottom()-3,m_strT);
}

void WaveInfoWidget::paintEvent(QPaintEvent *e)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setFont(m_Font);
    DrawChnRt(painter);
    DrawTRt(painter);
    DrawInfoRt(painter);
}
void WaveInfoWidget::SetChnShow()
{
    switch (m_HideIndex)
    {
    case 0:
        for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
        {
            m_pComtradeInfo->m_WaveList[i].m_isShow = true;
        }
        update();
        break;
    case 1://vector
        for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
        {
            m_pComtradeInfo->m_WaveList[i].m_isShow = false;
            for(int j = 0;j<m_VecShowChnList.size();j++)
            {
                if(m_pComtradeInfo->m_WaveList[i].m_Chn == m_VecShowChnList[j] && m_pComtradeInfo->m_WaveList[i].m_AorD == 0)
                    m_pComtradeInfo->m_WaveList[i].m_isShow = true;
            }
        }
        update();
        break;
    case 2://sequ m_SequShowChnList
        for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
        {
            m_pComtradeInfo->m_WaveList[i].m_isShow = false;
            for(int j = 0;j<m_SequShowChnList.size();j++)
            {
                if(m_pComtradeInfo->m_WaveList[i].m_Chn == m_SequShowChnList[j] && m_pComtradeInfo->m_WaveList[i].m_AorD == 0)
                    m_pComtradeInfo->m_WaveList[i].m_isShow = true;
            }
        }
        update();
    case 3://impe
        for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
        {
            m_pComtradeInfo->m_WaveList[i].m_isShow = false;
            for(int j = 0;j<m_ImpeShowChnList.size();j++)
            {
                if(m_pComtradeInfo->m_WaveList[i].m_Chn == m_ImpeShowChnList[j] && m_pComtradeInfo->m_WaveList[i].m_AorD == 0)
                    m_pComtradeInfo->m_WaveList[i].m_isShow = true;
            }
        }
        update();
    default:
        break;
    }
}
void WaveInfoWidget::CreateDeltaVirtualWave(int index,const QString& name)
{
    vector<ChnDataA>::iterator iterSource;
    if(m_FocusAorD == 0)
    {
        iterSource = m_pComtradeInfo->m_Data.GetChnA(m_FocusChn);
        if(iterSource == m_pComtradeInfo->m_Data.ChannelA.end())
            return;
    }
    else
    {
        iterSource = m_pComtradeInfo->GetAddList(m_FocusChn);
        if(iterSource == m_pComtradeInfo->m_addList.end())
            return;
    }
    ChnDataA tmp;
    m_pComtradeInfo->m_addList.push_back(tmp);
    vector<ChnDataA>::iterator iterNew = m_pComtradeInfo->m_addList.end()-1;
    iterNew->GetInfo(*iterSource);
    iterNew->m_nAn = GetNextID(m_pComtradeInfo);;
    iterNew->m_strChnName = name;
    iterNew->m_pFData = (double*) calloc(m_pComtradeInfo->m_Data.m_nTotalSection,sizeof(double));
    switch(index)
    {
        case 0://后一周波减前一周波
        {
            for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
            {
                int st = 0;
                if(i == 0)
                    st = 0;
                else
                    st = m_pComtradeInfo->m_Data.m_FreqInfo[i-1].m_nSideNum;
                int end = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum;
                double lastVal=0;
                int ptNum = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nWaveNum;
                double b1 = iterSource->m_pFData[ptNum];
                double b2 = iterSource->m_pFData[0];
//                qDebug()<<b1<<b2;
                for(int j = st;j<end;j++)
                {

                    if(j+ptNum<end)
                        iterNew->m_pFData[j] = iterSource->m_pFData[j+ptNum] - iterSource->m_pFData[j];
                    else
                        iterNew->m_pFData[j] = lastVal;
                    if(j+ptNum == end-1)
                    {
                        lastVal = iterNew->m_pFData[j];
                    }
                    if(iterNew->m_max < fabs(iterNew->m_pFData[j]))
                    {
                        iterNew->m_max = fabs(iterNew->m_pFData[j]);
                    }
                    if(iterNew->m_valMax < iterNew->m_pFData[j])
                        iterNew->m_valMax = iterNew->m_pFData[j];
                    if(iterNew->m_valMin > iterNew->m_pFData[j])
                        iterNew->m_valMin =iterNew->m_pFData[j];
                }
            }
        }
        break;
        case 1://所有周波减该频率段第一周波
        {
            for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
            {
                int st = 0;
                if(i == 0)
                    st = 0;
                else
                    st = m_pComtradeInfo->m_Data.m_FreqInfo[i-1].m_nSideNum;
                int end = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum;
                int fistPtNum = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nWaveNum;
                for(int j = st;j<end;j++)
                {
                    if(end - st < fistPtNum)
                    {
                        iterNew->m_pFData[j] = 0;
                    }
                    else
                    {
                        int indexPt = (j-st)%fistPtNum + st;
                        iterNew->m_pFData[j] = iterSource->m_pFData[j] - iterSource->m_pFData[indexPt];
                    } 
                    if(iterNew->m_max < fabs(iterNew->m_pFData[j]))
                    {
                        iterNew->m_max = fabs(iterNew->m_pFData[j]);
                    }
                    if(iterNew->m_valMax < iterNew->m_pFData[j])
                        iterNew->m_valMax = iterNew->m_pFData[j];
                    if(iterNew->m_valMin > iterNew->m_pFData[j])
                        iterNew->m_valMin =iterNew->m_pFData[j];
                }
            }
        }
        break;
        case 2://加前半周波后半周波
        {
            for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
            {
                int st = 0;
                if(i == 0)
                    st = 0;
                else
                    st = m_pComtradeInfo->m_Data.m_FreqInfo[i-1].m_nSideNum;
                int end = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum;
                int ptNum = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nWaveNum;
                int ptNum12 = ptNum/2;
                if(ptNum%2 != 0)
                    ptNum12++;
                double lastVal=0;
                for(int j = st;j<end;j++)
                {
                    if(j+ptNum12<end)
                        iterNew->m_pFData[j] = iterSource->m_pFData[j] + iterSource->m_pFData[j + ptNum12];
                    else
                        iterNew->m_pFData[j] = lastVal;
                    if(j+ptNum12 == end-1)
                        lastVal = iterNew->m_pFData[j];
                    if(iterNew->m_max < fabs(iterNew->m_pFData[j]))
                    {
                        iterNew->m_max = fabs(iterNew->m_pFData[j]);
                    }
                    if(iterNew->m_valMax < iterNew->m_pFData[j])
                        iterNew->m_valMax = iterNew->m_pFData[j];
                    if(iterNew->m_valMin > iterNew->m_pFData[j])
                        iterNew->m_valMin =iterNew->m_pFData[j];
                }
            }
        }
        break;
    }

    int place = m_pComtradeInfo->GetWaveUnitIndex(m_FocusChn,m_FocusAorD);
    m_pComtradeInfo->AddWaveInfo(place+1,*iterNew,m_pComtradeInfo->GetWaveUnit(m_FocusChn,m_FocusAorD)->m_LineCol);
    m_pComtradeInfo->InitWaveDrawInfoOrigin();

    place = m_pComtradeInfo->GetLineShowIndex(m_FocusChn,m_FocusAorD);
    m_pComtradeInfo->InsertLineShow(place+1,iterNew->m_nAn,2);
    m_pComtradeInfo->SetPos();
}
void WaveInfoWidget::CreateDCVirtualWave(const QString& name)
{
    vector<ChnDataA>::iterator iterSource;
    if(m_FocusAorD == 0)
    {
        iterSource = m_pComtradeInfo->m_Data.GetChnA(m_FocusChn);
        if(iterSource == m_pComtradeInfo->m_Data.ChannelA.end())
            return;
    }
    else
    {
        iterSource = m_pComtradeInfo->GetAddList(m_FocusChn);
        if(iterSource == m_pComtradeInfo->m_addList.end())
            return;
    }
    ChnDataA tmp;
    m_pComtradeInfo->m_addList.push_back(tmp);
    vector<ChnDataA>::iterator iterNew = m_pComtradeInfo->m_addList.end()-1;
    iterNew->GetInfo(*iterSource);
    iterNew->m_nAn = GetNextID(m_pComtradeInfo);;
    iterNew->m_strChnName = name;
    iterNew->m_pFData = (double*) calloc(m_pComtradeInfo->m_Data.m_nTotalSection,sizeof(double));

    for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
    {
        int st = 0;
        if(i == 0)
            st = 0;
        else
            st = m_pComtradeInfo->m_Data.m_FreqInfo[i-1].m_nSideNum;
        int end = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum;
        int ptNum = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nWaveNum;
        double *pBase = nullptr;
        double *pRst = (double*)calloc(ptNum,sizeof(double));
        double ang;
        for(int j = st;j<end;j++)
        {
            pBase =  GetCalPoint1(m_pComtradeInfo,j,iterSource->m_pFData,ptNum);
            calc_wave_value(ptNum,pBase,pRst,ang);
            iterNew->m_pFData[j] = pRst[0];
            if(iterNew->m_max < fabs(iterNew->m_pFData[j]))
            {
                iterNew->m_max = fabs(iterNew->m_pFData[j]);
            }
            if(iterNew->m_valMax < iterNew->m_pFData[j])
                iterNew->m_valMax = iterNew->m_pFData[j];
            if(iterNew->m_valMin > iterNew->m_pFData[j])
                iterNew->m_valMin =iterNew->m_pFData[j];
        }
        if(pRst)free(pRst);
    }
    int place = m_pComtradeInfo->GetWaveUnitIndex(m_FocusChn,m_FocusAorD);
    m_pComtradeInfo->AddWaveInfo(place+1,*iterNew,m_pComtradeInfo->GetWaveUnit(m_FocusChn,m_FocusAorD)->m_LineCol);
    m_pComtradeInfo->InitWaveDrawInfoOrigin();

    place = m_pComtradeInfo->GetLineShowIndex(m_FocusChn,m_FocusAorD);
    m_pComtradeInfo->InsertLineShow(place+1,iterNew->m_nAn,2);
    m_pComtradeInfo->SetPos();
}
void WaveInfoWidget::CreateHarmonicVirtualWave(int harm,const QString& name)
{
    vector<ChnDataA>::iterator iterSource;
    if(m_FocusAorD == 0)
    {
        iterSource = m_pComtradeInfo->m_Data.GetChnA(m_FocusChn);
        if(iterSource == m_pComtradeInfo->m_Data.ChannelA.end())
            return;
    }
    else
    {
        iterSource = m_pComtradeInfo->GetAddList(m_FocusChn);
        if(iterSource == m_pComtradeInfo->m_addList.end())
            return;
    }
    ChnDataA tmp;
    m_pComtradeInfo->m_addList.push_back(tmp);
    vector<ChnDataA>::iterator iterNew = m_pComtradeInfo->m_addList.end()-1;
    iterNew->GetInfo(*iterSource);
    iterNew->m_nAn = GetNextID(m_pComtradeInfo);;
    iterNew->m_strChnName = name;
    iterNew->m_pFData = (double*) calloc(m_pComtradeInfo->m_Data.m_nTotalSection,sizeof(double));

    for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
    {
        int st = 0;
        if(i == 0)
            st = 0;
        else
            st = m_pComtradeInfo->m_Data.m_FreqInfo[i-1].m_nSideNum;
        int end = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nSideNum;
        int ptNum = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nWaveNum;
        double *pBase = nullptr;
        double *pRst = (double*)calloc(ptNum,sizeof(double));
        double ang;
        for(int j = st;j<end;j++)
        {
            pBase =  GetCalPoint1(m_pComtradeInfo,j,iterSource->m_pFData,ptNum);
            calc_wave_value(ptNum,pBase,pRst,ang);
            iterNew->m_pFData[j] = pRst[harm];
            if(iterNew->m_max < fabs(iterNew->m_pFData[j]))
            {
                iterNew->m_max = fabs(iterNew->m_pFData[j]);
            }
            if(iterNew->m_valMax < iterNew->m_pFData[j])
                iterNew->m_valMax = iterNew->m_pFData[j];
            if(iterNew->m_valMin > iterNew->m_pFData[j])
                iterNew->m_valMin =iterNew->m_pFData[j];
        }
        if(pRst)free(pRst);
    }
    int place = m_pComtradeInfo->GetWaveUnitIndex(m_FocusChn,m_FocusAorD);
    m_pComtradeInfo->AddWaveInfo(place+1,*iterNew,m_pComtradeInfo->GetWaveUnit(m_FocusChn,m_FocusAorD)->m_LineCol);
    m_pComtradeInfo->InitWaveDrawInfoOrigin();

    place = m_pComtradeInfo->GetLineShowIndex(m_FocusChn,m_FocusAorD);
    m_pComtradeInfo->InsertLineShow(place+1,iterNew->m_nAn,2);
    m_pComtradeInfo->SetPos();
}

void WaveInfoWidget::resizeEvent(QResizeEvent *e)
{
    SetRect();
    update();
}
void WaveInfoWidget::slotGetHState(bool b)
{
    m_isH = b;
    SetRect();
    update();
}
void WaveInfoWidget::slotGetHState(int t)
{
    m_posX = t;
}
void WaveInfoWidget::slotGetVState(int t)
{
    m_posY=t;
    update();
}
void WaveInfoWidget::slotGetlT(int t)
{
    m_lT = t;
    update();
}
void WaveInfoWidget::slotGetrT(int t)
{
    m_rT = t;
    update();
}

//左键
void WaveInfoWidget::slotGetChn()//拾取通道
{
//    QMessageBox::warning(this,"","L1 slotGetChn");
    m_isCutting = true;
    m_CuttingChn = m_FocusChn;
    m_CuttingAorD = m_FocusAorD;
//    QString str = QString("%1 %2").arg(m_CuttingChn).arg(m_CuttingAorD);
//    QMessageBox::warning(this,"",str);
    update();
}
void WaveInfoWidget::slotHideChn()//隐藏通道
{
    m_pComtradeInfo->SetLineShow(m_FocusChn,m_FocusAorD,false);
    m_pComtradeInfo->SetPos();
    emit updateWave();

}
void WaveInfoWidget::slotOverlapChn()//重叠通道
{
    if(m_CuttingChn == m_FocusChn && m_CuttingAorD == m_FocusAorD)
        return;
    int index = m_pComtradeInfo->GetLineShowIndex(m_FocusChn,m_FocusAorD);
    if(index == -1)
        return;
    int aord = m_pComtradeInfo->m_WaveDrawList[index].m_DrawList[0].m_AorD;
    int chn =  m_pComtradeInfo->m_WaveDrawList[index].m_DrawList[0].m_Chn;
    m_pComtradeInfo->RemoveLineShow(m_CuttingChn,m_CuttingAorD);
    index = m_pComtradeInfo->GetLineShowIndex(chn,aord);
    if(index == -1)
        return;
    m_pComtradeInfo->AddLineShow(index,m_CuttingChn,m_CuttingAorD);
    m_pComtradeInfo->SetPos();
    m_CuttingAorD = m_CuttingChn = -1;
    m_isCutting = false;
    emit updateWave();
}
void WaveInfoWidget::slotPastChn()//插入项
{
    if(m_SelChn == -1 || m_SelAorD == -1)
        return;
    if(m_CuttingChn == m_SelChn && m_CuttingAorD == m_SelAorD)
    {
    }
    else
    {
        m_pComtradeInfo->RemoveLineShow(m_CuttingChn,m_CuttingAorD);
        int index = m_pComtradeInfo->GetLineShowIndex(m_SelChn,m_SelAorD);
        if(m_bInsertNext)
            index++;
        m_pComtradeInfo->InsertLineShow(index,m_CuttingChn,m_CuttingAorD);
    }


    m_pComtradeInfo->SetPos();
    m_SelChn= m_SelAorD=m_CuttingAorD = m_CuttingChn = -1;
    m_isCutting = false;
    emit updateWave();
}
void WaveInfoWidget::slotRevoke()//撤销选择
{
    m_CuttingAorD = m_CuttingChn = -1;
    m_isCutting = false;
    update();
}

void WaveInfoWidget::slotSetCol()//设置颜色
{
    QMessageBox::warning(this,"","L3 slotSetCol");
}
void WaveInfoWidget::slotShowD()//显示离散点
{
    QMessageBox::warning(this,"","L4 slotShowD");
}
void WaveInfoWidget::slotYPull(bool b)//纵向展开
{
//    QMessageBox::warning(this,"","L5 slotYPull");
    signalYPull(m_FocusChn,m_FocusAorD,b);
}
void WaveInfoWidget::slotReverse()//反向展示
{
    QMessageBox::warning(this,"","L6 slotReverse");
}
void WaveInfoWidget::slotWaveAnalysis()//谐波频谱分析
{
    if(m_FocusChn != -1 && (m_FocusAorD == 0 || m_FocusAorD == 2))
        emit singleHa(m_FocusChn,m_FocusAorD);
}
void WaveInfoWidget::slotUnCircAnalysis()//非周期分量分析
{
    QMessageBox::warning(this,"","L8 slotUnCircAnalysis");
}
void WaveInfoWidget::slotFindVal()//查找瞬时值
{
    QMessageBox::warning(this,"","L9 slotFindVal");
}
void WaveInfoWidget::slotSetChnPar()//设置交流通道参数
{
//    QMessageBox::warning(this,"","L10 slotSetChnPar");
    ChannelACSetDlg dlg(m_FocusChn,m_FocusAorD,m_pComtradeInfo);
    if(dlg.exec() == QDialog::Accepted)
        emit updateWave();
}
void WaveInfoWidget::slotSetUnChnPar()//设置非交流通道参数
{
    QMessageBox::warning(this,"","L11 slotSetUnChnPar");
}
void WaveInfoWidget::slotSetDigitalPar()//设置数字通道参数
{
    ChannelDSetDlg dlg(m_FocusChn,m_FocusAorD,m_pComtradeInfo);
    if(dlg.exec() == QDialog::Accepted)
        emit updateWave();
}
//左键子菜单 衍生虚通道
void WaveInfoWidget::slotDelta()//突变量
{
    vector<ChnDataA>::iterator iter;
    if(m_FocusAorD == 0)
        iter = m_pComtradeInfo->m_Data.GetChnA(m_FocusChn);
    else
        iter = m_pComtradeInfo->GetAddList(m_FocusChn);
    DeltaVirtualWaveDlg dlg(iter->m_strChnName);
    if(dlg.exec() == QDialog::Accepted)
    {
        CreateDeltaVirtualWave(dlg.m_Index,dlg.m_rtStrName);
        emit updateWave();
    }
}
void WaveInfoWidget::slotDCPart()//直流分量
{
    vector<ChnDataA>::iterator iter;
    if(m_FocusAorD == 0)
        iter = m_pComtradeInfo->m_Data.GetChnA(m_FocusChn);
    else
        iter = m_pComtradeInfo->GetAddList(m_FocusChn);
    DCVirtualWaveDlg dlg(iter->m_strChnName);
    if(dlg.exec() == QDialog::Accepted)
    {
        CreateDCVirtualWave(dlg.m_rtStrName);
        emit updateWave();
    }
}
void WaveInfoWidget::slotHarmCompt()//谐波
{
    int n = 10000;
    for(int i = 0;i<m_pComtradeInfo->m_Data.m_nFreqNum;i++)
    {
        if(n>m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nWaveNum)
            n = m_pComtradeInfo->m_Data.m_FreqInfo[i].m_nWaveNum;
    }
    if(n == 10000)
        n = 2;
    vector<ChnDataA>::iterator iter;
    if(m_FocusAorD == 0)
        iter = m_pComtradeInfo->m_Data.GetChnA(m_FocusChn);
    else
        iter = m_pComtradeInfo->GetAddList(m_FocusChn);
    HarmonicVirtualWaveDlg dlg(iter->m_strChnName,n);
    if(dlg.exec() == QDialog::Accepted)
    {
        CreateHarmonicVirtualWave(dlg.m_Harm,dlg.m_rtStrName);
        emit updateWave();
    }
}
void WaveInfoWidget::slotWHWF()//海明窗滤波
{

}
void WaveInfoWidget::slotOPDF()//一点差分滤波
{

}
void WaveInfoWidget::slotSignalFreq()//信号频率（零交越法）
{

}
void WaveInfoWidget::slotBaseFreq()//基波频率（DFT插值修正法）
{

}
//右键消息
void WaveInfoWidget::slotShowPorS(bool isP)//显示一次值
{
    m_pShowPVal->setChecked(isP);
    if(isP)
        m_nPS = 0;
    else
        m_nPS = 1;
    update();
}
void WaveInfoWidget::slotShowTrue(bool b)//显示有效值
{
    m_pShowActVal->setChecked(b);
    if(b)
    {
        m_nShowVal = 1;
        m_pShowBaseVal->setChecked(false);
    }
    else
    {
        m_nShowVal = 0;
    }
    update();
}
void WaveInfoWidget::slotShowBase(bool b)//显示基波有效值
{
    m_pShowBaseVal->setChecked(b);
    if(b)
    {
        m_nShowVal = 2;
        m_pShowActVal->setChecked(false);
    }
    else
    {
        m_nShowVal = 0;
    }
    update();
}
void WaveInfoWidget::slotShowAng(bool b)//显示相角
{
    m_pShowAng->setChecked(b);
    if(b)
        m_nShowAng = 1;
    else
        m_nShowAng = 0;
    update();
}
void WaveInfoWidget::slotSelChn()//选择显示通道
{
    ChooseChnShowDlg dlg(m_pComtradeInfo);
    if(dlg.exec() == QDialog::Accepted)
    {
        emit updateWave();
    }
}
void WaveInfoWidget::slotRestore()//还原
{
    m_pComtradeInfo->m_WaveDrawList.clear();
    m_pComtradeInfo->m_WaveDrawList = m_pComtradeInfo->m_WaveDrawOrginList;
    m_pComtradeInfo->SetPos();
    emit updateWave();
}

void WaveInfoWidget::slotShowAll()//显示所有隐藏的通道
{
    for(int i = 0;i<m_pComtradeInfo->m_WaveList.size();i++)
    {
        int chn = m_pComtradeInfo->m_WaveList[i].m_Chn;
        int aord = m_pComtradeInfo->m_WaveList[i].m_AorD;
        m_pComtradeInfo->SetLineShow(chn,aord,true);
    }
    m_pComtradeInfo->SetPos();
    emit updateWave();
}
void WaveInfoWidget::slotHideDChn()//隐藏没有变位的开关量通道
{
    for(int i = 0;i<m_pComtradeInfo->m_Data.ChannelD.size();i++)
    {
        if(m_pComtradeInfo->m_Data.ChannelD[i].m_bChange==false)
        {
            m_pComtradeInfo->SetLineShow(m_pComtradeInfo->m_Data.ChannelD[i].m_nDn,1,false);
        }
    }
    m_pComtradeInfo->SetPos();
    emit updateWave();
}
void WaveInfoWidget::slotGetShowT0(bool b)
{
    m_pShowT0->setChecked(b);
}
void WaveInfoWidget::slotShowT0(bool b)//显示录波触发点T0时标
{
//    QMessageBox::warning(this,"","R9 slotShowT0");
//    if(m_isShowT0)
//    {
//        m_isShowT0 = false;
//        m_pShowT0->setText(tr("Show T0 Cursor"));// = new QAction(tr("Show T0 Cursor"));//显示录波触发点T0时标
//    }
//    else
//    {
//        m_isShowT0 = true;
//        m_pShowT0->setText(tr("Hide T0 Cursor"));// = new QAction(tr("Show T0 Cursor"));//显示录波触发点T0时标
//    }
    emit signalShowT0(b);
}
