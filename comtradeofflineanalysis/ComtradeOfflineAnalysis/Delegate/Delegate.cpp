#include "delegate.h"
#include<QComboBox>

ReadOnlyDelege::ReadOnlyDelege(QObject *parent)
{

}
QWidget* ReadOnlyDelege::createEditor(QWidget *parent,const QStyleOptionViewItem &option,const QModelIndex &index) const
{
    Q_UNUSED(parent);
    Q_UNUSED(option);
    Q_UNUSED(index);
    return nullptr;
}

ComboDelegate::ComboDelegate(QStringList& list,QObject *parent)
{
    m_strList = list;
}
QWidget* ComboDelegate::createEditor(QWidget* parent,const QStyleOptionViewItem &option,const QModelIndex &index) const
{
// gDefaultList={QString(tr("Exit")),tr("Investment")};
    QComboBox *pBox = new QComboBox(parent);
    pBox->addItems(m_strList);
    pBox->installEventFilter(const_cast<ComboDelegate*>(this));
    return pBox;
}
void ComboDelegate::setEditorData(QWidget *editor,const QModelIndex& index) const
{
    QString str = index.model()->data(index).toString();
    QComboBox *box = static_cast<QComboBox*>(editor);
    int i = box->findText(str);
    box->setCurrentIndex(i);
}
void ComboDelegate::setModelData(QWidget *editor,QAbstractItemModel *model,const QModelIndex &index) const
{
    QComboBox *pBox = static_cast<QComboBox*>(editor);
    QString str = pBox->currentText();
    model->setData(index,str);
}
void ComboDelegate::updateEditorGeometry(QWidget *editor,const QStyleOptionViewItem &option,const QModelIndex &index) const
{
    editor->setGeometry(option.rect);
}
