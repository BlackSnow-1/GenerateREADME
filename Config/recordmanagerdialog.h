#ifndef RECORDMANAGERDIALOG_H
#define RECORDMANAGERDIALOG_H

#include <QDialog>
#include <QTableWidget>
#include <QDateTimeEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLineEdit>
#include <QTabWidget>

class RecordManagerDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RecordManagerDialog(QWidget *parent = nullptr);

private slots:
    void refreshTransient();
    void refreshSteady();
    void onOpenFile();
    void onDeleteFile();

private:
    void setupUI();
    void loadRecords(bool isTransient);

    QTabWidget *m_tabWidget;
    QTableWidget *m_tableTransient;
    QTableWidget *m_tableSteady;

    QDateTimeEdit *m_startTimeTransient;
    QDateTimeEdit *m_endTimeTransient;
    QComboBox *m_triggerTypeCombo;
    QLineEdit *m_nameFilter;

    QDateTimeEdit *m_startTimeSteady;
    QDateTimeEdit *m_endTimeSteady;
};

// 全局辅助函数声明
QDateTime parseComtradeTime(const QString &timeStr);

#endif // RECORDMANAGERDIALOG_H
