#include "primarycomponentwidget.h"
#include "busconfigdialog.h"
#include "lineconfigdialog.h"
#include "generatorconfigdialog.h"
#include "excitervconfigdialog.h"
#include "transformerconfigdialog.h"
#include <QIcon>
#include <QPixmap>
#include <QPainter>

namespace {

bool syncRelatedJudgmentConfigs(const QString &componentType, QWidget *parent)
{
    bool ok = true;
    QString warningName;

    if (componentType == QStringLiteral("母线")) {
        ok = DatabaseManager::instance()->syncBusJudgmentConfigs();
        warningName = QStringLiteral("母线判据");
    } else if (componentType == QStringLiteral("线路")) {
        ok = DatabaseManager::instance()->syncLineJudgmentConfigs();
        warningName = QStringLiteral("线路判据");
    } else if (componentType == QStringLiteral("变压器")) {
        ok = DatabaseManager::instance()->syncTransformerJudgmentConfigs();
        warningName = QStringLiteral("变压器判据");
    } else if (componentType == QStringLiteral("发电机")) {
        ok = DatabaseManager::instance()->syncGeneratorJudgmentConfigs();
        warningName = QStringLiteral("发电机判据");
    } else if (componentType == QStringLiteral("励磁机")) {
        ok = DatabaseManager::instance()->syncExciterJudgmentConfigs();
        warningName = QStringLiteral("励磁机判据");
    } else {
        return true;
    }

    if (!ok) {
        QMessageBox::warning(parent, QStringLiteral("警告"),
                             QStringLiteral("%1同步失败！一次元件配置已保存，请进入对应判据配置界面手动保存。").arg(warningName));
    }

    return ok;
}

}

PrimaryComponentWidget::PrimaryComponentWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadComponents();
}

void PrimaryComponentWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // 表格
    m_tableView = new QTableView(this);
    m_model = new QStandardItemModel(this);
    m_model->setHorizontalHeaderLabels(QStringList() << "全局ID" << "元件类型" << "名称" << "备注");
    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableView->setContextMenuPolicy(Qt::CustomContextMenu);

    // 列宽：全局ID较窄，元件类型适中，名称最宽，备注次之
    m_tableView->setColumnWidth(0, 80);   // 全局ID
    m_tableView->setColumnWidth(1, 100);  // 元件类型
    m_tableView->setColumnWidth(2, 250);  // 名称
    m_tableView->setColumnWidth(3, 200);  // 备注
    m_tableView->horizontalHeader()->setStretchLastSection(false);

    // 表头样式 - 文字加粗
    m_tableView->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { font-weight: bold; padding: 4px; }"
    );
    connect(m_tableView, &QTableView::customContextMenuRequested,
            this, &PrimaryComponentWidget::onCustomContextMenu);

    // 按钮
    QWidget *buttonWidget = new QWidget(this);
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    m_deleteButton = new QPushButton("删除", this);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_deleteButton);

    connect(m_deleteButton, &QPushButton::clicked, this, &PrimaryComponentWidget::onDeleteClicked);
    connect(m_tableView, &QTableView::doubleClicked, this, &PrimaryComponentWidget::onTableDoubleClicked);
    mainLayout->addWidget(m_tableView);
    mainLayout->addWidget(buttonWidget);
}

void PrimaryComponentWidget::loadComponents()
{
    if (!DatabaseManager::instance()->isInitialized()) {
            QMessageBox::warning(this, "错误", "数据库未初始化，无法加载数据！");
            return;
        }
    m_model->removeRows(0, m_model->rowCount());
    QList<QVariantMap> components = DatabaseManager::instance()->getAllPrimaryComponents();
    for (const auto& comp : components) {
        int row = m_model->rowCount();
        m_model->insertRow(row);
        m_model->setItem(row, 0, new QStandardItem(comp["id"].toString()));
        m_model->setItem(row, 1, new QStandardItem(comp["type"].toString()));
        m_model->setItem(row, 2, new QStandardItem(comp["name"].toString()));
        m_model->setItem(row, 3, new QStandardItem(comp["remark"].toString()));
    }
}

void PrimaryComponentWidget::onCustomContextMenu(const QPoint &pos)
{
    QMenu menu;

    // 创建简单图标
    QPixmap busPix(24, 24); busPix.fill(Qt::transparent);
    QPainter busP(&busPix); busP.setRenderHint(QPainter::Antialiasing);
    busP.setPen(QPen(QColor("#2196F3"), 3)); busP.drawLine(4, 12, 20, 12); busP.drawLine(6, 6, 6, 18); busP.drawLine(18, 6, 18, 18);

    QPixmap linePix(24, 24); linePix.fill(Qt::transparent);
    QPainter lineP(&linePix); lineP.setRenderHint(QPainter::Antialiasing);
    lineP.setPen(QPen(QColor("#4CAF50"), 2));
    lineP.drawLine(2, 12, 7, 6); lineP.drawLine(7, 6, 12, 18); lineP.drawLine(12, 18, 17, 6); lineP.drawLine(17, 6, 22, 12);

    QPixmap transPix(24, 24); transPix.fill(Qt::transparent);
    QPainter transP(&transPix); transP.setRenderHint(QPainter::Antialiasing);
    transP.setPen(QPen(QColor("#FF9800"), 2));
    transP.drawRect(7, 5, 10, 14); transP.drawLine(4, 10, 7, 10); transP.drawLine(17, 10, 20, 10); transP.drawLine(4, 14, 7, 14); transP.drawLine(17, 14, 20, 14);

    QPixmap genPix(24, 24); genPix.fill(Qt::transparent);
    QPainter genP(&genPix); genP.setRenderHint(QPainter::Antialiasing);
    genP.setPen(QPen(QColor("#9C27B0"), 2));
    genP.drawEllipse(6, 6, 12, 12); genP.drawLine(18, 12, 22, 12);

    QPixmap excPix(24, 24); excPix.fill(Qt::transparent);
    QPainter excP(&excPix); excP.setRenderHint(QPainter::Antialiasing);
    excP.setPen(QPen(QColor("#E91E63"), 2));
    excP.drawEllipse(6, 6, 12, 12); excP.drawEllipse(10, 10, 4, 4);
    excP.drawLine(12, 6, 12, 3); excP.drawLine(12, 18, 12, 21); excP.drawLine(6, 12, 3, 12); excP.drawLine(18, 12, 21, 12);

    QPixmap deletePix(24, 24); deletePix.fill(Qt::transparent);
    QPainter delP(&deletePix); delP.setRenderHint(QPainter::Antialiasing);
    delP.setPen(QPen(QColor("#F44336"), 2));
    delP.drawLine(7, 7, 17, 17); delP.drawLine(17, 7, 7, 17);

    QAction *addBus = menu.addAction(QIcon(busPix), "添加母线");
    QAction *addLine = menu.addAction(QIcon(linePix), "添加线路");
    QAction *addTransformerTwo = menu.addAction(QIcon(transPix), "添加变压器");
    QAction *addGenerator = menu.addAction(QIcon(genPix), "添加发电机");
    QAction *addExciter = menu.addAction(QIcon(excPix), "添加励磁机");
    menu.addSeparator();
    QAction *deleteAction = menu.addAction(QIcon(deletePix), "删除");

    QAction *selectedAction = menu.exec(m_tableView->viewport()->mapToGlobal(pos));
    if (selectedAction == addBus) {
        onAddBus();
    } else if (selectedAction == addLine) {
        onAddLine();
    } else if (selectedAction == addTransformerTwo) {
        onAddTransformerTwoWinding();
    } else if (selectedAction == addGenerator) {
        onAddGenerator();
    } else if (selectedAction == addExciter) {
        onAddExciter();
    } else if (selectedAction == deleteAction) {
        onDeleteClicked();
    }
}

void PrimaryComponentWidget::onAddBus()
{
    BusConfigDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        QVariantMap busData = dialog.getData();
        // 插入一次元件表
        QVariantMap component;
        component["type"] = "母线";
        component["name"] = busData["busName"];
        component["remark"] = "";
        if (DatabaseManager::instance()->savePrimaryComponent(component)) {
            // 获取刚插入的id
            int componentId = component["id"].toInt();
            if (componentId <= 0) {
                // 从数据库重新获取
                QSqlQuery query;
                query.exec("SELECT last_insert_rowid()");
                if (query.next()) componentId = query.value(0).toInt();
            }
            // 插入母线配置表
            busData["component_id"] = componentId;
            if (DatabaseManager::instance()->saveBusConfig(busData)) {
                const bool synced = syncRelatedJudgmentConfigs(component["type"].toString(), this);
                loadComponents();
                if (synced) {
                    QMessageBox::information(this, "提示", "母线添加成功！");
                }
                emit dataChanged();
            } else {
                // 如果母线配置失败，删除刚才插入的一次元件记录
                DatabaseManager::instance()->deletePrimaryComponent(componentId);
                QMessageBox::warning(this, "警告", "母线配置保存失败！");
            }
        } else {
            QMessageBox::warning(this, "警告", "一次元件保存失败！");
        }
    }
}

void PrimaryComponentWidget::onAddLine()
{
    LineConfigDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        QVariantMap lineData = dialog.getData();
        // 插入一次元件表
        QVariantMap component;
        component["type"] = "线路";
        component["name"] = lineData["lineName"];
        component["remark"] = "";
        if (DatabaseManager::instance()->savePrimaryComponent(component)) {
            int componentId = component["id"].toInt();
            if (componentId <= 0) {
                QSqlQuery query;
                query.exec("SELECT last_insert_rowid()");
                if (query.next()) componentId = query.value(0).toInt();
            }
            lineData["component_id"] = componentId;
            if (DatabaseManager::instance()->saveLineConfig(lineData)) {
                const bool synced = syncRelatedJudgmentConfigs(component["type"].toString(), this);
                loadComponents();
                if (synced) {
                    QMessageBox::information(this, "提示", "线路添加成功！");
                }
                emit dataChanged();
            } else {
                DatabaseManager::instance()->deletePrimaryComponent(componentId);
                QMessageBox::warning(this, "警告", "线路配置保存失败！");
            }
        } else {
            QMessageBox::warning(this, "警告", "一次元件保存失败！");
        }
    }
}

void PrimaryComponentWidget::onAddTransformerTwoWinding()
{
    TransformerConfigDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        QVariantMap transData = dialog.getData();
        QVariantMap component;
        component["type"] = "变压器";
        component["name"] = transData["name"];
        component["remark"] = transData["winding_type"];
        if (DatabaseManager::instance()->savePrimaryComponent(component)) {
            int componentId = component["id"].toInt();
            if (componentId <= 0) {
                QSqlQuery query;
                query.exec("SELECT last_insert_rowid()");
                if (query.next()) componentId = query.value(0).toInt();
            }
            transData["component_id"] = componentId;
            if (DatabaseManager::instance()->saveTransformerConfig(transData)) {
                const bool synced = syncRelatedJudgmentConfigs(component["type"].toString(), this);
                loadComponents();
                if (synced) {
                    QMessageBox::information(this, "提示", "变压器添加成功！");
                }
                emit dataChanged();
            } else {
                DatabaseManager::instance()->deletePrimaryComponent(componentId);
                QMessageBox::warning(this, "警告", "变压器配置保存失败！");
            }
        } else {
            QMessageBox::warning(this, "警告", "一次元件保存失败！");
        }
    }
}

void PrimaryComponentWidget::onAddTransformerThreeWinding()
{
    QMessageBox::information(this, "提示", "变压器（三卷变）功能待开发");
}

void PrimaryComponentWidget::onAddGenerator()
{
    GeneratorConfigDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        QVariantMap genData = dialog.getData();
        QVariantMap component;
        component["type"] = "发电机";
        component["name"] = genData["name"];
        component["remark"] = "";
        if (DatabaseManager::instance()->savePrimaryComponent(component)) {
            int componentId = component["id"].toInt();
            if (componentId <= 0) {
                QSqlQuery query;
                query.exec("SELECT last_insert_rowid()");
                if (query.next()) componentId = query.value(0).toInt();
            }
            genData["component_id"] = componentId;
            if (DatabaseManager::instance()->saveGeneratorConfig(genData)) {
                const bool synced = syncRelatedJudgmentConfigs(component["type"].toString(), this);
                loadComponents();
                if (synced) {
                    QMessageBox::information(this, "提示", "发电机添加成功！");
                }
                emit dataChanged();
            } else {
                DatabaseManager::instance()->deletePrimaryComponent(componentId);
                QMessageBox::warning(this, "警告", "发电机配置保存失败！");
            }
        } else {
            QMessageBox::warning(this, "警告", "一次元件保存失败！");
        }
    }
}

void PrimaryComponentWidget::onAddExciter()
{
    ExciterConfigDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        QVariantMap exciterData = dialog.getData();
        QVariantMap component;
        component["type"] = "励磁机";
        component["name"] = exciterData["name"];
        component["remark"] = "";
        if (DatabaseManager::instance()->savePrimaryComponent(component)) {
            int componentId = component["id"].toInt();
            if (componentId <= 0) {
                QSqlQuery query;
                query.exec("SELECT last_insert_rowid()");
                if (query.next()) componentId = query.value(0).toInt();
            }
            exciterData["component_id"] = componentId;
            if (DatabaseManager::instance()->saveExciterConfig(exciterData)) {
                const bool synced = syncRelatedJudgmentConfigs(component["type"].toString(), this);
                loadComponents();
                if (synced) {
                    QMessageBox::information(this, "提示", "励磁机添加成功！");
                }
                emit dataChanged();
            } else {
                DatabaseManager::instance()->deletePrimaryComponent(componentId);
                QMessageBox::warning(this, "警告", "励磁机配置保存失败！");
            }
        } else {
            QMessageBox::warning(this, "警告", "一次元件保存失败！");
        }
    }
}

void PrimaryComponentWidget::onDeleteClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::warning(this, "警告", "请选择要删除的记录！");
        return;
    }
    int row = selected.first().row();
    int id = m_model->item(row, 0)->text().toInt();
    QString name = m_model->item(row, 2)->text();
    int result = QMessageBox::question(this, "确认删除",
                                       QString("确定要删除元件 '%1' 吗？").arg(name),
                                       QMessageBox::Yes | QMessageBox::No);
    if (result == QMessageBox::Yes) {
        if (DatabaseManager::instance()->deletePrimaryComponent(id)) {
            loadComponents();
            QMessageBox::information(this, "提示", "删除成功！");
            emit dataChanged();
        } else {
            QMessageBox::warning(this, "警告", "删除失败！");
        }
    }
}

void PrimaryComponentWidget::onTableDoubleClicked(const QModelIndex &index)
{
    int row = index.row();
    if (row < 0) return;

    int id = m_model->item(row, 0)->text().toInt();
    QString type = m_model->item(row, 1)->text();
    QString name = m_model->item(row, 2)->text();

    if (type == "母线") {
        // 加载母线配置
        QVariantMap busConfig = DatabaseManager::instance()->loadBusConfig(id);
        if (busConfig.isEmpty()) {
            QMessageBox::warning(this, "警告", "未找到母线配置数据！");
            return;
        }

        BusConfigDialog dialog(this);
        dialog.setData(busConfig);  // 填充数据
        if (dialog.exec() == QDialog::Accepted) {
            // 获取编辑后的数据
            QVariantMap updatedData = dialog.getData();
            updatedData["component_id"] = id;  // 确保关联正确
            updatedData["id"] = busConfig["id"]; // 保留配置表自身的id

            if (DatabaseManager::instance()->saveBusConfig(updatedData)) {
                const bool synced = syncRelatedJudgmentConfigs(type, this);
                loadComponents(); // 刷新列表
                if (synced) {
                    QMessageBox::information(this, "提示", "母线修改成功！");
                }
                emit dataChanged();
            } else {
                QMessageBox::warning(this, "警告", "母线修改失败！");
            }
        }
    }
    else if (type == "线路") {
        // 加载线路配置
        QVariantMap lineConfig = DatabaseManager::instance()->loadLineConfig(id);
        if (lineConfig.isEmpty()) {
            QMessageBox::warning(this, "警告", "未找到线路配置数据！");
            return;
        }

        LineConfigDialog dialog(this);
        dialog.setData(lineConfig);
        if (dialog.exec() == QDialog::Accepted) {
            QVariantMap updatedData = dialog.getData();
            updatedData["component_id"] = id;
            updatedData["id"] = lineConfig["id"];

            if (DatabaseManager::instance()->saveLineConfig(updatedData)) {
                const bool synced = syncRelatedJudgmentConfigs(type, this);
                loadComponents();
                if (synced) {
                    QMessageBox::information(this, "提示", "线路修改成功！");
                }
                emit dataChanged();
            } else {
                QMessageBox::warning(this, "警告", "线路修改失败！");
            }
        }
    }
    else if (type == "变压器") {
            QVariantMap config = DatabaseManager::instance()->loadTransformerConfig(id);
            if (config.isEmpty()) {
                QMessageBox::warning(this, "警告", "未找到变压器配置数据！");
                return;
            }
            TransformerConfigDialog dialog(this);
            dialog.setData(config);
            if (dialog.exec() == QDialog::Accepted) {
                QVariantMap updatedData = dialog.getData();
                updatedData["component_id"] = id;
                updatedData["id"] = config["id"];
                // 更新一次元件表的备注（绕组类型）
                QVariantMap component;
                component["id"] = id;
                component["type"] = "变压器";
                component["name"] = updatedData["name"];
                component["remark"] = updatedData["winding_type"];
                DatabaseManager::instance()->savePrimaryComponent(component);
                if (DatabaseManager::instance()->saveTransformerConfig(updatedData)) {
                    const bool synced = syncRelatedJudgmentConfigs(type, this);
                    loadComponents();
                    if (synced) {
                        QMessageBox::information(this, "提示", "变压器修改成功！");
                    }
                    emit dataChanged();
                } else {
                    QMessageBox::warning(this, "警告", "变压器修改失败！");
                }
            }
        }
    else if (type == "发电机") {
        QVariantMap genConfig = DatabaseManager::instance()->loadGeneratorConfig(id);
        if (genConfig.isEmpty()) {
            QMessageBox::warning(this, "警告", "未找到发电机配置数据！");
            return;
        }
        GeneratorConfigDialog dialog(this);
        dialog.setData(genConfig);
        if (dialog.exec() == QDialog::Accepted) {
            QVariantMap updatedData = dialog.getData();
            updatedData["component_id"] = id;
            updatedData["id"] = genConfig["id"];
            if (DatabaseManager::instance()->saveGeneratorConfig(updatedData)) {
                const bool synced = syncRelatedJudgmentConfigs(type, this);
                loadComponents();
                if (synced) {
                    QMessageBox::information(this, "提示", "发电机修改成功！");
                }
                emit dataChanged();
            } else {
                QMessageBox::warning(this, "警告", "发电机修改失败！");
            }
        }
    }

    else if (type == "励磁机") {
        QVariantMap exciterConfig = DatabaseManager::instance()->loadExciterConfig(id);
        if (exciterConfig.isEmpty()) {
            QMessageBox::warning(this, "警告", "未找到励磁机配置数据！");
            return;
        }

        ExciterConfigDialog dialog(this);
        dialog.setData(exciterConfig);
        if (dialog.exec() == QDialog::Accepted) {
            QVariantMap updatedData = dialog.getData();
            updatedData["component_id"] = id;
            updatedData["id"] = exciterConfig["id"];

            if (DatabaseManager::instance()->saveExciterConfig(updatedData)) {
                const bool synced = syncRelatedJudgmentConfigs(type, this);
                loadComponents();
                if (synced) {
                    QMessageBox::information(this, "提示", "励磁机修改成功！");
                }
                emit dataChanged();
            } else {
                QMessageBox::warning(this, "警告", "励磁机修改失败！");
            }
        }
    }
    else {
        // 其他类型暂未实现
        QMessageBox::information(this, "提示", QString("编辑%1功能待开发").arg(type));
    }
}
