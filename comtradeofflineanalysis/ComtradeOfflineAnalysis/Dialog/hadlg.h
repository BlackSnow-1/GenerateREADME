#ifndef HADLG_H
#define HADLG_H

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
class HADlg : public QWidget
{
    Q_OBJECT
public:
    explicit HADlg(ComtradeInfo *pInfo,bool ps,QWidget *parent = nullptr);
    ~HADlg();
    void closeEvent(QCloseEvent *e);
private:
    ComtradeInfo *m_pInfo;
    QStandardItemModel *m_pMode;
    QTableView *m_pTable;
    HAChart *m_pChart;
    QSpinBox *m_pSpinBox;
    double *m_pData;
    int m_T;
    int m_Row;
    int m_nPS;
    int m_selRow;
    QString m_CsvStr;
//    double *m_pBase;
//    double *m_pRst;
//    int m_Num;
    void SetMode();
    void SetChart();
public slots:
    void slotSaveCsv();
    void slotSpinBoxValChange(int val);
    void slotClickedTable(QModelIndex m);
    void slotT(int);
    void slotPS(bool);
signals:
    void closeSignal();
};

#endif // HADLG_H
