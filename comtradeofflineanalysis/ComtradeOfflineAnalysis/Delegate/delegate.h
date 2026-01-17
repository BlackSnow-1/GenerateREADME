#ifndef DELEGATE_H
#define DELEGATE_H
#include <QItemDelegate>
#include <QObject>

class ReadOnlyDelege:public QItemDelegate
{
    Q_OBJECT
public:
    ReadOnlyDelege(QObject *parent =0);
    QWidget *createEditor(QWidget *parent,const QStyleOptionViewItem &option,const QModelIndex &index) const;
//    void setEditorData(QWidget *editor,const QModelIndex& index) const;
//    void setModelData(QWidget *editor,QAbstractItemModel *model,const QModelIndex &index) const;
//    void updateEditorGeometry(QWidget *editor,const QStyleOptionViewItem &option,const QModelIndex &index) const;
};

class ComboDelegate : public QItemDelegate
{
    Q_OBJECT
public:
    ComboDelegate(QStringList& list,QObject *parent =0);
    QWidget *createEditor(QWidget *parent,const QStyleOptionViewItem &option,const QModelIndex &index) const;
    void setEditorData(QWidget *editor,const QModelIndex& index) const;
    void setModelData(QWidget *editor,QAbstractItemModel *model,const QModelIndex &index) const;
    void updateEditorGeometry(QWidget *editor,const QStyleOptionViewItem &option,const QModelIndex &index) const;
protected:
    QStringList m_strList;
};

#endif // DELEGATE_H
