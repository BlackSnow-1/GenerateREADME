#ifndef STATUSITEM_H
#define STATUSITEM_H

#include <QWidget>
#include <QLabel>
class StatusItem : public QWidget
{
    Q_OBJECT
public:
    explicit StatusItem(QWidget *parent = nullptr);
    void SetStatus(int);//1 uper -1 lower
    void SetData(QString&);
private:
    QLabel *m_pPic;
    QLabel *m_pData;

signals:

};

#endif // STATUSITEM_H
