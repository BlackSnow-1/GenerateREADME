#ifndef TRANSFORMERPROTECTIONWIDGET_H
#define TRANSFORMERPROTECTIONWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>

class TransformerProtectionWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TransformerProtectionWidget(QWidget *parent = nullptr);
    void refreshData();

private slots:
    void onSave();

private:
    void setupUI();
    void loadTransformerList();

    QTableWidget *m_tableWidget;
    QPushButton *m_saveButton;
    QLabel *m_infoLabel;

    QList<int> m_componentIds;
};

#endif // TRANSFORMERPROTECTIONWIDGET_H
