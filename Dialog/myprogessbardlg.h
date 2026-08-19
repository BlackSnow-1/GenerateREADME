#ifndef MYPROGESSBARDLG_H
#define MYPROGESSBARDLG_H

#include <QDialog>
#include <QProgressBar>
class MyProgessBarDlg : public QDialog
{
    Q_OBJECT
public:
    MyProgessBarDlg(QString & strTitle);
    QProgressBar *m_pProgBar;
    void closeEvent(QCloseEvent *e);
    void keyPressEvent(QKeyEvent *e);
private:
    bool m_bAsking;
    bool m_finished;
public slots:
    void slotBarVal(int);
signals:
    void stopRead();
};

#endif // MYPROGESSBARDLG_H
