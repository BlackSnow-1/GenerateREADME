#ifndef EXCITERPROTECTIONWIDGET_H
#define EXCITERPROTECTIONWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>

class ExciterProtectionWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ExciterProtectionWidget(QWidget *parent = nullptr);
    void refreshData();

private slots:
    void onSave();

private:
    void setupUI();
    void loadExciterList();

    QTableWidget *m_tableWidget;
    QPushButton *m_saveButton;
    QLabel *m_infoLabel;

    QList<int> m_componentIds;
};

#endif // EXCITERPROTECTIONWIDGET_H
