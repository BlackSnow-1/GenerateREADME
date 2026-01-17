#ifndef CHANNELDSETDLG_H
#define CHANNELDSETDLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
class ChannelDSetDlg : public QDialog
{
    Q_OBJECT
public:
    ChannelDSetDlg(int chn,int AorD,ComtradeInfo *pInfo);

private:
    QLineEdit *m_pChnEdt;
    QLineEdit *m_pNameEdt;
    vector<ChnDataD>::iterator m_Iter;
    int m_Chn;
    int m_AorD;
    ComtradeInfo *m_pInfo;

public slots:
    void slotBtnOK();
    void slotBtnCancel();
};

#endif // CHANNELDSETDLG_H
