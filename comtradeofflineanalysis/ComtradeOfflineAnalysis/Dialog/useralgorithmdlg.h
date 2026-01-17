#ifndef USERALGORITHMDLG_H
#define USERALGORITHMDLG_H

#include <QWidget>
#include "DrawDefinition.h"
#include <QTableWidget>
#include <QTextEdit>
#include <QTabWidget>
#include <QPushButton>
#include <QListWidget>
#include "lib/exprtk.hpp"
class Para
{
public:
    QString paraID;
    QString paraID1;
    QString str;
    int chn;
    Para():chn(-1){}
};

class UserAlgorithmDlg : public QWidget
{
    Q_OBJECT
public:
    explicit UserAlgorithmDlg(ComtradeInfo *pInfo,QWidget *parent = nullptr);

private:
    ComtradeInfo *m_pInfo;
    QTableWidget *m_pTableChn;
    QTableWidget *m_pTableConst;
    QTextEdit *m_pTEdtInput;
    QListWidget *m_pLstOutput;
    QPushButton *m_pBtn[6];// = + - * / x^y
    QPushButton *m_pBtnChk;
    QPushButton *m_pBtnRun;
    QPushButton *m_pBtnSav;
    QPushButton *m_pBtnLoad;
    QTabWidget *m_pTabAlgor;

    QTableWidget *m_pTableMath;
    QStringList m_MathNoteList;
    QStringList m_MathFunList;

    QTableWidget *m_pTableComplex;
    QStringList m_ComplexNoteList;
    QStringList m_ComplexFunList;

    QTableWidget *m_pTableHarmonics;
    QStringList m_HarmonicsNoteList;
    QStringList m_HarmonicsFunList;

    QTableWidget *m_pTableSingleChn;
    QStringList m_SingleChnNoteList;
    QStringList m_SingleChnFunList;

    QTableWidget *m_pTableDFT;
    QStringList m_DFTNoteList;
    QStringList m_DFTFunList;

    QTableWidget *m_pTableFreq;
    QStringList m_FreqNoteList;
    QStringList m_FreqFunList;

    QTableWidget *m_pTableFilter;
    QStringList m_FilterNoteList;
    QStringList m_FilterFunList;

    QTableWidget *m_pTableSequence;
    QStringList m_SequenceNoteList;
    QStringList m_SequenceFunList;

    QTableWidget *m_pTablePower;
    QStringList m_PowerNoteList;
    QStringList m_PowerFunList;

    QTableWidget *m_pTableImpedance;
    QStringList m_ImpedanceNoteList;
    QStringList m_ImpedanceFunList;

    QTableWidget *m_pTableWave;
    QStringList m_WaveNoteList;
    QStringList m_WaveFunList;

    QTableWidget *m_pTableOther;
    QStringList m_OtherNoteList;
    QStringList m_OtherFunList;

    QTextEdit *m_pTEdtInfo;
    void SetChnTable();
    void SetConstTable();
    void SetMathTable();
    void SetComplexTable();
    void SetHarmsTable();
    void SetSingleChnTable();
    void SetDFTTable();
    void SetFreqTable();
    void SetFilterTable();
    void SetSequenceTable();
    void SetPowerTable();
    void SetImpedanceTable();
    void SetWaveTable();
    void SetOtherTable();

//    int CheckPara(QString &in,QString &strErrInfo);

//    int GetPar(QString &in,QList<Para> &ParaList,QString& strChn,QString &out);
//    template<typename T> void CreateWave(QString &in);
//    template <typename T> void AddFun(exprtk::symbol_table<T> &table);

public slots:
    void slotChnTableDoubleClicked(int row,int column);
    void slotConstTableDoubleClicked(int row,int column);
    void slotBtnEqual();
    void slotBtnPlus();
    void slotBtnSubtract();
    void slotBtnMultiply();
    void slotBtnDivide();
    void slotBtnXsqrtY();
    void slotBtnCheckSyntax();
    void slotBtnRun();
    void slotBtnSave();
    void slotBtnLoad();
    void slotMathTableClicked(int row,int column);
    void slotMathTableDoubleClicked(int row,int column);
    void slotComplexTableClicked(int row,int column);
    void slotComplexTableDoubleClicked(int row,int column);
    void slotHarmTableClicked(int row,int column);
    void slotHarmTableDoubleClicked(int row,int column);
    void slotSingleChnTableClicked(int row,int column);
    void slotSingleChnTableDoubleClicked(int row,int column);
    void slotDFTTableClicked(int row,int column);
    void slotDFTTableDoubleClicked(int row,int column);
    void slotFreqTableClicked(int row,int column);
    void slotFreqTableDoubleClicked(int row,int column);
    void slotFilterTableClicked(int row,int column);
    void slotFilterTableDoubleClicked(int row,int column);
    void slotSequenceTableClicked(int row,int column);
    void slotSequenceTableDoubleClicked(int row,int column);
    void slotPowerTableClicked(int row,int column);
    void slotPowerTableDoubleClicked(int row,int column);
    void slotImpedanceTableClicked(int row,int column);
    void slotImpedanceTableDoubleClicked(int row,int column);
    void slotWaveTableClicked(int row,int column);
    void slotWaveTableDoubleClicked(int row,int column);
    void slotOtherTableClicked(int row,int column);
    void slotOtherTableDoubleClicked(int row,int column);
signals:
    void updateWave();
};

#endif // USERALGORITHMDLG_H
