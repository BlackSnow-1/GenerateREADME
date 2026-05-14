#ifndef GLOBALSIGNALS_H
#define GLOBALSIGNALS_H

#include <QObject>

// 全局信号管理器
// 用于模块间通信，特别是配置回滚后通知所有Widget刷新
class GlobalSignals : public QObject
{
    Q_OBJECT

public:
    static GlobalSignals* instance();

signals:
    // 配置已回滚，各模块需要刷新数据
    void configRolledBack();

    // 请求创建备份（在导入操作前触发）
    // description: 备份描述
    // isProtected: 是否保护版本
    // 返回值: true = 继续导入, false = 取消导入
    void requestBackup(const QString& description, bool isProtected);

    // 备份创建完成
    // versionId: 新创建的版本ID，-1表示失败
    void backupCreated(int versionId);

    // 配置数据已更新，通知各Widget刷新
    void dataChanged();

private:
    explicit GlobalSignals(QObject* parent = nullptr) : QObject(parent) {}
    static GlobalSignals* m_instance;
};

// 全局信号访问宏
#define g_Signals GlobalSignals::instance()

#endif // GLOBALSIGNALS_H
