#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

/**
 * @brief 数据库访问单例
 *
 * 全程序只维护一条 QSQLITE 连接，避免多处 addDatabase 造成
 * "duplicate connection name" 之类的重复连接问题。
 * 建表、灌初始数据、查询都在这里统一入口。
 */
class Database
{
public:
    /// 全局唯一实例
    static Database &instance();

    /// 打开数据库；失败时把原因写入 error
    bool open(const QString &dbPath, QString *error = nullptr);

    /// 当前连接
    QSqlDatabase db() const { return m_db; }
    bool isOpen() const { return m_db.isOpen(); }

    /// 数据库文件默认位置：程序所在目录下的 clinic.db
    static QString defaultDbPath();

    /// 建表（IF NOT EXISTS，可重复调用）
    bool createTables(QString *error = nullptr);

    /// 判断 Patient 表是否为空（空则说明是首次运行，需要灌演示数据）
    bool isEmpty();

    /// 灌入演示数据：1 个登录账号 + 8 条患者记录
    bool insertDemoData(QString *error = nullptr);

    void close();

private:
    Database() {}
    Database(const Database &);
    Database &operator=(const Database &);

    QSqlDatabase m_db;
};

#endif // DATABASE_H
