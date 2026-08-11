#ifndef VERSIONMANAGERDIALOG_H
#define VERSIONMANAGERDIALOG_H

#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QMouseEvent>
#include "Database/databasemanager.h"
#include "ConfigWidgets/GlobalSignals.h"
#include "RealTimeModule/RealTimeDataClient.h"
#include "WebsocketManager/websocketmanager.h"
#include <QPointer>

class VersionManagerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit VersionManagerDialog(QWidget* parent = nullptr);
    ~VersionManagerDialog();

    void setRealTimeDataClient(const QPointer<RealTimeDataClient> &client);

protected:
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private slots:
    void onRollbackClicked();
    void onProtectClicked();
    void onDeleteClicked();
    void onTableSelectionChanged();
    void onCloseClicked();

private:
    void setupUI();
    void loadVersions();
    void updateButtonStates();
    QString formatFileSize(int size) const;
    void showPreviewForCurrentRow();
    void sendRollbackNotification() const;

    QTableWidget* m_tableWidget = nullptr;
    QPushButton* m_rollbackButton = nullptr;
    QPushButton* m_protectButton = nullptr;
    QPushButton* m_deleteButton = nullptr;
    QPushButton* m_closeButton = nullptr;
    QLabel* m_statusLabel = nullptr;

    int m_selectedVersionId = -1;
    RealTimeDataClient* m_realTimeClient = nullptr;
};

#endif // VERSIONMANAGERDIALOG_H
