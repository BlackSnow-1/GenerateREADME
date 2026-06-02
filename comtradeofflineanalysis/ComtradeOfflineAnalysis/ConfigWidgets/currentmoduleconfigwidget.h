// ==================== currentmoduleconfigwidget.h ====================
#ifndef CURRENTMODULECONFIGWIDGET_H
#define CURRENTMODULECONFIGWIDGET_H

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QTextStream>
#include <QFile>
#include <QCoreApplication>
#include <QStringList>
#include <QMenu>
#include <QAction>
#include <QPixmap>
#include <QPainter>
#include "../Database/databasemanager.h"

class CurrentModuleConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CurrentModuleConfigWidget(QWidget *parent = nullptr);
    void refreshData();

private slots:
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onExportClicked();
    void onImportClicked();
    void onTableDoubleClicked(const QModelIndex &index);
    void onContextMenuRequested(const QPoint &pos);

private:
    void setupUI();
    void loadConfigs();
    void showEditDialog(const CurrentModuleChannelConfig& config = CurrentModuleChannelConfig());
    bool validateConfig(const CurrentModuleChannelConfig& config);
    bool exportToCSV(const QString& filePath);
    bool importFromCSV(const QString& filePath, QString& errorMsg);
    bool validateImportData(const QList<QStringList>& data, QString& errorMsg);
    QString escapeCSV(const QString& value);
    QStringList parseCSVLine(const QString& line);

private:
    QTableView *m_tableView = nullptr;
    QStandardItemModel *m_model = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QPushButton *m_exportButton = nullptr;
    QPushButton *m_importButton = nullptr;
};

#endif // CURRENTMODULECONFIGWIDGET_H
