#ifndef CHOOSECHNSHOWDLG_H
#define CHOOSECHNSHOWDLG_H

#include <QDialog>
#include "DrawDefinition.h"
#include <QTableWidget>
#include <QPushButton>
class ChooseChnShowDlg : public QDialog
{
    Q_OBJECT
public:
    explicit ChooseChnShowDlg(ComtradeInfo *pInfo);
private:
    QString m_strType[3];
    QPixmap m_PixMap[3];
    ComtradeInfo *m_pInfo;
    QTableWidget *m_pTableHide;
    QTableWidget *m_pTableShow;
    QList<ChnUnit> m_ChnInfoList;
    void SetTableHide();
    void SetTableShow();
    void GetList();
    void SetList();
public slots:
    void slotBtnShowAll();
    void slotBtnHideAll();
    void slotBtnOK();
    void slotBtnCancel();
    void slotDbHideTable(int row,int column);
    void slotDbShowTable(int row,int column);

signals:
};

#endif // CHOOSECHNSHOWDLG_H
