#ifndef KAFKAMODULECSVIMPORTHELPER_H
#define KAFKAMODULECSVIMPORTHELPER_H

#include "../Database/databasemanager.h"
#include <QFile>
#include <QHash>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QStringList>
#include <QWidget>
#include <functional>

namespace KafkaModuleCsvImport {

inline QStringList parseCSVLine(const QString& line)
{
    QStringList result;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.length(); ++i) {
        QChar c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.length() && line[i + 1] == '"') {
                current += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            result.append(current);
            current.clear();
        } else {
            current += c;
        }
    }

    result.append(current);
    return result;
}

template <typename Config>
bool safeImport(QWidget* parent,
                const QString& filePath,
                QString& message,
                const QString& moduleTitle,
                const QString& referencedTable,
                int fieldsWithoutId,
                const QList<Config>& existingConfigs,
                const std::function<bool(const QStringList&, bool, int, Config&, QString&)>& parseRow,
                const std::function<bool(const Config&)>& saveConfig,
                const std::function<bool(int)>& deleteConfig,
                const std::function<bool(QString&)>& syncAfterImport)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        message = QString::fromUtf8("无法打开文件。");
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    if (data.startsWith("\xEF\xBB\xBF")) {
        data = data.mid(3);
    } else if (data.startsWith("\xFF\xFE") || data.startsWith("\xFE\xFF")) {
        message = QString::fromUtf8("文件编码不正确，请确保文件为 UTF-8 编码。");
        return false;
    }

    QStringList lines = QString::fromUtf8(data).split('\n');
    if (lines.isEmpty()) {
        message = QString::fromUtf8("文件中没有数据。");
        return false;
    }

    QString firstLine = lines.first().trimmed();
    int dataStartRow = 0;
    bool headerHasId = false;
    if (firstLine.contains(QString::fromUtf8("全局ID")) ||
        firstLine.contains(QString::fromUtf8("通道")) ||
        firstLine.contains(QString::fromUtf8("设备")) ||
        firstLine.contains("Topic")) {
        dataStartRow = 1;
        headerHasId = firstLine.contains(QString::fromUtf8("全局ID"));
    }

    struct ImportRow {
        Config config;
        int sourceLine = 0;
        bool hasId = false;
    };

    QList<ImportRow> importRows;
    for (int i = dataStartRow; i < lines.size(); ++i) {
        QString line = lines[i].trimmed();
        if (line.isEmpty()) {
            continue;
        }

        QStringList fields = parseCSVLine(line);
        bool rowHasId = headerHasId || fields.size() >= fieldsWithoutId + 1;
        int expectedFields = rowHasId ? fieldsWithoutId + 1 : fieldsWithoutId;
        if (fields.size() < expectedFields) {
            message = QString::fromUtf8("第%1行：字段数量不足，期望%2个字段，实际%3个。\n行内容：%4")
                          .arg(i + 1).arg(expectedFields).arg(fields.size()).arg(line.left(100));
            return false;
        }

        ImportRow row;
        row.sourceLine = i + 1;
        row.hasId = rowHasId;
        QString parseError;
        if (!parseRow(fields, rowHasId, row.sourceLine, row.config, parseError)) {
            message = parseError;
            return false;
        }
        row.hasId = row.config.id > 0;
        importRows.append(row);
    }

    if (importRows.isEmpty()) {
        message = QString::fromUtf8("文件中没有有效数据行。");
        return false;
    }

    QHash<int, Config> existingById;
    QHash<QString, int> existingIdByName;
    for (const Config& config : existingConfigs) {
        existingById.insert(config.id, config);
        existingIdByName.insert(config.channelName, config.id);
    }

    QSet<QString> importedNames;
    QSet<QString> importedTopicChannels;
    QSet<int> importedExistingIds;
    int updateCount = 0;
    int insertCount = 0;

    for (ImportRow& row : importRows) {
        if (row.hasId && !existingById.contains(row.config.id)) {
            row.config.id = 0;
            row.hasId = false;
        }

        if (!row.hasId && existingIdByName.contains(row.config.channelName)) {
            row.config.id = existingIdByName.value(row.config.channelName);
            row.hasId = true;
        }

        if (importedNames.contains(row.config.channelName)) {
            message = QString::fromUtf8("第%1行：通道名称“%2”重复。")
                          .arg(row.sourceLine).arg(row.config.channelName);
            return false;
        }
        importedNames.insert(row.config.channelName);

        QString topicKey = QString("%1|%2").arg(row.config.kafkaTopicName).arg(row.config.kafkaChannelNumber);
        if (importedTopicChannels.contains(topicKey)) {
            message = QString::fromUtf8("第%1行：Kafka Topic“%2”+通道号“%3”重复。")
                          .arg(row.sourceLine).arg(row.config.kafkaTopicName).arg(row.config.kafkaChannelNumber);
            return false;
        }
        importedTopicChannels.insert(topicKey);

        if (row.config.id > 0) {
            if (importedExistingIds.contains(row.config.id)) {
                message = QString::fromUtf8("第%1行：全局ID“%2”重复。")
                              .arg(row.sourceLine).arg(row.config.id);
                return false;
            }
            importedExistingIds.insert(row.config.id);
            ++updateCount;
        } else {
            ++insertCount;
        }
    }

    QList<Config> deleteConfigs;
    QList<Config> preservedConfigs;
    for (const Config& config : existingConfigs) {
        if (importedExistingIds.contains(config.id)) {
            continue;
        }

        if (DatabaseManager::instance()->hasReferencesTo(referencedTable, config.id)) {
            preservedConfigs.append(config);
            if (importedNames.contains(config.channelName)) {
                message = QString::fromUtf8("CSV 中存在通道名称“%1”，但同名旧通道全局ID=%2已被引用并将被保留。请保留原全局ID或修改名称后再导入。")
                              .arg(config.channelName).arg(config.id);
                return false;
            }
            QString topicKey = QString("%1|%2").arg(config.kafkaTopicName).arg(config.kafkaChannelNumber);
            if (importedTopicChannels.contains(topicKey)) {
                message = QString::fromUtf8("CSV 中存在 Kafka Topic“%1”+通道号“%2”，但同 Topic 旧通道全局ID=%3已被引用并将被保留。请保留原全局ID或修改 Topic 通道后再导入。")
                              .arg(config.kafkaTopicName).arg(config.kafkaChannelNumber).arg(config.id);
                return false;
            }
        } else {
            deleteConfigs.append(config);
        }
    }

    QStringList preservedExamples;
    for (const Config& config : preservedConfigs) {
        preservedExamples << QString("%1 (ID:%2)").arg(config.channelName).arg(config.id);
        if (preservedExamples.size() >= 10) {
            break;
        }
    }

    QString preview = QString::fromUtf8("即将安全导入 %1：\n\n"
                                        "更新已有通道：%2 条\n"
                                        "新增通道：%3 条\n"
                                        "删除未引用通道：%4 条\n"
                                        "保留已引用通道：%5 条\n\n"
                                        "已引用通道不会删除，以保护母线、线路、发电机、变压器和判据配置的关联关系。")
                          .arg(moduleTitle).arg(updateCount).arg(insertCount)
                          .arg(deleteConfigs.size()).arg(preservedConfigs.size());
    if (!preservedExamples.isEmpty()) {
        preview += QString::fromUtf8("\n\n保留示例：\n%1").arg(preservedExamples.join("\n"));
        if (preservedConfigs.size() > preservedExamples.size()) {
            preview += QString::fromUtf8("\n...");
        }
    }
    preview += QString::fromUtf8("\n\n是否继续安全导入？");

    QMessageBox confirmBox(parent);
    confirmBox.setWindowTitle(QString::fromUtf8("安全导入确认"));
    confirmBox.setText(preview);
    QPushButton* safeImportButton = confirmBox.addButton(QString::fromUtf8("安全导入"), QMessageBox::AcceptRole);
    confirmBox.addButton(QString::fromUtf8("不导入"), QMessageBox::RejectRole);
    confirmBox.setDefaultButton(safeImportButton);
    confirmBox.exec();
    if (confirmBox.clickedButton() != safeImportButton) {
        message.clear();
        return false;
    }

    if (!DatabaseManager::instance()->beginTransaction()) {
        message = QString::fromUtf8("无法启动数据库事务，导入已取消。");
        return false;
    }

    for (const ImportRow& row : importRows) {
        if (row.config.id <= 0 || !existingById.contains(row.config.id)) {
            continue;
        }

        Config tempConfig = existingById.value(row.config.id);
        tempConfig.channelName = QString("__csv_import_tmp_name_%1").arg(row.config.id);
        tempConfig.kafkaTopicName = QString("__csv_import_tmp_topic_%1").arg(row.config.id);
        tempConfig.kafkaChannelNumber = -row.config.id;
        if (!saveConfig(tempConfig)) {
            DatabaseManager::instance()->rollbackTransaction();
            message = QString::fromUtf8("准备更新通道“%1”(ID:%2)失败，导入已回滚。")
                          .arg(existingById.value(row.config.id).channelName).arg(row.config.id);
            return false;
        }
    }

    for (const Config& config : deleteConfigs) {
        if (!deleteConfig(config.id)) {
            DatabaseManager::instance()->rollbackTransaction();
            message = QString::fromUtf8("删除未引用通道“%1”(ID:%2)失败，导入已回滚。")
                          .arg(config.channelName).arg(config.id);
            return false;
        }
    }

    for (const ImportRow& row : importRows) {
        if (!saveConfig(row.config)) {
            DatabaseManager::instance()->rollbackTransaction();
            message = QString::fromUtf8("保存第%1行失败，导入已回滚。请检查是否存在重复的通道名称或 Kafka Topic 通道。")
                          .arg(row.sourceLine);
            return false;
        }
    }

    if (!DatabaseManager::instance()->commitTransaction()) {
        DatabaseManager::instance()->rollbackTransaction();
        message = QString::fromUtf8("提交数据库事务失败，导入已取消。");
        return false;
    }

    QString syncWarning;
    if (!syncAfterImport(syncWarning) && syncWarning.isEmpty()) {
        syncWarning = QString::fromUtf8("基础通道或判据同步失败，请手动刷新并保存相关配置。");
    }

    message = QString::fromUtf8("安全导入完成：\n\n更新：%1 条\n新增：%2 条\n删除：%3 条\n保留已引用：%4 条")
                  .arg(updateCount).arg(insertCount).arg(deleteConfigs.size()).arg(preservedConfigs.size());
    if (!syncWarning.isEmpty()) {
        message += QString::fromUtf8("\n\n警告：%1").arg(syncWarning);
    }

    return true;
}

} // namespace KafkaModuleCsvImport

#endif // KAFKAMODULECSVIMPORTHELPER_H
