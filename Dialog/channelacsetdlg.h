#ifndef CHANNELACSETDLG_H
#define CHANNELACSETDLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
class ChannelACSetDlg : public QDialog
{
    Q_OBJECT
public:
    ChannelACSetDlg(int chn,int AorD,ComtradeInfo *pInfo);

private:
    QLineEdit *m_pChnEdt;
    QLineEdit *m_pNameEdt;
    QComboBox *m_pSignalTypeBox;
    QComboBox *m_pChnTypeBox;
    QLineEdit *m_pUnitEdt;
    QLineEdit *m_pFirstEdt;
    QLineEdit *m_pSecEdt;
    vector<ChnDataA>::iterator m_Iter;
    int m_Chn;
    int m_AorD;
    ComtradeInfo *m_pInfo;

public slots:
    void slotBoxSingal(int index);
    void slotBtnOK();
    void slotBtnCancel();
};

#endif // CHANNELACSETDLG_H
