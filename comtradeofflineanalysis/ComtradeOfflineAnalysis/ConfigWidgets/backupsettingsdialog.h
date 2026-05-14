#ifndef BACKUPSETTINGSDIALOG_H
#define BACKUPSETTINGSDIALOG_H

#include <QDialog>
#include <QSpinBox>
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

    QSpinBox* m_maxVersionsSpinBox = nullptr;
    QCheckBox* m_autoBackupCheckBox = nullptr;
    QPushButton* m_saveButton = nullptr;
    QPushButton* m_cancelButton = nullptr;
};

#endif // BACKUPSETTINGSDIALOG_H
