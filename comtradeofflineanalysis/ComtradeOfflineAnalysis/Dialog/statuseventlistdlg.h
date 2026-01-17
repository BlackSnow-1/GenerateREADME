#ifndef STATUSEVENTLISTDLG_H
#define STATUSEVENTLISTDLG_H

#include <QWidget>
#include "DrawDefinition.h"
#include <QLabel>
#include <QComboBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTableView>
#include <QPushButton>
#include "Dialog/statusitem.h"
class StatusEventListDlg : public QWidget
{
    Q_OBJECT
public:
    explicit StatusEventListDlg(ComtradeInfo *pInfo,QWidget *parent = nullptr);
    bool m_bCanShow;
private:
    ComtradeInfo *m_pInfo;
    QComboBox *m_pComboBox;
    QComboBox *m_pComboBox1;
    QTableWidget *m_pTable;
//    QTableView *m_pTable;
    QList<int> m_BoxList;
    int m_nDataColumn;
    int SetCombox();
    void SetTable();
    void RefreshTable();
    QString GetTimeStrFromT(int T0,int Tc,int index);
    int m_lT;
public slots:
    void slotBoxTime(int);
    void slotBoxTsel(int);
    void slotBtn();
    void slotLT(int);
signals:

};

#endif // STATUSEVENTLISTDLG_H
