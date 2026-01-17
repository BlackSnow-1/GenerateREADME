#include "useralgorithmdlg.h"
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabBar>
#include <QGroupBox>
#include <QHeaderView>
#include <QTextCharFormat>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextCodec>
#include <QDebug>
#define LEFT_W      320
#define RIGHT_W     320
#define FUN_W       150
/////////////////////////////////////////////////////////////////////////////////////
//template <typename T>
//T multiply(T p)
//{
//    return T (p*2);
//}

int CheckPara(QString &in,QString &strErrInfo)
{
    QString strIndex("\"");
    if(in.isEmpty())
    {
        strErrInfo = QObject::tr("Input Nothing");
        return 1;
    }
    int nCount= in.count("=",Qt::CaseInsensitive);
    if(nCount != 1)
    {
        strErrInfo = QObject::tr("Input is not an equation.");
        return 2;
    }
    QStringList strInList = in.split("=",QString::KeepEmptyParts);
    if(strInList.size() != 2)
    {
        strErrInfo = QObject::tr("Input is not an equation,too many \"=\".");
        return 3;
    }
    nCount = strInList[0].count("\"");
    if(nCount != 2)
    {
        strErrInfo = QObject::tr("Input a bad channel name.");
        return 4;
    }
    int nst = 0;
    int nend = 0;
    nst = strInList[0].indexOf(strIndex);
    nend = strInList[0].indexOf(strIndex,nst+1);
    if(nst == -1 || nend == -1 || nend - nst-1 == 0)
    {
         strErrInfo = QObject::tr("Input a bad channel name.");
         return 5;
    }
    int n1 = strInList[1].count("\"",Qt::CaseInsensitive);
    if(n1%2 != 0)
    {
        strErrInfo = QObject::tr("Syntax Error");
        return 6;
    }
    for(int i = 0;i< n1/2;i++)
    {
         nst = strInList[1].indexOf(strIndex,nst);
         nend = strInList[1].indexOf(strIndex,nst+1);
         if(nst == -1||nend == -1 || nend-nst-1 == 0)
         {
             strErrInfo = QObject::tr("Syntax Error");
             return 6;
         }
         QString strTmp = strInList[1].mid(nst,nend-nst+1);
         strTmp.remove(QRegExp("\""));
         QStringList listTmp = strTmp.split(":",QString::KeepEmptyParts);
         if(listTmp.size() != 2)
         {
             strErrInfo = QObject::tr("Syntax Error");
             return 6;
         }
         if(listTmp[0].toInt()<=0)
         {
             strErrInfo = QObject::tr("Syntax Error");
             return 6;
         }
    }
    return 0;
}
int GetPar(QString &in,int nPoint,QList<Para> &ParaList,QString& strChn,QString &out)
{
    QString strIndex("\"");
    int nCount= in.count("=",Qt::CaseInsensitive);
    QStringList strInList = in.split("=",QString::KeepEmptyParts);
    //模拟通道的名字
    nCount = strInList[0].count("\"");
    int nst = 0;
    int nend = 0;
    nst = strInList[0].indexOf(strIndex);
    nend = strInList[0].indexOf(strIndex,nst+1);
    strChn = strInList[0].mid(nst+1,nend-nst-1);
//    qDebug()<< strChn;
// 解析算式
    int n1 = strInList[1].count("\"",Qt::CaseInsensitive);
    nst = 0;
    nend = 0;
    int index = 0;
    for(int i = 0;i< n1/2;i++)
    {
         nst = strInList[1].indexOf(strIndex,nst);
         nend = strInList[1].indexOf(strIndex,nst+1);
         Para tmp;
         QString strTmp = tmp.str = strInList[1].mid(nst,nend-nst+1);
//         qDebug()<<tmp.str;

         tmp.paraID = QString("para%1").arg(i+1);
         tmp.paraID1 = QString("para%1[i]").arg(i+1);
         strTmp.remove(QRegExp("\""));
         QStringList listTmp = strTmp.split(":",QString::KeepEmptyParts);
         tmp.chn = listTmp[0].toInt();
         nst = nend+1;
         ParaList.push_back(tmp);
    }
    for(int i = 0;i<ParaList.size();i++)
    {
        strInList[1].replace(QRegExp(ParaList[i].str),ParaList[i].paraID1);
    }
    QString strFor = QString("for(var i := 0;i<%1;i+=1){result1[i] := ").arg(nPoint);
    out = strFor + strInList[1].toLower() +";};";
    qDebug()<<out;
    return ParaList.size();
}
template <typename T>
void AddFun(exprtk::symbol_table<T> &table)
{
    table.add_constants();
    table.add_constant("sqrt3",1.732051);
//    table.add_function("complex_r",complex_r);
}
//template<typename T>
int CreateWave(QString &in,ComtradeInfo *pInfo,QString &strErrInfo)
{
    int rtVal = CheckPara(in,strErrInfo);
    if(rtVal != 0)
    {
        return rtVal;
    }
    QList<Para> ParaList;
    QString strChn;
    QString strOut;
    int n = GetPar(in,pInfo->m_Data.m_nTotalSection,ParaList,strChn,strOut);
    if(n == 0)
    {
        strErrInfo = QObject::tr("Syntax error");
        return 7;
    }
    vector<ChnDataA>::iterator iter;
    bool isNew=true;
    if(pInfo->m_addList.size()==0)
    {
        ChnDataA tmp;
        pInfo->m_addList.push_back(tmp);
        iter = pInfo->m_addList.end()-1;
        iter->m_nAn = GetNextID(pInfo);
        iter->m_strChnName = strChn;
        iter->m_pFData = (double*) calloc(pInfo->m_Data.m_nTotalSection,sizeof(double));
        bool bfind = false;
        for(vector<ChnDataA>::iterator iter1 = pInfo->m_Data.ChannelA.begin();iter1 != pInfo->m_Data.ChannelA.end();++iter1)
        {
            if(iter1->m_nAn == ParaList[0].chn)
            {
                bfind = true;
                iter->m_strUu = iter1->m_strUu;
                iter->m_fA = iter1->m_fA;
                iter->m_fB = iter1->m_fB;
                iter->m_nSkew = iter1->m_nSkew;
                iter->m_nMin = iter1->m_nMin;
                iter->m_nMax = iter1->m_nMax;
                iter->m_fPrimary = iter1->m_fPrimary;
                iter->m_fSecondary = iter1->m_fSecondary;
                iter->m_nPS = iter1->m_nPS;
                iter->m_datNum = iter1->m_datNum;
                iter->m_datTime = iter1->m_datTime;
            }
        }
        if(!bfind)
        {
            for(vector<ChnDataA>::iterator iter1 = pInfo->m_addList.begin();iter1 != pInfo->m_addList.end();++iter1)
            {
                if(iter1->m_nAn == ParaList[0].chn)
                {
                    bfind = true;
                    iter->m_strUu = iter1->m_strUu;
                    iter->m_fA = iter1->m_fA;
                    iter->m_fB = iter1->m_fB;
                    iter->m_nSkew = iter1->m_nSkew;
                    iter->m_nMin = iter1->m_nMin;
                    iter->m_nMax = iter1->m_nMax;
                    iter->m_fPrimary = iter1->m_fPrimary;
                    iter->m_fSecondary = iter1->m_fSecondary;
                    iter->m_nPS = iter1->m_nPS;
                    iter->m_datNum = iter1->m_datNum;
                    iter->m_datTime = iter1->m_datTime;
                }
            }
        }
    }
    else
    {
        for(iter = pInfo->m_addList.begin();iter != pInfo->m_addList.end();++iter)
        {
            if(iter->m_strChnName.compare(strChn,Qt::CaseInsensitive) == 0)
            {
                isNew =false;
                break;
            }
        }
        if(isNew)
        {
            ChnDataA tmp;
            pInfo->m_addList.push_back(tmp);
            iter = pInfo->m_addList.end()-1;
            iter->m_nAn = GetNextID(pInfo);;
            iter->m_strChnName = strChn;
            iter->m_pFData = (double*) calloc(pInfo->m_Data.m_nTotalSection,sizeof(double));
        }
        memset(iter->m_pFData,0,sizeof(double)*pInfo->m_Data.m_nTotalSection);
        bool bfind = false;
        for(vector<ChnDataA>::iterator iter1 = pInfo->m_Data.ChannelA.begin();iter1 != pInfo->m_Data.ChannelA.end();++iter1)
        {
            if(iter1->m_nAn == ParaList[0].chn)
            {
                bfind = true;
                iter->m_strUu = iter1->m_strUu;
                iter->m_fA = iter1->m_fA;
                iter->m_fB = iter1->m_fB;
                iter->m_nSkew = iter1->m_nSkew;
                iter->m_nMin = iter1->m_nMin;
                iter->m_nMax = iter1->m_nMax;
                iter->m_fPrimary = iter1->m_fPrimary;
                iter->m_fSecondary = iter1->m_fSecondary;
                iter->m_nPS = iter1->m_nPS;
                iter->m_datNum = iter1->m_datNum;
                iter->m_datTime = iter->m_datTime;
            }
        }
        if(!bfind)
        {
            for(vector<ChnDataA>::iterator iter1 = pInfo->m_addList.begin();iter1 != pInfo->m_addList.end();++iter1)
            {
                if(iter1->m_nAn == ParaList[0].chn)
                {
                    bfind = true;
                    iter->m_strUu = iter1->m_strUu;
                    iter->m_fA = iter1->m_fA;
                    iter->m_fB = iter1->m_fB;
                    iter->m_nSkew = iter1->m_nSkew;
                    iter->m_nMin = iter1->m_nMin;
                    iter->m_nMax = iter1->m_nMax;
                    iter->m_fPrimary = iter1->m_fPrimary;
                    iter->m_fSecondary = iter1->m_fSecondary;
                    iter->m_nPS = iter1->m_nPS;
                    iter->m_datNum = iter1->m_datNum;
                    iter->m_datTime = iter->m_datTime;
//                        iter->m_max = iter1->m_max;
                }
            }
        }

    }

    double **p = (double**)calloc(ParaList.size(),sizeof(double*));
    memset(p,0,sizeof(double*)*ParaList.size());
    for(int i = 0;i<ParaList.size();i++)
    {
        bool find = false;
        for(int j = 0;j< pInfo->m_Data.ChannelA.size();j++)
        {
            if(pInfo->m_Data.ChannelA[j].m_nAn == ParaList[i].chn)
            {
                find = true;
                p[i] = pInfo->m_Data.ChannelA[j].m_pFData;
                //qDebug()<<p[i][0];
                break;
            }
        }
        if(!find)
        {
            for(int j = 0;j<pInfo->m_addList.size();j++)
            {
                if(pInfo->m_addList[j].m_nAn == ParaList[i].chn)
                {
                    p[i] = pInfo->m_addList[j].m_pFData;
                }
            }
        }
    }

    const std::string expression_string = strOut.toStdString();
//    qDebug()<<expression_string.c_str();
    exprtk::symbol_table<double> symbol_table;
//    AddFun<d>(symbol_table);
    symbol_table.add_vector("result1",iter->m_pFData,pInfo->m_Data.m_nTotalSection);



    for(int i = 0;i<ParaList.size();i++)
    {
//        qDebug()<<ParaList[i].paraID;
        symbol_table.add_vector(ParaList[i].paraID.toStdString(),p[i],pInfo->m_Data.m_nTotalSection);
    }
//    symbol_table.add_function("multiply",multiply);
    exprtk::expression<double> expression;
    expression.register_symbol_table(symbol_table);
    exprtk::parser<double> parser;
    bool b = parser.compile(expression_string,expression);
    if(!b)
    {
        strErrInfo = QObject::tr("Syntax error");
        return 7;
    }

//    qDebug()<< b;
    double rt = expression.value();
//    qDebug()<<iter->m_pFData[0];
    iter->m_valMax = -10000;
    iter->m_valMin = 10000;
    iter->m_max = -100000;
    for(int j = 0;j<pInfo->m_Data.m_nTotalSection;j++)
    {
        if(iter->m_max < fabs(iter->m_pFData[j]))
        {
            iter->m_max = fabs(iter->m_pFData[j]);
        }
        if(iter->m_valMax < iter->m_pFData[j])
            iter->m_valMax = iter->m_pFData[j];
        if(iter->m_valMin > iter->m_pFData[j])
            iter->m_valMin = iter->m_pFData[j];
    }
    qDebug()<<iter->m_max;
    if(isNew)
    {
        pInfo->AddWaveInfo(*iter);
        pInfo->InitWaveDrawInfoOrigin();
        int chn = (pInfo->m_WaveList.end()-1)->m_Chn;
        int aord = (pInfo->m_WaveList.end()-1)->m_AorD;
        pInfo->InsertLineShow(pInfo->m_WaveDrawList.size(),chn,aord);

    }
    else
    {
        pInfo->SetStep(iter->m_nAn,2);
    }
    pInfo->SetPos();
    if(p)
    {
        free(p);
        p = nullptr;
    }
    strErrInfo = QObject::tr("Run successed");
    return 0;
}

/////////////////////////////////////////////////////////////////////////////////////
UserAlgorithmDlg::UserAlgorithmDlg(ComtradeInfo *pInfo,QWidget *parent)
    : QWidget{parent}
{
    m_pInfo = pInfo;
//左侧通道与常量
    m_pTableChn = new QTableWidget;
    m_pTableChn->setColumnCount(1);
    m_pTableChn->verticalHeader()->setHidden(true);
    connect(m_pTableChn,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotChnTableDoubleClicked(int,int)));
    m_pTableConst = new QTableWidget;
    m_pTableConst->setFixedHeight(150);
    connect(m_pTableConst,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotConstTableDoubleClicked(int,int)));
    QVBoxLayout *pL = new QVBoxLayout;
    pL->addWidget(m_pTableChn);
    pL->addWidget(m_pTableConst);
    QGroupBox *pBox1 = new QGroupBox(tr("Channels and Const"));
    pBox1->setFixedWidth(LEFT_W);
    pBox1->setLayout(pL);
//中间输入与输出
    QLabel *pLabel1 = new QLabel(tr("Input:"));
    m_pTEdtInput = new QTextEdit;
    QLabel *pLabel2 = new QLabel(tr("Output:"));
    m_pLstOutput = new QListWidget;
    m_pLstOutput->setFixedHeight(150);
    QString  strg[6] = {"=","+","-",tr("*"),tr("/"),"x^y"};
    for(int i = 0;i<6;i++)
    {
        m_pBtn[i] = new QPushButton(strg[i]);
        m_pBtn[i]->setFixedWidth(30);
    }
    m_pBtnChk = new QPushButton(tr("Check Synax"));
    m_pBtnRun = new QPushButton(tr("Run"));
    m_pBtnSav = new QPushButton(tr("Save"));
    m_pBtnLoad = new QPushButton(tr("Load"));

    connect(m_pBtn[0],SIGNAL(clicked()),this,SLOT(slotBtnEqual()));
    connect(m_pBtn[1],SIGNAL(clicked()),this,SLOT(slotBtnPlus()));
    connect(m_pBtn[2],SIGNAL(clicked()),this,SLOT(slotBtnSubtract()));
    connect(m_pBtn[3],SIGNAL(clicked()),this,SLOT(slotBtnMultiply()));
    connect(m_pBtn[4],SIGNAL(clicked()),this,SLOT(slotBtnDivide()));
    connect(m_pBtn[5],SIGNAL(clicked()),this,SLOT(slotBtnXsqrtY()));
    connect(m_pBtnChk,SIGNAL(clicked()),this,SLOT(slotBtnCheckSyntax()));
    connect(m_pBtnRun,SIGNAL(clicked()),this,SLOT(slotBtnRun()));
    connect(m_pBtnSav,SIGNAL(clicked()),this,SLOT(slotBtnSave()));
    connect(m_pBtnLoad,SIGNAL(clicked()),this,SLOT(slotBtnLoad()));

    QVBoxLayout *pM = new QVBoxLayout;
    pM->setAlignment(Qt::AlignLeft);
    pM->addWidget(pLabel1);
    pM->addWidget(m_pTEdtInput);
    pM->addWidget(pLabel2);
    pM->addWidget(m_pLstOutput);

    QHBoxLayout *pH = new QHBoxLayout;
    for(int i = 0;i<6;i++)
    {
        pH->addWidget(m_pBtn[i]);
    }
    pH->addStretch();
//    pH->addWidget(m_pBtnChk);
    pH->addWidget(m_pBtnRun);
    pH->addWidget(m_pBtnSav);
    pH->addWidget(m_pBtnLoad);
    pM->addLayout(pH);
    QGroupBox *pBox2 = new QGroupBox(tr("Input and Output"));
    pBox2->setLayout(pM);
//算法
    m_pTabAlgor = new QTabWidget;
//    m_pTabAlgor->setTabPosition(QTabWidget::East);
    m_pTableMath = new QTableWidget;
    connect(m_pTableMath,SIGNAL(cellClicked(int,int)),this,SLOT(slotMathTableClicked(int,int)));
    connect(m_pTableMath,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotMathTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableMath,tr("math"));

    m_pTableComplex = new QTableWidget;
    connect(m_pTableComplex,SIGNAL(cellClicked(int,int)),this,SLOT(slotComplexTableClicked(int,int)));
    connect(m_pTableComplex,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotComplexTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableComplex,tr("complex number"));

    m_pTableHarmonics = new QTableWidget;
    connect(m_pTableHarmonics,SIGNAL(cellClicked(int,int)),this,SLOT(slotHarmTableClicked(int,int)));
    connect(m_pTableHarmonics,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotHarmTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableHarmonics,tr("Harmonics"));

    m_pTableSingleChn = new QTableWidget;
    connect(m_pTableSingleChn,SIGNAL(cellClicked(int,int)),this,SLOT(slotSingleChnTableClicked(int,int)));
    connect(m_pTableSingleChn,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotSingleChnTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableSingleChn,tr("Single Channel"));

    m_pTableDFT = new QTableWidget;
    connect(m_pTableDFT,SIGNAL(cellClicked(int,int)),this,SLOT(slotDFTTableClicked(int,int)));
    connect(m_pTableDFT,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotDFTTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableDFT,tr("DFT"));

    m_pTableFreq = new QTableWidget;
    connect(m_pTableFreq,SIGNAL(cellClicked(int,int)),this,SLOT(slotFreqTableClicked(int,int)));
    connect(m_pTableFreq,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotFreqTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableFreq,tr("Frequency"));

    m_pTableFilter = new QTableWidget;
    connect(m_pTableFilter,SIGNAL(cellClicked(int,int)),this,SLOT(slotFilterTableClicked(int,int)));
    connect(m_pTableFilter,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotFilterTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableFilter,tr("Filter"));

    m_pTableSequence = new QTableWidget;
    connect(m_pTableSequence,SIGNAL(cellClicked(int,int)),this,SLOT(slotSequenceTableClicked(int,int)));
    connect(m_pTableSequence,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotSequenceTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableSequence,tr("Sequence"));

    m_pTablePower = new QTableWidget;
    connect(m_pTablePower,SIGNAL(cellClicked(int,int)),this,SLOT(slotPowerTableClicked(int,int)));
    connect(m_pTablePower,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotPowerTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTablePower,tr("Power"));

    m_pTableImpedance = new QTableWidget;
    connect(m_pTableImpedance,SIGNAL(cellClicked(int,int)),this,SLOT(slotImpedanceTableClicked(int,int)));
    connect(m_pTableImpedance,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotImpedanceTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableImpedance,tr("Impedance"));

    m_pTableWave = new QTableWidget;
    connect(m_pTableWave,SIGNAL(cellClicked(int,int)),this,SLOT(slotWaveTableClicked(int,int)));
    connect(m_pTableWave,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotWaveTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableWave,tr("Make Wave"));

    m_pTableOther = new QTableWidget;
    connect(m_pTableOther,SIGNAL(cellClicked(int,int)),this,SLOT(slotOtherTableClicked(int,int)));
    connect(m_pTableOther,SIGNAL(cellDoubleClicked(int,int)),this,SLOT(slotOtherTableDoubleClicked(int,int)));
    m_pTabAlgor->addTab(m_pTableOther,tr("Other"));
//    QLabel *p =new QLabel(tr("math"));
//    p->setFixedHeight(16);
//    m_pTabAlgor->tabBar()->setTabButton(0,QTabBar::ButtonPosition::RightSide,p);
//    m_pTabAlgor->tabBar()->tabButton(0,QTabBar::ButtonPosition::RightSide)->setFixedHeight(0);
//    m_pTabAlgor->tabBar()->tabButton(0,QTabBar::ButtonPosition::RightSide)->setFixedWidth(100);
    m_pTEdtInfo = new QTextEdit;
    m_pTEdtInfo->setReadOnly(true);
    m_pTEdtInfo->setFixedHeight(150);

    QVBoxLayout *pR =new QVBoxLayout;
    pR->addWidget(m_pTabAlgor);
    pR->addWidget(m_pTEdtInfo);
    QGroupBox *pBox3 = new QGroupBox(tr("Algorithm"));
    pBox3->setFixedWidth(RIGHT_W);
    pBox3->setLayout(pR);

    QHBoxLayout *pMain = new QHBoxLayout(this);
    pMain->addWidget(pBox1);
    pMain->addWidget(pBox2);
    pMain->addWidget(pBox3);

    SetChnTable();
    SetConstTable();
    SetMathTable();
    SetComplexTable();
    SetHarmsTable();
    SetSingleChnTable();
    SetDFTTable();
    SetFreqTable();
    SetFilterTable();
    SetSequenceTable();
    SetPowerTable();
    SetImpedanceTable();
    SetWaveTable();
    SetOtherTable();
}
void UserAlgorithmDlg::SetChnTable()
{
    int r = m_pTableChn->rowCount();
    for(int i = r-1;i>=0;i--)
    {
        m_pTableChn->removeRow(i);
    }
    QStringList headerDriveList;
    headerDriveList<<tr("Channels");
    m_pTableChn->setHorizontalHeaderLabels(headerDriveList);
    m_pTableChn->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableChn->setEditTriggers(QAbstractItemView::NoEditTriggers);
//    m_pTableL->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableChn->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTableChn->setSelectionMode(QAbstractItemView::SingleSelection);
    int index=0;
    for(int i = 0;i<m_pInfo->m_Data.m_nChnA;i++)
    {
        QString str = QString("%1:%2").arg(m_pInfo->m_Data.ChannelA[i].m_nAn).arg(m_pInfo->m_Data.ChannelA[i].m_strChnName);
        m_pTableChn->insertRow(i);
        m_pTableChn->setItem(i,0,new QTableWidgetItem(str));
        index++;
    }
    for(int i = 0;i<m_pInfo->m_addList.size();i++)
    {
        QString str = QString("%1:%2").arg(m_pInfo->m_addList[i].m_nAn).arg(m_pInfo->m_addList[i].m_strChnName);
        m_pTableChn->insertRow(index);
        m_pTableChn->setItem(index,0,new QTableWidgetItem(str));
        index++;
    }
}
void UserAlgorithmDlg::SetConstTable()
{
    QStringList headerDriveList;
    m_pTableConst->setColumnCount(2);
    headerDriveList<<tr("System Const")<<tr("Value");
    m_pTableConst->verticalHeader()->setHidden(true);
    m_pTableConst->setHorizontalHeaderLabels(headerDriveList);
    m_pTableConst->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableConst->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableConst->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableConst->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTableConst->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pTableConst->insertRow(0);
    m_pTableConst->setItem(0,0,new QTableWidgetItem("PI"));
    m_pTableConst->setItem(0,1,new QTableWidgetItem("3.1415926"));
    m_pTableConst->insertRow(1);
    m_pTableConst->setItem(1,0,new QTableWidgetItem("SQRT2"));
    m_pTableConst->setItem(1,1,new QTableWidgetItem("1.414214"));
    m_pTableConst->insertRow(2);
    m_pTableConst->setItem(2,0,new QTableWidgetItem("SQRT3"));
    m_pTableConst->setItem(2,1,new QTableWidgetItem("1.732051"));
    m_pTableConst->insertRow(3);
    m_pTableConst->setItem(3,0,new QTableWidgetItem("E"));
    m_pTableConst->setItem(3,1,new QTableWidgetItem("2.718282"));
}
void UserAlgorithmDlg::SetMathTable()
{
    QStringList headerDriveList;
    m_pTableMath->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableMath->verticalHeader()->setHidden(true);
    m_pTableMath->setHorizontalHeaderLabels(headerDriveList);
    m_pTableMath->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableMath->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableMath->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableMath->setColumnWidth(0,FUN_W);
    m_pTableMath->horizontalHeader()->setStretchLastSection(true);
    m_pTableMath->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableMath->insertRow(0);
    m_pTableMath->setItem(0,0,new QTableWidgetItem("sin(x)"));
    m_pTableMath->setItem(0,1,new QTableWidgetItem(tr("Sine")));
    m_MathFunList<<"sin()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant, unit is Radian.");

    m_pTableMath->insertRow(1);
    m_pTableMath->setItem(1,0,new QTableWidgetItem("cos(x)"));
    m_pTableMath->setItem(1,1,new QTableWidgetItem(tr("Cosine")));
    m_MathFunList<<"cos()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant, unit is Radian.");

    m_pTableMath->insertRow(2);
    m_pTableMath->setItem(2,0,new QTableWidgetItem("tan(x)"));
    m_pTableMath->setItem(2,1,new QTableWidgetItem(tr("Tangent")));
    m_MathFunList<<"tan()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant, unit is Radian.");

    m_pTableMath->insertRow(3);
    m_pTableMath->setItem(3,0,new QTableWidgetItem("ctg(x)"));
    m_pTableMath->setItem(3,1,new QTableWidgetItem(tr("Cotangent")));
    m_MathFunList<<"ctg()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant, unit is Radian.");

    m_pTableMath->insertRow(4);
    m_pTableMath->setItem(4,0,new QTableWidgetItem("atan(x)"));
    m_pTableMath->setItem(4,1,new QTableWidgetItem(tr("Tangent Reverse")));
    m_MathFunList<<"atan()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant, return Radian.");

    m_pTableMath->insertRow(5);
    m_pTableMath->setItem(5,0,new QTableWidgetItem("atan2(x,y)"));
    m_pTableMath->setItem(5,1,new QTableWidgetItem(tr("Tangent Reverse")));
    m_MathFunList<<"atan2()";
    m_MathNoteList<<tr("[x and y] is a constant or an expression that return a constant, return Radian.");

    m_pTableMath->insertRow(6);
    m_pTableMath->setItem(6,0,new QTableWidgetItem("sqrt(x,y)"));
    m_pTableMath->setItem(6,1,new QTableWidgetItem(tr("Square-root")));
    m_MathFunList<<"sqrt()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant, must >= 0.");

    m_pTableMath->insertRow(7);
    m_pTableMath->setItem(7,0,new QTableWidgetItem("abs(x)"));
    m_pTableMath->setItem(7,1,new QTableWidgetItem(tr("Absolute value")));
    m_MathFunList<<"abs()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant.");

    m_pTableMath->insertRow(8);
    m_pTableMath->setItem(8,0,new QTableWidgetItem("exp(x)"));
    m_pTableMath->setItem(8,1,new QTableWidgetItem(tr("Calculates the exponential")));
    m_MathFunList<<"exp()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant.");

    m_pTableMath->insertRow(9);
    m_pTableMath->setItem(9,0,new QTableWidgetItem("log(x)"));
    m_pTableMath->setItem(9,1,new QTableWidgetItem(tr("Calculates the natural logarithm")));
    m_MathFunList<<"log()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant.");

    m_pTableMath->insertRow(10);
    m_pTableMath->setItem(10,0,new QTableWidgetItem("log10(x)"));
    m_pTableMath->setItem(10,1,new QTableWidgetItem(tr("Calculates the common logarithm")));
    m_MathFunList<<"log10()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant.");

    m_pTableMath->insertRow(11);
    m_pTableMath->setItem(11,0,new QTableWidgetItem("toArc(x)"));
    m_pTableMath->setItem(11,1,new QTableWidgetItem(tr("Angle to Radian")));
    m_MathFunList<<"toArc()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant, unit is angle.");

    m_pTableMath->insertRow(12);
    m_pTableMath->setItem(12,0,new QTableWidgetItem("toAng(x)"));
    m_pTableMath->setItem(12,1,new QTableWidgetItem(tr("Radian to Angle")));
    m_MathFunList<<"toAng()";
    m_MathNoteList<<tr("[x] is a constant or an expression that return a constant, unit is Radian.");
}
void UserAlgorithmDlg::SetComplexTable()
{
    QStringList headerDriveList;
    m_pTableComplex->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableComplex->verticalHeader()->setHidden(true);
    m_pTableComplex->setHorizontalHeaderLabels(headerDriveList);
    m_pTableComplex->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableComplex->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableComplex->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableComplex->setColumnWidth(0,FUN_W);
    m_pTableComplex->setColumnWidth(1,240);
    m_pTableComplex->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableComplex->insertRow(0);
    m_pTableComplex->setItem(0,0,new QTableWidgetItem("complex(r,x)"));
    m_pTableComplex->setItem(0,1,new QTableWidgetItem(tr("Construct a complex number")));
    m_ComplexFunList<<"complex()";
    m_ComplexNoteList<<tr("[r] is the real-part,[x] is imaginary part,[r] and [x] are both constant.");

    m_pTableComplex->insertRow(1);
    m_pTableComplex->setItem(1,0,new QTableWidgetItem("complex_r(c)"));
    m_pTableComplex->setItem(1,1,new QTableWidgetItem(tr("Return R-part of the Complex number")));
    m_ComplexFunList<<"complex_r()";
    m_ComplexNoteList<<tr("[c] is a complex number or an expression that return a complex number.");

    m_pTableComplex->insertRow(2);
    m_pTableComplex->setItem(2,0,new QTableWidgetItem("complex_x(c)"));
    m_pTableComplex->setItem(2,1,new QTableWidgetItem(tr("Return X-part of the complex number")));
    m_ComplexFunList<<"complex_x()";
    m_ComplexNoteList<<tr("[c] is a complex number or an expression that return a complex number.");

    m_pTableComplex->insertRow(3);
    m_pTableComplex->setItem(3,0,new QTableWidgetItem("complex_m(c)"));
    m_pTableComplex->setItem(3,1,new QTableWidgetItem(tr("Return mod. of the complex number")));
    m_ComplexFunList<<"complex_m()";
    m_ComplexNoteList<<tr("[c] is a complex number or an expression that return a complex number.");

    m_pTableComplex->insertRow(4);
    m_pTableComplex->setItem(4,0,new QTableWidgetItem("complex_a(c)"));
    m_pTableComplex->setItem(4,1,new QTableWidgetItem(tr("Return angle of the complex number")));
    m_ComplexFunList<<"complex_a()";
    m_ComplexNoteList<<tr("[c] is a complex number or an expression that return a complex number.");
}
void UserAlgorithmDlg::SetHarmsTable()
{
    QStringList headerDriveList;
    m_pTableHarmonics->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableHarmonics->verticalHeader()->setHidden(true);
    m_pTableHarmonics->setHorizontalHeaderLabels(headerDriveList);
    m_pTableHarmonics->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableHarmonics->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableHarmonics->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableHarmonics->setColumnWidth(0,FUN_W);
    m_pTableHarmonics->setColumnWidth(1,240);
    m_pTableHarmonics->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableHarmonics->insertRow(0);
    m_pTableHarmonics->setItem(0,0,new QTableWidgetItem("harm_e(x,n)"));
    m_pTableHarmonics->setItem(0,1,new QTableWidgetItem(tr("Return eff-value of the harm.")));
    m_HarmonicsFunList<<"harm_e()";
    m_HarmonicsNoteList<<tr("[x] is any AC channel, [n] is Harm-times(1~99).");

    m_pTableHarmonics->insertRow(1);
    m_pTableHarmonics->setItem(1,0,new QTableWidgetItem("harm_m(x,n)"));
    m_pTableHarmonics->setItem(1,1,new QTableWidgetItem(tr("Return mod. of the harm.")));
    m_HarmonicsFunList<<"harm_m()";
    m_HarmonicsNoteList<<tr("[x] is any AC channel, [n] is Harm-times(1~99).");

    m_pTableHarmonics->insertRow(2);
    m_pTableHarmonics->setItem(2,0,new QTableWidgetItem("harm_a(x,n)"));
    m_pTableHarmonics->setItem(2,1,new QTableWidgetItem(tr("Return Ph-angle of the harm.")));
    m_HarmonicsFunList<<"harm_a()";
    m_HarmonicsNoteList<<tr("[x] is any AC channel, [n] is Harm-times(1~99), return angle.");

    m_pTableHarmonics->insertRow(3);
    m_pTableHarmonics->setItem(3,0,new QTableWidgetItem("harm_r(x,n)"));
    m_pTableHarmonics->setItem(3,1,new QTableWidgetItem(tr("Return R-part of the harm.")));
    m_HarmonicsFunList<<"harm_r()";
    m_HarmonicsNoteList<<tr("[x] is any AC channel, [n] is Harm-times(1~99).");

    m_pTableHarmonics->insertRow(4);
    m_pTableHarmonics->setItem(4,0,new QTableWidgetItem("harm_x(x,n)"));
    m_pTableHarmonics->setItem(4,1,new QTableWidgetItem(tr("Return X-part of the harm.")));
    m_HarmonicsFunList<<"harm_x()";
    m_HarmonicsNoteList<<tr("[x] is any AC channel, [n] is Harm-times(1~99).");
}
void UserAlgorithmDlg::SetSingleChnTable()
{
    QStringList headerDriveList;
    m_pTableSingleChn->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableSingleChn->verticalHeader()->setHidden(true);
    m_pTableSingleChn->setHorizontalHeaderLabels(headerDriveList);
    m_pTableSingleChn->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableSingleChn->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableSingleChn->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableSingleChn->setColumnWidth(0,FUN_W);
    m_pTableSingleChn->setColumnWidth(1,240);
    m_pTableSingleChn->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableSingleChn->insertRow(0);
    m_pTableSingleChn->setItem(0,0,new QTableWidgetItem("dpart(x)"));
    m_pTableSingleChn->setItem(0,1,new QTableWidgetItem(tr("DC Part")));
    m_SingleChnFunList<<"dpart()";
    m_SingleChnNoteList<<tr("[x] is any AC channel.");

    m_pTableSingleChn->insertRow(1);
    m_pTableSingleChn->setItem(1,0,new QTableWidgetItem("rms(x)"));
    m_pTableSingleChn->setItem(1,1,new QTableWidgetItem(tr("Average of Square-root")));
    m_SingleChnFunList<<"rms()";
    m_SingleChnNoteList<<tr("[x] is any AC channel.");

    m_pTableSingleChn->insertRow(2);
    m_pTableSingleChn->setItem(2,0,new QTableWidgetItem("eff(x)"));
    m_pTableSingleChn->setItem(2,1,new QTableWidgetItem(tr("Eff-value of base-wave")));
    m_SingleChnFunList<<"eff()";
    m_SingleChnNoteList<<tr("[x] is any AC channel.");

    m_pTableSingleChn->insertRow(3);
    m_pTableSingleChn->setItem(3,0,new QTableWidgetItem("mod(x)"));
    m_pTableSingleChn->setItem(3,1,new QTableWidgetItem(tr("mod. of base-wave")));
    m_SingleChnFunList<<"mod()";
    m_SingleChnNoteList<<tr("[x] is any AC channel.");

    m_pTableSingleChn->insertRow(4);
    m_pTableSingleChn->setItem(4,0,new QTableWidgetItem("phs(x)"));
    m_pTableSingleChn->setItem(4,1,new QTableWidgetItem(tr("Ph-angle of base-wave")));
    m_SingleChnFunList<<"phs()";
    m_SingleChnNoteList<<tr("[x] is any analog channel,return angle curve.");

    m_pTableSingleChn->insertRow(5);
    m_pTableSingleChn->setItem(5,0,new QTableWidgetItem("delta_mn(x)"));
    m_pTableSingleChn->setItem(5,1,new QTableWidgetItem(tr("Mutation")));
    m_SingleChnFunList<<"delta_mn()";
    m_SingleChnNoteList<<tr("[x] is any analog channel,Next Cycle subtract Current Cycle.");

    m_pTableSingleChn->insertRow(6);
    m_pTableSingleChn->setItem(6,0,new QTableWidgetItem("delta_On(x)"));
    m_pTableSingleChn->setItem(6,1,new QTableWidgetItem(tr("Mutation")));
    m_SingleChnFunList<<"delta_On()";
    m_SingleChnNoteList<<tr("[x] is any analog channel,All Cycles subtract First Cycle.");

    m_pTableSingleChn->insertRow(7);
    m_pTableSingleChn->setItem(7,0,new QTableWidgetItem("delta_nn(x)"));
    m_pTableSingleChn->setItem(7,1,new QTableWidgetItem(tr("Mutation")));
    m_SingleChnFunList<<"delta_nn()";
    m_SingleChnNoteList<<tr("[x] is any analog channel,First-half Cycle and Second-half Cycle Sum.");

    m_pTableSingleChn->insertRow(8);
    m_pTableSingleChn->setItem(8,0,new QTableWidgetItem("dist(x,n)"));
    m_pTableSingleChn->setItem(8,1,new QTableWidgetItem(tr("Signal aberrance ratio")));
    m_SingleChnFunList<<"dist()";
    m_SingleChnNoteList<<tr("[x] is any analog channel, [n] is cutoff-harm-times(2~31),return (sum of 2~n harm mod.)/(base wave mod.).");

    m_pTableSingleChn->insertRow(9);
    m_pTableSingleChn->setItem(9,0,new QTableWidgetItem("avg(x,n)"));
    m_pTableSingleChn->setItem(9,1,new QTableWidgetItem(tr("Average")));
    m_SingleChnFunList<<"avg()";
    m_SingleChnNoteList<<tr("[x] is any analog channel, [n] is points per cycle,return average curve.");

}
void UserAlgorithmDlg::SetDFTTable()
{
    QStringList headerDriveList;
    m_pTableDFT->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableDFT->verticalHeader()->setHidden(true);
    m_pTableDFT->setHorizontalHeaderLabels(headerDriveList);
    m_pTableDFT->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableDFT->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableDFT->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableDFT->setColumnWidth(0,FUN_W);
    m_pTableDFT->setColumnWidth(1,240);
    m_pTableDFT->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableDFT->insertRow(0);
    m_pTableDFT->setItem(0,0,new QTableWidgetItem("dft_m(x)"));
    m_pTableDFT->setItem(0,1,new QTableWidgetItem(tr("DFT(Mod. Curve)")));
    m_DFTFunList<<"dft_m()";
    m_DFTNoteList<<tr("[x] is any analog channel.");

    m_pTableDFT->insertRow(1);
    m_pTableDFT->setItem(1,0,new QTableWidgetItem("dft_a(x)"));
    m_pTableDFT->setItem(1,1,new QTableWidgetItem(tr("DFT(Ph-angle Curve)")));
    m_DFTFunList<<"dft_a()";
    m_DFTNoteList<<tr("[x] is any analog channel,return angle curve.");

    m_pTableDFT->insertRow(2);
    m_pTableDFT->setItem(2,0,new QTableWidgetItem("dft_r(x)"));
    m_pTableDFT->setItem(2,1,new QTableWidgetItem(tr("DFT(R-part Curve)")));
    m_DFTFunList<<"dft_r()";
    m_DFTNoteList<<tr("[x] is any analog channel.");

    m_pTableDFT->insertRow(3);
    m_pTableDFT->setItem(3,0,new QTableWidgetItem("dft_x(x)"));
    m_pTableDFT->setItem(3,1,new QTableWidgetItem(tr("DFT(X-part Curve)")));
    m_DFTFunList<<"dft_x()";
    m_DFTNoteList<<tr("[x] is any analog channel.");
}
void UserAlgorithmDlg::SetFreqTable()
{
    QStringList headerDriveList;
    m_pTableFreq->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableFreq->verticalHeader()->setHidden(true);
    m_pTableFreq->setHorizontalHeaderLabels(headerDriveList);
    m_pTableFreq->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableFreq->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableFreq->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableFreq->setColumnWidth(0,FUN_W);
    m_pTableFreq->setColumnWidth(1,240);
    m_pTableFreq->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableFreq->insertRow(0);
    m_pTableFreq->setItem(0,0,new QTableWidgetItem("freq_x0(x)"));
    m_pTableFreq->setItem(0,1,new QTableWidgetItem(tr("Signal Freq.(Cross 0 Method)")));
    m_FreqFunList<<"freq_x0()";
    m_FreqNoteList<<tr("[x] is any analog channel.");

    m_pTableFreq->insertRow(1);
    m_pTableFreq->setItem(1,0,new QTableWidgetItem("freq_dft(x)"));
    m_pTableFreq->setItem(1,1,new QTableWidgetItem(tr("Base Freq.(DFT Insert Method)")));
    m_FreqFunList<<"freq_dft()";
    m_FreqNoteList<<tr("[x] is any analog channel.");
}
void UserAlgorithmDlg::SetFilterTable()
{
    QStringList headerDriveList;
    m_pTableFilter->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableFilter->verticalHeader()->setHidden(true);
    m_pTableFilter->setHorizontalHeaderLabels(headerDriveList);
    m_pTableFilter->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableFilter->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableFilter->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableFilter->setColumnWidth(0,FUN_W);
    m_pTableFilter->setColumnWidth(1,240);
    m_pTableFilter->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableFilter->insertRow(0);
    m_pTableFilter->setItem(0,0,new QTableWidgetItem("flt_hamm(x,fs,fl)"));
    m_pTableFilter->setItem(0,1,new QTableWidgetItem(tr("Hamming-Window Filter")));
    m_FilterFunList<<"flt_hamm()";
    m_FilterNoteList<<tr("[x] is a channel or an expression that return a channel,[fs] is end-freq.(0.1~1000Hz),[fl] is filter length(1~1000).");

    m_pTableFilter->insertRow(1);
    m_pTableFilter->setItem(1,0,new QTableWidgetItem("flt_diff(x)"));
    m_pTableFilter->setItem(1,1,new QTableWidgetItem(tr("One-Point-Diff. Filter")));
    m_FilterFunList<<"flt_diff()";
    m_FilterNoteList<<tr("[x] is a channel or an expression that return a channel.");
}
void UserAlgorithmDlg::SetSequenceTable()
{
    QStringList headerDriveList;
    m_pTableSequence->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableSequence->verticalHeader()->setHidden(true);
    m_pTableSequence->setHorizontalHeaderLabels(headerDriveList);
    m_pTableSequence->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableSequence->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableSequence->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableSequence->setColumnWidth(0,FUN_W);
    m_pTableSequence->setColumnWidth(1,240);
    m_pTableSequence->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableSequence->insertRow(0);
    m_pTableSequence->setItem(0,0,new QTableWidgetItem("seq_e(a,b,c,s)"));
    m_pTableSequence->setItem(0,1,new QTableWidgetItem(tr("Eff-value of the Sequence-part")));
    m_SequenceFunList<<"seq_e()";
    m_SequenceNoteList<<tr("[a],[b] and [c] are Ph. A/Ph. B and Ph. C Channels, [s] is one of (0,1,2), means Zero, Positive and Negative.");

    m_pTableSequence->insertRow(1);
    m_pTableSequence->setItem(1,0,new QTableWidgetItem("seq_m(a,b,c,s)"));
    m_pTableSequence->setItem(1,1,new QTableWidgetItem(tr("Mod. of the Sequence-part")));
    m_SequenceFunList<<"seq_m()";
    m_SequenceNoteList<<tr("[a],[b] and [c] are Ph. A/Ph. B and Ph. C Channels, [s] is one of (0,1,2), means Zero, Positive and Negative.");

    m_pTableSequence->insertRow(2);
    m_pTableSequence->setItem(2,0,new QTableWidgetItem("seq_a(a,b,c,s)"));
    m_pTableSequence->setItem(2,1,new QTableWidgetItem(tr("Ph-angle of the Sequence-part")));
    m_SequenceFunList<<"seq_a()";
    m_SequenceNoteList<<tr("[a],[b] and [c] are Ph. A/Ph. B and Ph. C Channels, [s] is one of (0,1,2), means Zero, Positive and Negative. Return angle curve.");

    m_pTableSequence->insertRow(3);
    m_pTableSequence->setItem(3,0,new QTableWidgetItem("seq_r(a,b,c,s)"));
    m_pTableSequence->setItem(3,1,new QTableWidgetItem(tr("R-part of the Sequence-part")));
    m_SequenceFunList<<"seq_r()";
    m_SequenceNoteList<<tr("[a],[b] and [c] are Ph. A/Ph. B and Ph. C Channels, [s] is one of (0,1,2), means Zero, Positive and Negative.");

    m_pTableSequence->insertRow(4);
    m_pTableSequence->setItem(4,0,new QTableWidgetItem("seq_x(a,b,c,s)"));
    m_pTableSequence->setItem(4,1,new QTableWidgetItem(tr("X-part of the Sequence-part")));
    m_SequenceFunList<<"seq_x()";
    m_SequenceNoteList<<tr("[a],[b] and [c] are Ph. A/Ph. B and Ph. C Channels, [s] is one of (0,1,2), means Zero, Positive and Negative.");

}
void UserAlgorithmDlg::SetPowerTable()
{
    QStringList headerDriveList;
    m_pTablePower->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTablePower->verticalHeader()->setHidden(true);
    m_pTablePower->setHorizontalHeaderLabels(headerDriveList);
    m_pTablePower->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTablePower->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTablePower->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTablePower->setColumnWidth(0,FUN_W);
    m_pTablePower->setColumnWidth(1,240);
    m_pTablePower->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTablePower->insertRow(0);
    m_pTablePower->setItem(0,0,new QTableWidgetItem("power_p(U,I1,I2,...)"));
    m_pTablePower->setItem(0,1,new QTableWidgetItem(tr("Active Power")));
    m_PowerFunList<<"power_p()";
    m_PowerNoteList<<tr("[U,Ix] are ACV and ACC channels, allow multi ACC branch channels.");

    m_pTablePower->insertRow(1);
    m_pTablePower->setItem(1,0,new QTableWidgetItem("power_q(U,I1,I2,...)"));
    m_pTablePower->setItem(1,1,new QTableWidgetItem(tr("Reactive Power")));
    m_PowerFunList<<"power_q()";
    m_PowerNoteList<<tr("[U,Ix] are ACV and ACC channels, allow multi ACC branch channels.");

    m_pTablePower->insertRow(2);
    m_pTablePower->setItem(2,0,new QTableWidgetItem("power_s(U,I1,I2,...)"));
    m_pTablePower->setItem(2,1,new QTableWidgetItem(tr("Apparent Power")));
    m_PowerFunList<<"power_s()";
    m_PowerNoteList<<tr("[U,Ix] are ACV and ACC channels, allow multi ACC branch channels.");
}
void UserAlgorithmDlg::SetImpedanceTable()
{
    QStringList headerDriveList;
    m_pTableImpedance->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableImpedance->verticalHeader()->setHidden(true);
    m_pTableImpedance->setHorizontalHeaderLabels(headerDriveList);
    m_pTableImpedance->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableImpedance->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableImpedance->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableImpedance->setColumnWidth(0,FUN_W);
    m_pTableImpedance->setColumnWidth(1,240);
    m_pTableImpedance->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableImpedance->insertRow(0);
    m_pTableImpedance->setItem(0,0,new QTableWidgetItem("rx_m(U,I1,I2,...)"));
    m_pTableImpedance->setItem(0,1,new QTableWidgetItem(tr("Mod. of Impedance")));
    m_ImpedanceFunList<<"rx_m()";
    m_ImpedanceNoteList<<tr("[U,Ix] are ACV and ACC channels, allow multi ACC branch channels.");

    m_pTableImpedance->insertRow(1);
    m_pTableImpedance->setItem(1,0,new QTableWidgetItem("rx_a(U,I1,I2,...)"));
    m_pTableImpedance->setItem(1,1,new QTableWidgetItem(tr("Ph-angle of Impedance")));
    m_ImpedanceFunList<<"rx_a()";
    m_ImpedanceNoteList<<tr("[U,Ix] are ACV and ACC channels, allow multi ACC branch channels, return angle curve.");

    m_pTableImpedance->insertRow(2);
    m_pTableImpedance->setItem(2,0,new QTableWidgetItem("rx_r(U,I1,I2,...)"));
    m_pTableImpedance->setItem(2,1,new QTableWidgetItem(tr("R-part of Impedance")));
    m_ImpedanceFunList<<"rx_r()";
    m_ImpedanceNoteList<<tr("[U,Ix] are ACV and ACC channels, allow multi ACC branch channels.");

    m_pTableImpedance->insertRow(3);
    m_pTableImpedance->setItem(3,0,new QTableWidgetItem("rx_x(U,I1,I2,...)"));
    m_pTableImpedance->setItem(3,1,new QTableWidgetItem(tr("X-part of Impedance")));
    m_ImpedanceFunList<<"rx_x()";
    m_ImpedanceNoteList<<tr("[U,Ix] are ACV and ACC channels, allow multi ACC branch channels.");

    m_pTableImpedance->insertRow(4);
    m_pTableImpedance->setItem(4,0,new QTableWidgetItem("rxk_m(Io,K,U,I1,I2,...)"));
    m_pTableImpedance->setItem(4,1,new QTableWidgetItem(tr("Mod. of Grounding-Impedance")));
    m_ImpedanceFunList<<"rxk_m()";
    m_ImpedanceNoteList<<tr("Zx=Ux/(Ix+K*Io),K=(Zo-Z1)/Z1");

    m_pTableImpedance->insertRow(5);
    m_pTableImpedance->setItem(5,0,new QTableWidgetItem("rxk_a(Io,K,U,I1,I2,...)"));
    m_pTableImpedance->setItem(5,1,new QTableWidgetItem(tr("Ph-angle of Grounding-Impedance")));
    m_ImpedanceFunList<<"rxk_a()";
    m_ImpedanceNoteList<<tr("Zx=Ux/(Ix+K*Io),K=(Zo-Z1)/Z1, return angle curve.");

    m_pTableImpedance->insertRow(6);
    m_pTableImpedance->setItem(6,0,new QTableWidgetItem("rxk_r(Io,K,U,I1,I2,...)"));
    m_pTableImpedance->setItem(6,1,new QTableWidgetItem(tr("R-part of Grounding-Impedance")));
    m_ImpedanceFunList<<"rxk_r()";
    m_ImpedanceNoteList<<tr("Zx=Ux/(Ix+K*Io),K=(Zo-Z1)/Z1, return angle curve.");

    m_pTableImpedance->insertRow(7);
    m_pTableImpedance->setItem(7,0,new QTableWidgetItem("rxk_x(Io,K,U,I1,I2,...)"));
    m_pTableImpedance->setItem(7,1,new QTableWidgetItem(tr("X-part of Grounding-Impedance")));
    m_ImpedanceFunList<<"rxk_x()";
    m_ImpedanceNoteList<<tr("Zx=Ux/(Ix+K*Io),K=(Zo-Z1)/Z1, return angle curve.");
}
void UserAlgorithmDlg::SetWaveTable()
{
    QStringList headerDriveList;
    m_pTableWave->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableWave->verticalHeader()->setHidden(true);
    m_pTableWave->setHorizontalHeaderLabels(headerDriveList);
    m_pTableWave->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableWave->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableWave->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableWave->setColumnWidth(0,FUN_W);
    m_pTableWave->setColumnWidth(1,240);
    m_pTableWave->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableWave->insertRow(0);
    m_pTableWave->setItem(0,0,new QTableWidgetItem("mkwave_c(s,e,a,f)"));
    m_pTableWave->setItem(0,1,new QTableWidgetItem(tr("Make unitage-cycle curve")));
    m_WaveFunList<<"mkwave_c()";
    m_WaveNoteList<<tr("[s] is start point index, [e] is end point index,[a] start angle(0~360),[f] is frequency(0~5000Hz); w= sin(2*PI*f*dt+a).");

    m_pTableWave->insertRow(1);
    m_pTableWave->setItem(1,0,new QTableWidgetItem("mkwave_d(s,e)"));
    m_pTableWave->setItem(1,1,new QTableWidgetItem(tr("Make unitage-constant curve")));
    m_WaveFunList<<"mkwave_d()";
    m_WaveNoteList<<tr("[s] is start point index, [e] is end point index.");

    m_pTableWave->insertRow(2);
    m_pTableWave->setItem(2,0,new QTableWidgetItem("mkwave_dt(s,e,t)"));
    m_pTableWave->setItem(2,1,new QTableWidgetItem(tr("Make unitage-attenuation curve")));
    m_WaveFunList<<"mkwave_dt()";
    m_WaveNoteList<<tr("[s] is start point index, [e] is end point index,[t] is constant of Attenuation Time(>=1ms);w=exp(0-dt/t).");

    m_pTableWave->insertRow(3);
    m_pTableWave->setItem(3,0,new QTableWidgetItem("mkwave_f(C1,s,e,C2,i)"));
    m_pTableWave->setItem(3,1,new QTableWidgetItem(tr("Combin Curves")));
    m_WaveFunList<<"mkwave_f()";
    m_WaveNoteList<<tr("Over-insert datas between [s] and [e] of channel [C1] to channel [C2] after point [i].return a new channel.");
}
void UserAlgorithmDlg::SetOtherTable()
{
    QStringList headerDriveList;
    m_pTableOther->setColumnCount(2);
    headerDriveList<<tr("Fuctions")<<tr("Fuction Summary");
    m_pTableOther->verticalHeader()->setHidden(true);
    m_pTableOther->setHorizontalHeaderLabels(headerDriveList);
    m_pTableOther->horizontalHeader()->setStyleSheet("QHeaderView::section{background:skyblue;}");
    m_pTableOther->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_pTableOther->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableOther->setColumnWidth(0,FUN_W);
    m_pTableOther->setColumnWidth(1,240);
    m_pTableOther->setSelectionMode(QAbstractItemView::SingleSelection);

    m_pTableOther->insertRow(0);
    m_pTableOther->setItem(0,0,new QTableWidgetItem("phsd(c1,c2)"));
    m_pTableOther->setItem(0,1,new QTableWidgetItem(tr("Difference of Ph.")));
    m_OtherFunList<<"phsd()";
    m_OtherNoteList<<tr("[c1,c2] are two channels, return ([Ph. of channel 1] - [Ph. of channel 2]) angle curve.");
}



///////////////////////////////////////////////////////////////////////////////////////////////////////////
void UserAlgorithmDlg::slotChnTableDoubleClicked(int row,int column)
{
    QString str ="\""+m_pTableChn->item(row,0)->text()+"\"";
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(str,tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
}
void UserAlgorithmDlg::slotConstTableDoubleClicked(int row,int column)
{
    QString str = m_pTableConst->item(row,1)->text();
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(str,tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
}

void UserAlgorithmDlg::slotBtnEqual()//=
{
    QString str = " = ";
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(str,tf);
}
void UserAlgorithmDlg::slotBtnPlus()//+
{
    QString str = " + ";
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(str,tf);
}
void UserAlgorithmDlg::slotBtnSubtract()//-
{
    QString str = " - ";
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(str,tf);
}
void UserAlgorithmDlg::slotBtnMultiply()//*
{
    QString str = " * ";
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(str,tf);
}
void UserAlgorithmDlg::slotBtnDivide()// /
{
    QString str = " / ";
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(str,tf);
}
void UserAlgorithmDlg::slotBtnXsqrtY()// x^y
{
    QString str = " ^ ";
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(str,tf);
}
void UserAlgorithmDlg::slotBtnCheckSyntax()//
{

}
void UserAlgorithmDlg::slotBtnRun()//
{
    QString strIn = m_pTEdtInput->toPlainText();
    QString errStr;
    int rt = CreateWave(strIn,m_pInfo,errStr);
    m_pLstOutput->clear();
    m_pLstOutput->addItem(errStr);
    if(rt== 0)
    {
        SetChnTable();
        emit updateWave();
    }

}
void UserAlgorithmDlg::slotBtnSave()
{
    QString str = m_pTEdtInput->document()->toPlainText();
    if(str.isEmpty())
    {
        QMessageBox::warning(this,tr("Save Algorithm"),tr("Algorithm is empty!"));
        return;
    }
    QString path=QFileDialog::getSaveFileName(this,tr("Save Algorithm"),".","*.txt");
    if(path.isEmpty())
        return;
    QFile file(path);
    if(!file.open(QIODevice::Text|QIODevice::WriteOnly))
    {
        QMessageBox::warning(this,tr("Save Algorithm"),tr("Save Algorithm failed!"));
        return;
    }
    file.write(str.toLocal8Bit());
    file.close();
}
void UserAlgorithmDlg::slotBtnLoad()
{
    QString path=QFileDialog::getOpenFileName(this,tr("Load Algorithm"),".","*.txt");
    if(path.isEmpty())
        return;
    QFile file(path);
    if(!file.open(QIODevice::Text|QIODevice::ReadOnly))
    {
        QMessageBox::warning(this,tr("Load Algorithm"),tr("Load Algorithm failed!"));
        return;
    }
    QByteArray byt = file.readAll();
    file.close();
//    QTextCodec::Conver
    QTextCodec::ConverterState state;
    QString str = QTextCodec::codecForName("UTF-8")->toUnicode(byt.constData(),byt.size(),&state);
    if(state.invalidChars>0)
    {
        str = QTextCodec::codecForName("GBK")->toUnicode(byt);
    }
    m_pTEdtInput->setText(str);
}
void UserAlgorithmDlg::slotMathTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_MathNoteList[row]);
}
void UserAlgorithmDlg::slotMathTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur=m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_MathFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotComplexTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_ComplexNoteList[row]);
}
void UserAlgorithmDlg::slotComplexTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_ComplexFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotHarmTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_HarmonicsNoteList[row]);
}
void UserAlgorithmDlg::slotHarmTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_HarmonicsFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}

void UserAlgorithmDlg::slotSingleChnTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_SingleChnNoteList[row]);
}
void UserAlgorithmDlg::slotSingleChnTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_SingleChnFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotDFTTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_DFTNoteList[row]);
}
void UserAlgorithmDlg::slotDFTTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_DFTFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotFreqTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_FreqNoteList[row]);
}
void UserAlgorithmDlg::slotFreqTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_FreqFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotFilterTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_FilterNoteList[row]);
}
void UserAlgorithmDlg::slotFilterTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_FilterFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotSequenceTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_SequenceNoteList[row]);
}
void UserAlgorithmDlg::slotSequenceTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_SequenceFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotPowerTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_PowerNoteList[row]);
}
void UserAlgorithmDlg::slotPowerTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_PowerFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotImpedanceTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_ImpedanceNoteList[row]);
}
void UserAlgorithmDlg::slotImpedanceTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_ImpedanceFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotWaveTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_WaveNoteList[row]);
}
void UserAlgorithmDlg::slotWaveTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_WaveFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
void UserAlgorithmDlg::slotOtherTableClicked(int row,int column)
{
    m_pTEdtInfo->clear();
    m_pTEdtInfo->setText(m_OtherNoteList[row]);
}
void UserAlgorithmDlg::slotOtherTableDoubleClicked(int row,int column)
{
    m_pTEdtInput->setFocus();
    QTextCursor cur = m_pTEdtInput->textCursor();
    QTextCharFormat tf = cur.charFormat();
    cur.insertText(m_OtherFunList[row],tf);
//    m_pTEdtInput->moveCursor(QTextCursor::End);
    m_pTEdtInput->moveCursor(QTextCursor::Left);
}
