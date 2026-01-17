#include "statuseventlistdlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QDebug>
#include <QFileDialog>
#include <QMessageBox>
StatusEventListDlg::StatusEventListDlg(ComtradeInfo *pInfo,QWidget *parent)
    : QWidget{parent}
{
    setMinimumHeight(200);
    m_pInfo = pInfo;
    m_lT = 0;
    QLabel *pLabel1 = new QLabel(tr("Delta Time Format"));
    m_pComboBox1 = new QComboBox;
    m_pComboBox1->addItem("ms.us");
    m_pComboBox1->addItem("mm:ss.us");
    connect(m_pComboBox1,SIGNAL(currentIndexChanged(int)),this,SLOT(slotBoxTime(int)));
    QLabel* pLabel2 = new QLabel(tr("Delta Time Base Point"));
    m_pComboBox = new QComboBox;
    connect(m_pComboBox,SIGNAL(currentIndexChanged(int)),this,SLOT(slotBoxTsel(int)));
    QPushButton *pBtn = new QPushButton(tr("Save[.csv]"));
    connect(pBtn,SIGNAL(clicked()),this,SLOT(slotBtn()));
    QHBoxLayout *pH1 = new QHBoxLayout;
    pH1->addWidget(pLabel1);
    pH1->addWidget(m_pComboBox1);
    pH1->addWidget(pLabel2);
    pH1->addWidget(m_pComboBox);
    pH1->addStretch();
    pH1->addWidget(pBtn);
    m_pTable = new QTableWidget;
    QVBoxLayout *pV = new QVBoxLayout(this);
    pV->addLayout(pH1);
    pV->addWidget(m_pTable);
    m_nDataColumn = SetCombox();
//    SetTable();
    RefreshTable();
}
int StatusEventListDlg::SetCombox()
{
    m_bCanShow = false;
    m_pComboBox->addItem(tr("[Start Time]"));
    m_BoxList.push_back(0);
    m_pComboBox->addItem(tr("[Trip Time (T0)]"));
    m_BoxList.push_back(0);
    m_pComboBox->addItem(tr("[Current T1 Cursor(Dynamic)]"));
    m_BoxList.push_back(0);
//    pBox->addItem(tr("[Current T1 Cursor(Static)]"));
//    m_BoxList.push_back(0);
    int maxCount = 0;
    for(int i = 0;i<m_pInfo->m_Data.ChannelD.size();i++)
    {
        if(m_pInfo->m_Data.ChannelD[i].m_bChange)
        {
            m_bCanShow = true;
            m_pComboBox->addItem(QString("%1:%2").arg(m_pInfo->m_Data.ChannelD[i].m_nDn).arg(m_pInfo->m_Data.ChannelD[i].m_strChnName));
            m_BoxList.push_back(m_pInfo->m_Data.ChannelD[i].m_nDn);
            if(maxCount < m_pInfo->m_Data.ChannelD[i].m_DChangeList.size()-1)
                maxCount = m_pInfo->m_Data.ChannelD[i].m_DChangeList.size()-1;
        }
    }
    return maxCount;
}

//void StatusEventListDlg::SetTable()
//{
//    if(!m_bCanShow)
//        return;
//    m_pTable->setColumnCount(m_nDataColumn+1);
//    QStringList headerDriveList;
//    headerDriveList<<tr("Channel");
//    for(int i = 0;i<m_nDataColumn;i++)
//    {
//        headerDriveList<< QString("%1%2").arg(tr("Shift ")).arg(i+1);
//    }
//    //<<tr("R-Part")<<tr("X-Part")<<tr("Vector");
//    m_pTable->setHorizontalHeaderLabels(headerDriveList);
//    m_pTable->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
//    m_pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
////    m_pTableL->setSelectionBehavior(QAbstractItemView::SelectRows);
//    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
//    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
//    m_pTable->setSelectionMode(QAbstractItemView::SingleSelection);
//    int totalRow = m_BoxList.size() - 3;
//    for(int i = 0;i<totalRow;i++)
//    {
//        m_pTable->insertRow(i);
//        QString strChn;
//        for(vector<ChnDataD>::iterator iter = m_pInfo->m_Data.ChannelD.begin();iter != m_pInfo->m_Data.ChannelD.end();++iter)
//        {
//            if(iter->m_nDn == m_BoxList[i+3])
//            {
//                strChn = QString("%1:%2").arg(iter->m_nDn).arg(iter->m_strChnName);
//                m_pTable->setItem(i,0,new QTableWidgetItem(strChn));
//                for(int j = 1;j< iter->m_DChangeList.size();j++)
//                {
//                    if(iter->m_DChangeList[j].val == 0)
//                        m_pTable->setItem(i,j,new QTableWidgetItem(QIcon(QPixmap(":res/Icon/Lower.ico")),""));
//                    else
//                        m_pTable->setItem(i,j,new QTableWidgetItem(QIcon(QPixmap(":res/Icon/Uper.ico")),""));
//                }
//            }
//        }
//    }
//}
void StatusEventListDlg::SetTable()
{
    int rowall = m_pTable->rowCount();
    for(int i = rowall-1;i>=0;i--)
    {
        m_pTable->removeRow(i);
    }
    if(!m_bCanShow)
        return;
    m_pTable->setColumnCount(m_nDataColumn+1);
    QStringList headerDriveList;
    headerDriveList<<tr("Channel");
    for(int i = 0;i<m_nDataColumn;i++)
    {
        headerDriveList<< QString("%1%2").arg(tr("Shift ")).arg(i+1);
    }
    //<<tr("R-Part")<<tr("X-Part")<<tr("Vector");
    m_pTable->setHorizontalHeaderLabels(headerDriveList);
    m_pTable->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
//    m_pTableL->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_pTable->setSelectionMode(QAbstractItemView::SingleSelection);
    int totalRow = m_BoxList.size() - 3;
    int T = 0;
    int boxIndex = m_pComboBox->currentIndex();
    if(boxIndex == 0)//Start
    {
        T = 0;
    }
    else if(boxIndex == 1)//T0
    {
        if(m_pInfo->m_nT0 >=0)
            T = m_pInfo->m_nT0;
        else
            T = 0;
    }
    else if(boxIndex == 2)
    {
        T = m_lT;
    }
    else
    {
        if(boxIndex <m_BoxList.size())
        {
            int index = m_BoxList[boxIndex];
            for(vector<ChnDataD>::iterator iter = m_pInfo->m_Data.ChannelD.begin();iter != m_pInfo->m_Data.ChannelD.end();++iter)
            {
                if(iter->m_nDn == index)
                    T = iter->m_DChangeList[1].index;
            }
        }
        else
            return;
    }
    int indexC = m_pComboBox1->currentIndex();
    for(int i = 0;i<totalRow;i++)
    {
        m_pTable->insertRow(i);
        QString strChn;
        for(vector<ChnDataD>::iterator iter = m_pInfo->m_Data.ChannelD.begin();iter != m_pInfo->m_Data.ChannelD.end();++iter)
        {
            if(iter->m_nDn == m_BoxList[i+3])
            {
                strChn = QString("%1:%2").arg(iter->m_nDn).arg(iter->m_strChnName);
                m_pTable->setItem(i,0,new QTableWidgetItem(strChn));

                for(int j = 1;j< iter->m_DChangeList.size();j++)
                {
                    QString str = GetTimeStrFromT(T,iter->m_DChangeList[j].index,indexC);
                    if(iter->m_DChangeList[j].val == 0)
                        m_pTable->setItem(i,j,new QTableWidgetItem(QIcon(QPixmap(":res/Icon/Lower.ico")),str));
                    else
                        m_pTable->setItem(i,j,new QTableWidgetItem(QIcon(QPixmap(":res/Icon/Uper.ico")),str));
                }
            }
        }
    }
}
QString StatusEventListDlg::GetTimeStrFromT(int T0,int Tc,int index)
{
    int tm0 = m_pInfo->m_pTm[T0];
    int tm1 = m_pInfo->m_pTm[Tc];
    int time = tm1 - tm0;
    QString str1;
    if(time<0)
        str1 = "-";
    int time2 = abs(time);
    if(index == 0)//ms.us
    {
        long int  ms = time2/1000;
        long int us = time2%1000;
        QString str = QString("  %1%2.%3ms  ").arg(str1).arg(ms).arg(us,3,10,QLatin1Char('0'));
//        qDebug()<<str;
        return str;
    }
    else
    {
        long int min = time2/60000000;
        long int ss = time2/1000000;
        long int us = time2%1000000;
        QString str = QString(" %1%2:%3.%4 ").arg(str1).arg(min).arg(ss,2,10,QLatin1Char('0')).arg(us,6,10,QLatin1Char('0'));
        return str;
    }
}
void StatusEventListDlg::RefreshTable()
{
    SetTable();
    return;
    if(!m_bCanShow)
        return;
    int T = 0;
    int boxIndex = m_pComboBox->currentIndex();
    if(boxIndex == 0)//Start
    {
        T = 0;
    }
    else if(boxIndex == 1)//T0
    {
        if(m_pInfo->m_nT0 >=0)
            T = m_pInfo->m_nT0;
        else
            T = 0;
    }
    else if(boxIndex == 2)
    {
        T = m_lT;
    }
    else
    {
        if(boxIndex <m_BoxList.size())
        {
            int index = m_BoxList[boxIndex];
            for(vector<ChnDataD>::iterator iter = m_pInfo->m_Data.ChannelD.begin();iter != m_pInfo->m_Data.ChannelD.end();++iter)
            {
                if(iter->m_nDn == index)
                    T = iter->m_DChangeList[1].index;
            }
        }
        else
            return;
    }

    int totalRow = m_BoxList.size() - 3;
    int indexC = m_pComboBox1->currentIndex();
//    qDebug()<<totalRow;
    for(int i = 0;i<totalRow;i++)
    {
        QString strChn;
        for(vector<ChnDataD>::iterator iter = m_pInfo->m_Data.ChannelD.begin();iter != m_pInfo->m_Data.ChannelD.end();++iter)
        {
            if(iter->m_nDn == m_BoxList[i+3])
            {
//                qDebug()<<i<<iter->m_DChangeList.size();
                for(int j = 1;j< iter->m_DChangeList.size();j++)
                {
                    QString str = GetTimeStrFromT(T,iter->m_DChangeList[j].index,indexC);
                    m_pTable->item(i,j)->setText(str);
                }
            }
        }
    }
    int a = 1;
    int b = 2;
    int c = 0;
    c = a+b;
    return;
}
void StatusEventListDlg::slotBoxTime(int)
{
    RefreshTable();
}
void StatusEventListDlg::slotBoxTsel(int)
{
    RefreshTable();
}

void StatusEventListDlg::slotBtn()
{
    QString csvStr;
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
    csvStr +=tr("Channel");
    for(int i = 0;i<m_nDataColumn;i++)
    {
        csvStr += ",";
        csvStr += QString("%1%2").arg(tr("Shift ")).arg(i+1);
    }
    csvStr += "\n";

    int T = 0;
    int boxIndex = m_pComboBox->currentIndex();
    if(boxIndex == 0)//Start
    {
        T = 0;
    }
    else if(boxIndex == 1)//T0
    {
        if(m_pInfo->m_nT0 >=0)
            T = m_pInfo->m_nT0;
        else
            T = 0;
    }
    else if(boxIndex == 2)
    {
        T = m_lT;
    }
    else
    {
        if(boxIndex <m_BoxList.size())
        {
            int index = m_BoxList[boxIndex];
            for(vector<ChnDataD>::iterator iter = m_pInfo->m_Data.ChannelD.begin();iter != m_pInfo->m_Data.ChannelD.end();++iter)
            {
                if(iter->m_nDn == index)
                    T = iter->m_DChangeList[1].index;
            }
        }
        else
            return;
    }
    int totalRow = m_BoxList.size() - 3;
    for(int i = 0;i<totalRow;i++)
    {
        for(vector<ChnDataD>::iterator iter = m_pInfo->m_Data.ChannelD.begin();iter != m_pInfo->m_Data.ChannelD.end();++iter)
        {
            if(iter->m_nDn == m_BoxList[i+3])
            {
                csvStr += QString("%1:%2").arg(iter->m_nDn).arg(iter->m_strChnName);
                for(int j = 1;j< iter->m_DChangeList.size();j++)
                {
                    QString str = GetTimeStrFromT(T,iter->m_DChangeList[j].index,m_pComboBox1->currentIndex());
                    csvStr += ",";
                    csvStr += str;
                }
                csvStr += "\n";
            }
        }
    }
    if(!csvStr.isEmpty())
        file.write(csvStr.toLocal8Bit());
    file.close();
}
void StatusEventListDlg::slotLT(int T)
{
    m_lT = T;
    if(m_pComboBox->currentIndex() == 2)
    {
        RefreshTable();
    }
}
