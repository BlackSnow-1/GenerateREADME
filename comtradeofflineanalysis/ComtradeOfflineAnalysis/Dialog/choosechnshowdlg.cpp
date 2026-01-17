#include "choosechnshowdlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include<QHeaderView>
ChooseChnShowDlg::ChooseChnShowDlg(ComtradeInfo *pInfo)
{
    m_strType[0]="A";
    m_strType[1]="D";
    m_strType[2]="A";
    m_PixMap[0].load(":res/Icon/A.ico");
    m_PixMap[1].load(":res/Icon/D.ico");
    m_PixMap[2].load(":res/Icon/A.ico");
    m_pInfo = pInfo;
    GetList();
    setWindowTitle(tr("Choose Show Channels"));
    m_pTableHide = new QTableWidget;
    m_pTableHide->setColumnCount(2);
    QStringList headerDriveListHide;
    headerDriveListHide<<tr("Hided Channels")<<tr("Type");
    m_pTableHide->setHorizontalHeaderLabels(headerDriveListHide);
    m_pTableHide->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableHide->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableHide->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTableHide->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pTableHide->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableHide->verticalHeader()->setHidden(true);
    connect(m_pTableHide,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotDbHideTable(int,int)));

    m_pTableShow = new QTableWidget;
    m_pTableShow->setColumnCount(2);
    QStringList headerDriveListShow;
    headerDriveListShow<<tr("Visibled Channels")<<tr("Type");
    m_pTableShow->setHorizontalHeaderLabels(headerDriveListShow);
    m_pTableShow->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableShow->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableShow->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTableShow->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pTableShow->verticalHeader()->setHidden(true);
    m_pTableShow->setSelectionBehavior(QAbstractItemView::SelectRows);
    connect(m_pTableShow,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotDbShowTable(int,int)));

    QPushButton *pBtnShowAll = new QPushButton(tr("Show All"));
    connect(pBtnShowAll,SIGNAL(clicked()),this,SLOT(slotBtnShowAll()));
    QPushButton *pBtnHideAll = new QPushButton(tr("Hide All"));
    connect(pBtnHideAll,SIGNAL(clicked()),this,SLOT(slotBtnHideAll()));
    QPushButton *pBtnOK = new QPushButton(tr("OK"));
    connect(pBtnOK,SIGNAL(clicked()),this,SLOT(slotBtnOK()));
    QPushButton *pBtnCancel = new QPushButton(tr("Cancel"));
    connect(pBtnCancel,SIGNAL(clicked()),this,SLOT(slotBtnCancel()));


//    void ChooseChnShowDlg::slotBtnShowAll()
//    {
//        for(int i = 0;i<m_ChnInfoList.size();i++)
//        {
//            m_ChnInfoList[i].m_isShow = true;
//        }
//        SetTableHide();
//        SetTableShow();
//    }
//    void ChooseChnShowDlg::slotBtnHideAll()
    QHBoxLayout *pH = new QHBoxLayout;
    pH->addWidget(m_pTableHide);
    pH->addWidget(m_pTableShow);
    QHBoxLayout *pH2 = new QHBoxLayout;
    pH2->addStretch();
    pH2->addWidget(pBtnShowAll);
    pH2->addWidget(pBtnHideAll);
    pH2->addWidget(pBtnOK);
    pH2->addWidget(pBtnCancel);
    QVBoxLayout *pMain = new QVBoxLayout(this);
    pMain->addLayout(pH);
    pMain->addLayout(pH2);
    SetTableHide();
    SetTableShow();
}
void ChooseChnShowDlg::GetList()
{
//    m_ChnInfoList
    for(int i = 0;i<m_pInfo->m_Data.ChannelA.size();i++)
    {
        m_ChnInfoList.push_back(
                                 ChnUnit(
                                          m_pInfo->m_Data.ChannelA[i].m_nAn,
                                          0,
                                          m_pInfo->m_Data.ChannelA[i].m_strChnName,
                                          m_pInfo->GetLineShow(m_pInfo->m_Data.ChannelA[i].m_nAn,0)
                                        )
                              );
    }
    for(int i =0;i<m_pInfo->m_Data.ChannelD.size();i++)
    {
        m_ChnInfoList.push_back(
                                 ChnUnit(
                                          m_pInfo->m_Data.ChannelD[i].m_nDn,
                                          1,
                                          m_pInfo->m_Data.ChannelD[i].m_strChnName,
                                          m_pInfo->GetLineShow(m_pInfo->m_Data.ChannelD[i].m_nDn,1)
                                        )
                              );
    }
    for(int i = 0;i<m_pInfo->m_addList.size();i++)
    {
        m_ChnInfoList.push_back(
                                 ChnUnit(
                                          m_pInfo->m_addList[i].m_nAn,
                                          2,
                                          m_pInfo->m_addList[i].m_strChnName,
                                          m_pInfo->GetLineShow(m_pInfo->m_addList[i].m_nAn,2)
                                        )
                              );
    }
}
void ChooseChnShowDlg::SetList()
{
    for(int i = 0;i<m_ChnInfoList.size();i++)
    {
        m_pInfo->SetLineShow(m_ChnInfoList[i].m_Chn,m_ChnInfoList[i].m_AorD,m_ChnInfoList[i].m_isShow);
    }
    m_pInfo->SetPos();
}
void ChooseChnShowDlg::SetTableHide()
{
    int maxrow = m_pTableHide->rowCount();
    for(int i = maxrow-1;i>=0;i--)
    {
        m_pTableHide->removeRow(i);
    }
    int index = 0;

    for(int i = 0;i<m_ChnInfoList.size();i++)
    {
        if(m_ChnInfoList[i].m_isShow == false)
        {
            m_pTableHide->insertRow(index);
            m_pTableHide->setItem(index,0,new QTableWidgetItem(QString("%1:%2").arg(m_ChnInfoList[i].m_Chn).arg(m_ChnInfoList[i].m_strChn)));
            m_pTableHide->setItem(index,1,new QTableWidgetItem(QIcon(m_PixMap[m_ChnInfoList[i].m_AorD]),m_strType[m_ChnInfoList[i].m_AorD]));
            m_pTableHide->item(index,1)->setTextAlignment(Qt::AlignCenter);
            index++;
        }
    }
}
void ChooseChnShowDlg::SetTableShow()
{
    int maxrow = m_pTableShow->rowCount();
    for(int i = maxrow-1;i>=0;i--)
    {
        m_pTableShow->removeRow(i);
    }
    int index = 0;
    for(int i = 0;i<m_ChnInfoList.size();i++)
    {
        if(m_ChnInfoList[i].m_isShow == true)
        {
            m_pTableShow->insertRow(index);
            m_pTableShow->setItem(index,0,new QTableWidgetItem(QString("%1:%2").arg(m_ChnInfoList[i].m_Chn).arg(m_ChnInfoList[i].m_strChn)));
            m_pTableShow->setItem(index,1,new QTableWidgetItem(QIcon(m_PixMap[m_ChnInfoList[i].m_AorD]),m_strType[m_ChnInfoList[i].m_AorD]));
            m_pTableShow->item(index,1)->setTextAlignment(Qt::AlignCenter);
            index++;
        }
    }
}
void ChooseChnShowDlg::slotDbHideTable(int row,int column)
{
    QString str = m_pTableHide->item(row,0)->text();
    QString str1 = m_pTableHide->item(row,1)->text();
    QStringList strList = str.split(":");
    int chn = strList[0].toInt();
    if(str1.compare("D")==0)
    {
        for(int i = 0;i<m_ChnInfoList.size();i++)
        {
            if(m_ChnInfoList[i].m_Chn == chn && m_ChnInfoList[i].m_AorD == 1)
            {
                m_ChnInfoList[i].m_isShow = true;
            }
        }
    }
    else
    {
        for(int i = 0;i<m_ChnInfoList.size();i++)
        {
            if(m_ChnInfoList[i].m_Chn == chn && (m_ChnInfoList[i].m_AorD == 0||m_ChnInfoList[i].m_AorD == 2))
            {
                if(m_ChnInfoList[i].m_AorD != 1)
                {
                    m_ChnInfoList[i].m_isShow = true;
                }
            }
        }
    }
    SetTableHide();
    SetTableShow();
//    strList
}
void ChooseChnShowDlg::slotDbShowTable(int row,int column)
{
    QString str = m_pTableShow->item(row,0)->text();
    QString str1 = m_pTableShow->item(row,1)->text();
    QStringList strList = str.split(":");
    int chn = strList[0].toInt();
    int aord = 0;
    if(str1.compare("D")==0)
    {
        for(int i = 0;i<m_ChnInfoList.size();i++)
        {
            if(m_ChnInfoList[i].m_Chn == chn && m_ChnInfoList[i].m_AorD == 1)
            {
                m_ChnInfoList[i].m_isShow = false;
            }
        }
    }
    else
    {
        for(int i = 0;i<m_ChnInfoList.size();i++)
        {
            if(m_ChnInfoList[i].m_Chn == chn && (m_ChnInfoList[i].m_AorD == 0||m_ChnInfoList[i].m_AorD == 2))
            {
                if(m_ChnInfoList[i].m_AorD != 1)
                {
                    m_ChnInfoList[i].m_isShow = false;
                }
            }
        }
    }
    SetTableHide();
    SetTableShow();
}
void ChooseChnShowDlg::slotBtnShowAll()
{
    for(int i = 0;i<m_ChnInfoList.size();i++)
    {
        m_ChnInfoList[i].m_isShow = true;
    }
    SetTableHide();
    SetTableShow();
}
void ChooseChnShowDlg::slotBtnHideAll()
{
    for(int i = 0;i<m_ChnInfoList.size();i++)
    {
        m_ChnInfoList[i].m_isShow = false;
    }
    SetTableHide();
    SetTableShow();
}
void ChooseChnShowDlg::slotBtnOK()
{
    SetList();
    done(QDialog::Accepted);
}
void ChooseChnShowDlg::slotBtnCancel()
{
    done(QDialog::Rejected);
}
