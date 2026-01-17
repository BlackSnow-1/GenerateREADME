#include "hadlg.h"
#include<QDebug>
#include<QFileDialog>
#include<QFile>
#include<QMessageBox>
extern SoftSetting g_SoftSetting;
HADlg::HADlg(ComtradeInfo *pInfo,bool ps,QWidget *parent)
    : QWidget{parent}
{
 //   setWindowFlag(Qt::WindowStaysOnTopHint);
    setWindowTitle(tr("Multi-channels Harmonious List"));
    setAutoFillBackground(true);
    m_pMode = nullptr;
    m_pInfo = pInfo;
    m_Row = m_pInfo->m_Data.m_nChnA;
    m_T = 0;
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;
    m_selRow = 0;
    m_pData = nullptr;
    setMinimumSize(200,200);
//    QSpinBox *m_pSpinBox;
//    QPushButton *m_pBtn;
//    QScrollArea *m_ScrArea;
//    QLabel *m_pLabel;
    int num = 0;
    for(int i = 0;i<m_pInfo->m_Data.m_nFreqNum;i++)
    {
        if(m_T<m_pInfo->m_Data.m_FreqInfo[i].m_nSideNum)
        {
            num = m_pInfo->m_Data.m_FreqInfo[i].m_nFreq/m_pInfo->m_Data.m_nLineFreq;
            break;
        }
    }
//    m_pBase = (double*)calloc(m_Num,sizeof(double));
//    m_pRst = (double*)calloc(m_Num,sizeof(double));
    int maxFFT = num/2-1;
    if(maxFFT>MAX_FFT) maxFFT = MAX_FFT;
    m_pSpinBox = new QSpinBox;
    m_pSpinBox->setRange(2,maxFFT);
    if(maxFFT>10)
        m_pSpinBox->setValue(10);
    else
        m_pSpinBox->setValue(maxFFT);
//    m_pSpinBox->s
    QTableView a;
    m_pTable = new QTableView;
    m_pTable->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTable->setSelectionMode(QAbstractItemView::SingleSelection);
//    m_Mode.setColumnCount(10);
//    m_Mode.setRowCount(10);
    m_pMode = new QStandardItemModel;
    m_pTable->setModel(m_pMode);
    QPushButton *pBtn = new QPushButton(tr("Save [.csv]"));
    QLabel *pLabel = new QLabel(tr("Max Harm. Times:"));
    QHBoxLayout *pHL = new QHBoxLayout;
    pHL->addWidget(pLabel);
    pHL->addWidget(m_pSpinBox);
    pHL->addStretch();
    pHL->addWidget(pBtn);

    QVBoxLayout *pVL = new QVBoxLayout;
    pVL->addLayout(pHL);
    pVL->addWidget(m_pTable);
    m_pChart = new HAChart;

    QHBoxLayout *pMain = new QHBoxLayout(this);
    pMain->addLayout(pVL);
    pMain->addWidget(m_pChart);
    pMain->setStretch(0,3);
    pMain->setStretch(1,2);
//    QHBoxLayout *p;
//    QSpacerItem p1;
//    p->addSpacerItem(new QSpacerItem())
    connect(pBtn,SIGNAL(clicked()),this,SLOT(slotSaveCsv()));
    connect(m_pSpinBox,SIGNAL(valueChanged(int)),this,SLOT(slotSpinBoxValChange(int)));
    connect(m_pTable,SIGNAL(clicked(QModelIndex)),this,SLOT(slotClickedTable(QModelIndex)));

}
HADlg::~HADlg()
{
//    if(m_pBase)free(m_pBase);
//    if(m_pRst)free(m_pRst);
}
void HADlg::SetMode()
{
    int fft = m_pSpinBox->value();
//    m_pTable->setSelectionModel()
    m_pMode->setColumnCount(fft+2);
    m_pMode->setRowCount(m_Row);
    m_pTable->setModel(m_pMode);
    m_pTable->setColumnWidth(0,230);
    m_pTable->setColumnWidth(1,180);
    m_CsvStr.clear();
    for(int i =2;i<fft+2;i++)
        m_pTable->setColumnWidth(i,140);
    m_pMode->setHeaderData(0,Qt::Horizontal,tr("Channel"));//通道名称
    m_pMode->setHeaderData(1,Qt::Horizontal,tr("Base Part"));//基波分量
    m_pMode->setHeaderData(2,Qt::Horizontal,tr("DC Part"));//直流分量
    m_CsvStr = tr("Channel")+","+tr("Base Part")+","+tr("DC Part");
    for(int i = 1;i<fft;i++)
    {
        QString tmpstr1 = QString("%1  %2").arg(i+1).arg(tr("Harm."));
        m_pMode->setHeaderData(2+i,Qt::Horizontal,tmpstr1);//直流分量
        m_CsvStr += ",";
        m_CsvStr += tmpstr1;
    }
    m_CsvStr+="\n";

    int num = 0;
    for(int i = 0;i<m_pInfo->m_Data.m_nFreqNum;i++)
    {
        if(m_T<m_pInfo->m_Data.m_FreqInfo[i].m_nSideNum)
        {
            num = m_pInfo->m_Data.m_FreqInfo[i].m_nFreq/m_pInfo->m_Data.m_nLineFreq;
            break;
        }
    }
    double *pBase = (double*)calloc(num,sizeof(double));
    double *pRst = (double*)calloc(num,sizeof(double));
    bool showP = false;
    for(int i = 0;i<m_Row;i++)
    {
        //序号 名称
        QString str= QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName);
        QString struu;
        m_pMode->setData(m_pMode->index(i,0,QModelIndex()),str);
        m_CsvStr += str;
        int actT =  GetCalPoint(m_pInfo,m_T,m_pInfo->m_Data.ChannelA[i].m_pFData,num,pBase);

        if(m_nPS == 0)
            struu = "k"+m_pInfo->m_Data.ChannelA[i].m_strUu;
        else
            struu = m_pInfo->m_Data.ChannelA[i].m_strUu;

        double ang1;
        calc_wave_value(num,pBase,pRst,ang1);
        //判断是否需要输出比例 如果小于零飘阈值，则不再输出
        double secondVal = 0;
        if(m_pInfo->m_Data.ChannelA[i].m_nPS == 0)
        {
            secondVal = ComtradeInfo::GetSfromP(pRst[1],m_pInfo->m_Data.ChannelA[i].m_fPrimary,m_pInfo->m_Data.ChannelA[i].m_fSecondary);
        }
        else
        {
            secondVal = pRst[1];
        }
        if(secondVal<g_SoftSetting.m_ZeroV)
            showP = false;
        else
            showP = true;
//        if(m_nPS == 0)//一次值
//        {
//            if(m_pInfo->m_Data.ChannelA[i].m_nPS == 0)
//            {}
//            else
//                pRst[j] = ComtradeInfo::GetPfromS(pRst[j],m_pInfo->m_Data.ChannelA[i].m_fPrimary,m_pInfo->m_Data.ChannelA[i].m_fSecondary);
//            pRst[j] = pRst[j]/1000.0f;
//            struu = "k"+m_pInfo->m_Data.ChannelA[i].m_strUu;
//        }
//        else
//        {
//            if(m_pInfo->m_Data.ChannelA[i].m_nPS == 0)
//                pRst[j] = ComtradeInfo::GetSfromP(pRst[j],m_pInfo->m_Data.ChannelA[i].m_fPrimary,m_pInfo->m_Data.ChannelA[i].m_fSecondary);
//            struu = m_pInfo->m_Data.ChannelA[i].m_strUu;
//        }
        //谐波
        QString tmpstr11;
        QString tmpstr12;
        QString tmpstr13;
        for(int j = 0;j<fft+1;j++)
        {
            if(m_nPS == 0)
            {
                if(m_pInfo->m_Data.ChannelA[i].m_nPS == 0)
                {}
                else
                    pRst[j] = ComtradeInfo::GetPfromS(pRst[j],m_pInfo->m_Data.ChannelA[i].m_fPrimary,m_pInfo->m_Data.ChannelA[i].m_fSecondary);
                pRst[j] = pRst[j]/1000.0f;
                struu = "k"+m_pInfo->m_Data.ChannelA[i].m_strUu;
            }
            else
            {
                if(m_pInfo->m_Data.ChannelA[i].m_nPS == 0)
                    pRst[j] = ComtradeInfo::GetSfromP(pRst[j],m_pInfo->m_Data.ChannelA[i].m_fPrimary,m_pInfo->m_Data.ChannelA[i].m_fSecondary);
                struu = m_pInfo->m_Data.ChannelA[i].m_strUu;
            }

            if(j == 0)//直流
            {

                double perc = fabs(pRst[j])*100.0/fabs(pRst[1]);
                if(perc<100 && showP)
                {
                    str = QString("%1%2; %3%").arg(QString::number(pRst[j],'f',3)).arg(struu).arg(QString::number(perc,'f',2),6,QChar(' '));
                }
                else
                    str = QString("%1%2;        ").arg(QString::number(pRst[j],'f',3)).arg(struu);
                tmpstr11 = QString("%1%2").arg(QString::number(pRst[j],'f',3)).arg(struu);
                m_pMode->setData(m_pMode->index(i,2,QModelIndex()),str);
            }
            else if(j == 1)//基波
            {
                str = QString("%1%2 %3%4%5").arg(QString::number(pRst[j],'f',3)).arg(struu).arg(tr("ang")).arg(QString::number(ang1,'f',3)).arg(tr("deg"));
                m_pMode->setData(m_pMode->index(i,1,QModelIndex()),str);
                tmpstr12 = QString("%1%2").arg(QString::number(pRst[j],'f',3)).arg(struu);
            }
            else
            {
                double perc = fabs(pRst[j])*100.0/fabs(pRst[1]);
                if(perc<100 && showP)
                    str = QString("%1%2; %3%").arg(QString::number(pRst[j],'f',3)).arg(struu).arg(QString::number(perc,'f',2),6,QChar(' '));
                else
                    str = QString("%1%2;        ").arg(QString::number(pRst[j],'f',3)).arg(struu);
                m_pMode->setData(m_pMode->index(i,j+1,QModelIndex()),str);
                tmpstr13 += ",";
                tmpstr13 += QString("%1%2").arg(QString::number(pRst[j],'f',3)).arg(struu);
            }
        }
        m_CsvStr += ",";
        m_CsvStr += tmpstr12;
        m_CsvStr += ",";
        m_CsvStr += tmpstr11;
        m_CsvStr += tmpstr13;
        m_CsvStr +="\n";
    }
    if(pBase)free(pBase);
    if(pRst)free(pRst);
//    m_pTable->update();
}
void HADlg::SetChart()
{
    int fft = m_pSpinBox->value();
    if(m_pMode == nullptr)
        return;
//    qDebug()<<fft;

    QList<double> list;
    for(int i = 1;i<fft;i++)
    {
        QString str = m_pMode->data(m_pMode->index(m_selRow,2+i,QModelIndex())).toString();
        QStringList strList = str.split(';',QString::SkipEmptyParts,Qt::CaseInsensitive);

        if(strList.size() != 2)
            list.push_back(0);
        else
        {
            QStringList strList1 = strList[1].split('%');
            if(strList1.size()<=0)
                list.push_back(0);
            else
               list.push_back(strList1[0].toDouble());
//            qDebug()<<strList[0]<<strList[1]<<strList1[0]<<list.last();
        }
    }

    QString str1 = m_pMode->data(m_pMode->index(m_selRow,0,QModelIndex())).toString();
//    qDebug()<<str1;
    QStringList strList1 = str1.split(':',QString::SkipEmptyParts,Qt::CaseInsensitive);
//    qDebug()<<strList1;

    QColor col(Qt::gray);
    if(strList1.size() >0)
    {
        int chn = strList1[0].toInt();
        for(int i = 0;i < m_pInfo->m_WaveList.size();i++)
        {
            if( (m_pInfo->m_WaveList[i].m_AorD == 0 || m_pInfo->m_WaveList[i].m_AorD == 2) && m_pInfo->m_WaveList[i].m_Chn == chn)
            {
                col = m_pInfo->m_WaveList[i].m_LineCol;
                break;
            }
        }
    }
    m_pChart->setData(list,col);
}
void HADlg::slotSaveCsv()
{
//    qDebug()<<"save csv";
    QString path=QFileDialog::getSaveFileName(this,tr("Save CSV"),".","*.csv");
    if(path.isEmpty())
        return;
//    qDebug()<<path;
    QFile file(path);
    if(!file.open(QIODevice::Text|QIODevice::WriteOnly))
    {
        QMessageBox::warning(this,tr("Save CSV"),tr("Save CSV failed!"));
        return;
    }
//    qDebug()<<m_CsvStr;
    if(!m_CsvStr.isEmpty())
        file.write(m_CsvStr.toLocal8Bit()   );
    file.close();
}
void HADlg::slotSpinBoxValChange(int val)
{
    SetMode();
    SetChart();
}

void HADlg::slotClickedTable(QModelIndex m)
{
    m_selRow = m.row();
    SetChart();
}
void HADlg::slotT(int T)
{
    m_T = T;
    SetMode();
    SetChart();
}
void HADlg::slotPS(bool ps)
{
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;
    SetMode();
    SetChart();
}
void HADlg::closeEvent(QCloseEvent *e)
{
    emit closeSignal();
//    this->close();
}
