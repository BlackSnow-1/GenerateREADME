#include "vectorselchndlg.h"
#include<QHeaderView>
#include<QTableWidgetItem>
#include<QListWidgetItem>
#include<QHBoxLayout>
#include<QVBoxLayout>
VectorSelChnDlg::VectorSelChnDlg(ComtradeInfo *pInfo,const QStringList& list)
{
    setWindowTitle(tr("Select Vector Channel"));
    m_pInfo = pInfo;
    m_selList = list;
    m_pL = new QTableWidget;
    m_pL->setColumnCount(1);
    connect(m_pL,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotTableDoubleClickedL(int,int)));
    QStringList headerDriveList;
    headerDriveList<<tr("Channels to Choose");
    m_pL->setHorizontalHeaderLabels(headerDriveList);
    m_pL->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pL->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pL->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pL->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pL->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
//    m_pL->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_pL->verticalHeader()->setHidden(true);
//    m_pL->

    m_pR = new QTableWidget;
    m_pR->setColumnCount(1);
    connect(m_pR,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotTableDoubleClickedR(int,int)));
    QStringList headerDriveList1;
    headerDriveList1<<tr("Choosed Channels (Max 8)");
    m_pR->setHorizontalHeaderLabels(headerDriveList1);
    m_pR->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pR->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pR->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pR->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pR->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
//    m_pR->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_pR->verticalHeader()->setHidden(true);
    QHBoxLayout *pTop = new QHBoxLayout;
    pTop->addWidget(m_pL);
    pTop->addWidget(m_pR);
    QStringList lst1;
    lst1<<tr("Re-choose All")<<tr("Move Top")<<tr("OK")<<tr("Cancel");
    QHBoxLayout *pBot = new QHBoxLayout;
    pBot->addStretch();
    for(int i = 0;i<4;i++)
    {
        m_pBtn[i] = new QPushButton(lst1[i]);
        pBot->addWidget(m_pBtn[i]);
    }
    connect(m_pBtn[0],SIGNAL(clicked()),this,SLOT(slotReChooseAllBtn()));
    connect(m_pBtn[1],SIGNAL(clicked()),this,SLOT(slotMoveUp()));
    connect(m_pBtn[2],SIGNAL(clicked()),this,SLOT(slotOK()));
    connect(m_pBtn[3],SIGNAL(clicked()),this,SLOT(slotCancel()));
    QVBoxLayout *pMain = new QVBoxLayout(this);
    pMain->addLayout(pTop);
    pMain->addLayout(pBot);
    SetTableL();
    SetTableR();
}
void VectorSelChnDlg::SetTableL()
{
    int n = m_pL->rowCount();
    for(int i = n-1;i>=0;i--)
    {
        m_pL->removeRow(i);
    }
    int index = 0;
    for(vector<ChnDataA>::iterator iter = m_pInfo->m_Data.ChannelA.begin();
                                   iter!= m_pInfo->m_Data.ChannelA.end();
                                   ++iter)
    {
        QString str = QString("%1:%2").arg(iter->m_nAn).arg(iter->m_strChnName);
        bool b = false;
        for(int i = 0;i<m_selList.size();i++)
        {
            if(str.compare(m_selList[i],Qt::CaseInsensitive) == 0 )
            {
                b = true;
                break;
            }
        }
        if(!b)
        {
            m_pL->insertRow(index);
            m_pL->setItem(index,0,new QTableWidgetItem(str));
            index++;
        }
//        m_pL->addItem(m_selList);
    }
}
void VectorSelChnDlg::SetTableR()
{
    int n = m_pR->rowCount();
    for(int i = n-1;i>=0;i--)
    {
        m_pR->removeRow(i);
    }
    for(int i = 0;i<m_selList.size();i++)
    {
        m_pR->insertRow(i);
        m_pR->setItem(i,0,new QTableWidgetItem(m_selList[i]));
    }
}
void VectorSelChnDlg::slotTableDoubleClickedL(int row,int column)
{
    QString str = m_pL->item(row,column)->text();
    bool b = false;
    for(int i = 0;i<m_selList.size();i++)
    {
        if(str.compare(m_selList[i],Qt::CaseInsensitive) == 0 )
        {
            b = true;
            break;
        }
    }
    if(!b)
    {
        if(m_selList.size()<8)
        {
            m_selList.push_back(str);
            SetTableL();
            SetTableR();
        }
    }

}
void VectorSelChnDlg::slotTableDoubleClickedR(int row,int column)
{
     QString str = m_pR->item(row,column)->text();
     for(int i = 0;i<m_selList.size();i++)
     {
         if(str.compare(m_selList[i],Qt::CaseInsensitive) == 0 )
         {
             m_selList.removeAt(i);
             SetTableL();
             SetTableR();
             break;
         }
     }
}
void VectorSelChnDlg::slotReChooseAllBtn()
{
    m_selList.clear();
    SetTableL();
    SetTableR();
}
void VectorSelChnDlg::slotMoveUp()
{
    if(!m_pR->currentItem())
        return;
    int row = m_pR->currentRow();
    if(row <=0)
        return;
    swap(m_selList[row],m_selList[row-1]);
    SetTableL();
    SetTableR();
    m_pR->selectRow(row-1);
}
void VectorSelChnDlg::slotOK()
{
    done(QDialog::Accepted);
}
void VectorSelChnDlg::slotCancel()
{
    done(QDialog::Rejected);
}
