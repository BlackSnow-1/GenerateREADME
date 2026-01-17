#include "labelinfodlg.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QPixmap>
#include <QMessageBox>
#include "Dialog/setlabeldlg.h"
LabelInfoDlg::LabelInfoDlg(ComtradeInfo *pInfo,QWidget *parent)
    : QWidget{parent}
{
    m_pInfo = pInfo;
    m_T = 0;
    m_pTable = new QTableWidget;
    m_pTable->setColumnCount(6);
    QStringList headerDriveList;
    headerDriveList<<""<<tr("Channel")<<tr("Label Info")<<tr("Gather Point")<<tr("Position X")<<tr("Position Y");
    m_pTable->setHorizontalHeaderLabels(headerDriveList);
    m_pTable->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_pTable->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(m_pTable,SIGNAL(cellClicked(int, int)),this,SLOT(slotTableClicked(int,int)));
    connect(m_pTable,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotTableDoubleClicked(int,int)));
    QPushButton *pBtnAdd =new QPushButton(QIcon(QPixmap(":res/Icon/LabelAdd.ico")),tr("Add a Mark at T1 Cursor"));
    pBtnAdd->setFixedSize(QSize(180,30));
    connect(pBtnAdd,SIGNAL(clicked()),this,SLOT(slotBtnAdd()));
    QPushButton *pBtnAdd2 =new QPushButton(QIcon(QPixmap(":res/Icon/LabelAdd.ico")),tr("Add a Mark at T2 Cursor"));
    pBtnAdd->setFixedSize(QSize(180,30));
    connect(pBtnAdd2,SIGNAL(clicked()),this,SLOT(slotBtnAdd2()));
    QPushButton *pBtnModify =new QPushButton(QIcon(QPixmap(":res/Icon/LabelModify.ico")),tr("Modify The Mark Choosed"));
    pBtnModify->setFixedSize(QSize(180,30));
    connect(pBtnModify,SIGNAL(clicked()),this,SLOT(slotBtnModify()));
    QPushButton *pBtnDel =new QPushButton(QIcon(QPixmap(":res/Icon/LabelDel.ico")),tr("Delete The Mark Choosed"));
    pBtnDel->setFixedSize(QSize(180,30));
    connect(pBtnDel,SIGNAL(clicked()),this,SLOT(slotBtnDel()));
    QVBoxLayout *pV = new QVBoxLayout;
    pV->addWidget(pBtnAdd);
    pV->addWidget(pBtnAdd2);
    pV->addWidget(pBtnModify);
    pV->addWidget(pBtnDel);
    pV->addStretch();

    QHBoxLayout *pH = new QHBoxLayout(this);
    pH->addWidget(m_pTable);
    pH->addLayout(pV);
    SetTable();
}

void LabelInfoDlg::SetTable()
{
    int maxcount = m_pTable->rowCount();
    for(int i = maxcount-1;i>=0;i--)
    {
        m_pTable->removeRow(i);
    }
    QIcon A(QPixmap(":res/Icon/A.ico"));
    QIcon D(QPixmap(":res/Icon/D.ico"));
    for(int i = 0;i<m_pInfo->m_LabelInfoList.size();i++)
    {
        m_pTable->insertRow(i);
        QCheckBox *p = new QCheckBox;
        p->setObjectName(QString("%1").arg(i));
        if(m_pInfo->m_LabelInfoList[i].m_isShow)
            p->setCheckState(Qt::Checked);
        else
            p->setCheckState(Qt::Unchecked);
        connect(p,SIGNAL(stateChanged(int)),this,SLOT(slotChk(int)));
        m_pTable->setCellWidget(i,0,p);
        QString str;
        if(m_pInfo->m_LabelInfoList[i].m_AorD == 0)
        {
            vector<ChnDataA>::iterator iter = m_pInfo->m_Data.GetChnA(m_pInfo->m_LabelInfoList[i].m_Chn);
            m_pTable->setItem(i,1,new QTableWidgetItem(A,QString("%1:%2").arg(iter->m_nAn).arg(iter->m_strChnName)));
        }
        else if(m_pInfo->m_LabelInfoList[i].m_AorD == 1)
        {
            vector<ChnDataD>::iterator iter = m_pInfo->m_Data.GetChnD(m_pInfo->m_LabelInfoList[i].m_Chn);
            m_pTable->setItem(i,1,new QTableWidgetItem(D,QString("%1:%2").arg(iter->m_nDn).arg(iter->m_strChnName)));
        }
        else if(m_pInfo->m_LabelInfoList[i].m_AorD == 2)
        {
            vector<ChnDataA>::iterator iter = m_pInfo->GetAddList(m_pInfo->m_LabelInfoList[i].m_Chn);
            m_pTable->setItem(i,1,new QTableWidgetItem(A,QString("%1:%2").arg(iter->m_nAn).arg(iter->m_strChnName)));
        }
        m_pTable->setItem(i,2, new QTableWidgetItem(m_pInfo->m_LabelInfoList[i].m_strInfo));
        m_pTable->setItem(i,3, new QTableWidgetItem(QString("%1").arg(m_pInfo->m_LabelInfoList[i].m_T)));
        m_pTable->item(i,3)->setTextAlignment(Qt::AlignCenter);
        m_pTable->setItem(i,4, new QTableWidgetItem(QString("%1").arg(m_pInfo->m_LabelInfoList[i].m_xAdd)));
        m_pTable->item(i,4)->setTextAlignment(Qt::AlignCenter);
        m_pTable->setItem(i,5, new QTableWidgetItem(QString("%1").arg(m_pInfo->m_LabelInfoList[i].m_yAdd)));
        m_pTable->item(i,5)->setTextAlignment(Qt::AlignCenter);
    }
}
void LabelInfoDlg::slotBtnAdd()
{
//ComtradeInfo *pInfo,const LabelInfo &labelInfo)
    LabelInfo tmp;
    tmp.m_T = m_T;
    SetLabelDlg dlg(m_pInfo,tmp);
    if(dlg.exec() == QDialog::Accepted)
    {
        m_pInfo->m_LabelInfoList.push_back(dlg.m_rtlabelInfo);
        SetTable();
        emit updateWave();
    }
}
void LabelInfoDlg::slotBtnAdd2()
{
//ComtradeInfo *pInfo,const LabelInfo &labelInfo)
    LabelInfo tmp;
    tmp.m_T = m_rT;
    SetLabelDlg dlg(m_pInfo,tmp);
    if(dlg.exec() == QDialog::Accepted)
    {
        m_pInfo->m_LabelInfoList.push_back(dlg.m_rtlabelInfo);
        SetTable();
        emit updateWave();
    }
}
void LabelInfoDlg::slotChk(int state)
{
    QObject* pSender = sender();
    if (pSender == nullptr)
        return;
    int index = pSender->objectName().toInt();
    if(state == Qt::Unchecked)
        m_pInfo->m_LabelInfoList[index].m_isShow = false;
    else
        m_pInfo->m_LabelInfoList[index].m_isShow = true;
    emit updateWave();
}
void LabelInfoDlg::slotBtnModify()
{
   if(m_pTable->currentItem() == nullptr)
   {
       QMessageBox::warning(this,tr("Modify Mark"),tr("Please select a Mark!"));
       return;
   }
   int index = m_pTable->currentRow();
   SetLabelDlg dlg(m_pInfo,m_pInfo->m_LabelInfoList[index]);
   if(dlg.exec() == QDialog::Accepted)
   {
       m_pInfo->m_LabelInfoList[index] = dlg.m_rtlabelInfo;
       SetTable();
       emit updateWave();
   }
}
void LabelInfoDlg::slotBtnDel()
{
    if(m_pTable->currentItem() == nullptr)
    {
        QMessageBox::warning(this,tr("Delete Mark"),tr("Please select a Mark!"));
        return;
    }
    int index = m_pTable->currentRow();
    if(Messagebox(tr("Delete Mark"),tr("Delete Select Mark?")))
    {
        m_pInfo->m_LabelInfoList.removeAt(index);
        SetTable();
        emit updateWave();
    }
}

void LabelInfoDlg::slotTableClicked(int row,int column)
{

}
void LabelInfoDlg::slotTableDoubleClicked(int row,int column)
{

}
void LabelInfoDlg::slotlT(int T)
{
    m_T = T;
}
void LabelInfoDlg::slotrT(int T)
{
    m_rT = T;
}
