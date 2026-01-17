#include "hasinglechndlg.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>
extern SoftSetting g_SoftSetting;
HaSingleChnDlg::HaSingleChnDlg(ComtradeInfo *pInfo,bool ps,QWidget *parent)
    : QWidget{parent}
{
    m_pMode = nullptr;
    m_pInfo = pInfo;
    m_T = 0;
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;
    m_Chn = -1;
    m_AorD = -1;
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
    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
//    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_pTable->setFixedWidth(280);
//    m_Mode.setColumnCount(10);
//    m_Mode.setRowCount(10);
    m_pMode = new QStandardItemModel;
    m_pTable->setModel(m_pMode);
    QPushButton *pBtn = new QPushButton(tr("Save [.csv]"));
    QLabel *pLabel = new QLabel(tr("Max Harm. Times:"));
    QHBoxLayout *pHL = new QHBoxLayout;
    pHL->addWidget(pLabel);
    pHL->addWidget(m_pSpinBox);
    pHL->addSpacing(10);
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
    SetMode();
    SetChart();
    connect(pBtn,SIGNAL(clicked()),this,SLOT(slotSaveCsv()));
    connect(m_pSpinBox,SIGNAL(valueChanged(int)),this,SLOT(slotSpinBoxValChange(int)));
//    connect(m_pTable,SIGNAL(clicked(QModelIndex)),this,SLOT(slotClickedTable(QModelIndex)));
}
void HaSingleChnDlg::SetChart()
{
    int fft = m_pSpinBox->value();
    if(m_pMode == nullptr)
        return;

    QList<double> list;
    for(int i = 1;i<fft;i++)
    {
        QString str = m_pMode->data(m_pMode->index(i,2,QModelIndex())).toString();
        if(str.isEmpty())
            list.push_back(0);
        else
        {
            str.remove(QRegExp("%"));
            list.push_back(str.toDouble());
        }
    }

    QList<WaveInfo>::iterator iter;
    iter = m_pInfo->GetWaveUnit(m_Chn,m_AorD);
    QColor col(Qt::gray);
    if(iter != m_pInfo->m_WaveList.end())
        col = iter->m_LineCol;
    m_pChart->setData(list,col);
}
void HaSingleChnDlg::SetMode()
{
    if( m_Chn == -1 ||(m_AorD != 0 && m_AorD != 2))
        return;
    vector<ChnDataA>::iterator iterA;
    if(m_AorD == 0)
    {
        iterA = m_pInfo->m_Data.GetChnA(m_Chn);
        if(iterA == m_pInfo->m_Data.ChannelA.end())
            return;
    }
    else
    {
        iterA = m_pInfo->GetAddList(m_Chn);
        if(iterA == m_pInfo->m_addList.end())
            return;
    }

    int fft = m_pSpinBox->value();

    m_pMode->setColumnCount(3);
    m_pMode->setRowCount(fft+1);
    m_pTable->setModel(m_pMode);
    m_CsvStr.clear();
    m_pMode->setHeaderData(0,Qt::Horizontal,tr("Harm."));//通道名称
    m_pMode->setHeaderData(1,Qt::Horizontal,tr("Quantity"));//基波分量
    m_pMode->setHeaderData(2,Qt::Horizontal,tr("Ratio"));//直流分量
    m_CsvStr = tr("Harm.") + "," + tr("Quantity") + "," + tr("Ratio");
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

    int actT =  GetCalPoint(m_pInfo,m_T,iterA->m_pFData,num,pBase);

    QString struu;
    if(m_nPS == 0)
        struu = "k"+iterA->m_strUu;
    else
        struu = iterA->m_strUu;
    double ang1;
    calc_wave_value(num,pBase,pRst,ang1);
    double secondVal = 0;
    bool showP = false;
    if(iterA->m_nPS == 0)
    {
        secondVal = ComtradeInfo::GetSfromP(pRst[1],iterA->m_fPrimary,iterA->m_fSecondary);
    }
    else
    {
        secondVal = pRst[1];
    }
    if(secondVal<g_SoftSetting.m_ZeroV)
        showP = false;
    else
        showP = true;
    QString str;
    for(int j = 0;j<fft+1;j++)
    {
        if(m_nPS == 0)
        {
            if(iterA->m_nPS == 0)
            {}
            else
                pRst[j] = ComtradeInfo::GetPfromS(pRst[j],iterA->m_fPrimary,iterA->m_fSecondary);
            pRst[j] = pRst[j]/1000.0f;
        }
        else
        {
            if(iterA->m_nPS == 0)
                pRst[j] = ComtradeInfo::GetSfromP(pRst[j],iterA->m_fPrimary,iterA->m_fSecondary);
        }

        if(j == 0)//直流
        {
            double perc = fabs(pRst[j])*100.0/fabs(pRst[1]);

            m_pMode->setData(m_pMode->index(1,0,QModelIndex()),tr("DC Part"));
            m_CsvStr +="DC Part,";
            str = QString("%1%2").arg(QString::number(pRst[j],'f',3)).arg(struu);
            m_pMode->setData(m_pMode->index(1,1,QModelIndex()),str);
            m_CsvStr += str;
            m_CsvStr += ",";
            if(perc<100 && showP)
                str = QString("%1%").arg(QString::number(perc,'f',2),6,QChar(' '));
            else
                str.clear();
            m_pMode->setData(m_pMode->index(1,2,QModelIndex()),str);
            m_CsvStr += str;
            m_CsvStr += "\n";
        }
        else if(j == 1)//基波
        {
            m_pMode->setData(m_pMode->index(0,0,QModelIndex()),tr("Base Part"));
            str = QString("%1%2").arg(QString::number(pRst[j],'f',3)).arg(struu);
            m_pMode->setData(m_pMode->index(0,1,QModelIndex()),str);
            str.clear();
            m_pMode->setData(m_pMode->index(0,2,QModelIndex()),str);
        }
        else
        {
            str =  QString("%1 %2").arg(j).arg(tr("Harm."));
            m_pMode->setData(m_pMode->index(j,0,QModelIndex()),str);
            m_CsvStr += str;
            m_CsvStr += ",";
            str = QString("%1%2").arg(QString::number(pRst[j],'f',3)).arg(struu);
            m_pMode->setData(m_pMode->index(j,1,QModelIndex()),str);
            m_CsvStr += str;
            m_CsvStr += ",";
            double perc = fabs(pRst[j])*100.0/fabs(pRst[1]);
            if(perc<100 && showP)
                str = QString("%1%").arg(QString::number(perc,'f',2),6,QChar(' '));
            else
                str.clear();

            m_pMode->setData(m_pMode->index(j,2,QModelIndex()),str);
            m_CsvStr += str;
            m_CsvStr += "\n";
        }
    }
    if(pBase)free(pBase);
    if(pRst)free(pRst);
//    m_pTable->update();
}


void HaSingleChnDlg::slotSaveCsv()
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
void HaSingleChnDlg::slotSpinBoxValChange(int val)
{
    SetMode();
    SetChart();
}
void HaSingleChnDlg::slotClickedTable(QModelIndex m)
{

}
void HaSingleChnDlg::slotT(int T)
{
    m_T = T;
    SetMode();
    SetChart();
}
void HaSingleChnDlg::slotPS(bool ps)
{
    if(ps)
        m_nPS = 0;
    else
        m_nPS = 1;
    SetMode();
    SetChart();
}
void HaSingleChnDlg::slotSelectChn(int chn,int AorD)
{
    m_Chn = chn;
    m_AorD= AorD;
    SetMode();
    SetChart();
}
