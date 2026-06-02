#ifndef BACKUPSETTINGSDIALOG_H
#define BACKUPSETTINGSDIALOG_H

#include <QDialog>
#include <QCheckBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QIntValidator>
#include "Database/databasemanager.h"

class BackupSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BackupSettingsDialog(QWidget* parent = nullptr);
    ~BackupSettingsDialog();

private slots:
    void onSaveClicked();
    void onCancelClicked();

private:
    void setupUI();
    void loadSettings();

    QCheckBox* m_autoBackupCheckBox = nullptr;
    QPushButton* m_saveButton = nullptr;
    QPushButton* m_cancelButton = nullptr;
};

#endif // BACKUPSETTINGSDIALOG_H
