#ifndef HASINGLECHNDLG_H
#define HASINGLECHNDLG_H

#include <QWidget>
#include <QTableView>
#include <QHeaderView>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLayout>
#include <QSpinBox>
#include <QPushButton>
#include <QStandardItemModel>
#include <QScrollArea>
#include <QSpacerItem>
#include <QLabel>
#include "DrawDefinition.h"
#include "Dialog/hachart.h"

class HaSingleChnDlg : public QWidget
{
    Q_OBJECT
public:
    explicit HaSingleChnDlg(ComtradeInfo *pInfo,bool ps,QWidget *parent = nullptr);

private:
    ComtradeInfo *m_pInfo;
    QStandardItemModel *m_pMode;
    QTableView *m_pTable;
    HAChart *m_pChart;
    QSpinBox *m_pSpinBox;
    double *m_pData;
    int m_T;
    int m_nPS;
    int m_Chn;
    int m_AorD;
    QString m_CsvStr;
    void SetMode();
    void SetChart();
public slots:
    void slotSaveCsv();
    void slotSpinBoxValChange(int val);
    void slotClickedTable(QModelIndex m);
    void slotT(int);
    void slotPS(bool);
    void slotSelectChn(int chn,int AorD);
signals:

};

#endif // HASINGLECHNDLG_H
