#ifndef CREATEBACKUPDIALOG_H
#define CREATEBACKUPDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QMap>
#include "Database/databasemanager.h"
#include "ConfigWidgets/GlobalSignals.h"

class CreateBackupDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CreateBackupDialog(QWidget* parent = nullptr);
    ~CreateBackupDialog();

    int getCreatedVersionId() const { return m_createdVersionId; }

private slots:
    void onCreateClicked();
    void onCancelClicked();

private:
    void setupUI();
    void loadCurrentStats();

    int m_createdVersionId = -1;

    // UI components
    QLabel* m_timeLabel = nullptr;
    QLabel* m_tableCountLabel = nullptr;
    QLabel* m_rowCountLabel = nullptr;
    QLineEdit* m_descriptionEdit = nullptr;
    QCheckBox* m_protectedCheckBox = nullptr;
    QPushButton* m_createButton = nullptr;
    QPushButton* m_cancelButton = nullptr;
};

#endif // CREATEBACKUPDIALOG_H
