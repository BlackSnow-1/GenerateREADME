#ifndef GENERATORPROTECTIONWIDGET_H
#define GENERATORPROTECTIONWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>

class GeneratorProtectionWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GeneratorProtectionWidget(QWidget *parent = nullptr);
    void refreshData();

private slots:
    void onSave();

private:
    void setupUI();

    QTableWidget *m_tableWidget;
    QPushButton *m_saveButton;
    QLabel *m_infoLabel;

    QList<int> m_componentIds;
};

#endif // GENERATORPROTECTIONWIDGET_H
