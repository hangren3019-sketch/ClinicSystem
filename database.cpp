#include "database.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>

namespace {
const char *kConnectionName = "clinic_connection";

/// 按出生日期算年龄（用于写入 AGE 字段）
int calcAge(const QString &dob)
{
    const QDate birth = QDate::fromString(dob, "yyyy-MM-dd");
    if (!birth.isValid())
        return 0;

    const QDate today = QDate::currentDate();
    int age = today.year() - birth.year();
    if (today.month() < birth.month()
        || (today.month() == birth.month() && today.day() < birth.day())) {
        --age;
    }
    return age < 0 ? 0 : age;
}
} // namespace

Database &Database::instance()
{
    static Database inst;
    return inst;
}

QString Database::defaultDbPath()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/clinic.db");
}

bool Database::open(const QString &dbPath, QString *error)
{
    if (m_db.isOpen())
        return true;

    // 先确认 Qt 的 SQLite 驱动存在，否则 addDatabase 会得到一个无效连接，
    // 后面 open() 只会给出含糊的 "Driver not loaded"
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        if (error)
            *error = QString::fromUtf8("当前 Qt 安装中没有 QSQLITE 驱动，"
                                       "请检查 plugins/sqldrivers 目录。");
        return false;
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                     QString::fromLatin1(kConnectionName));
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }
    return true;
}

bool Database::createTables(QString *error)
{
    if (!m_db.isOpen()) {
        if (error)
            *error = QString::fromUtf8("数据库尚未打开。");
        return false;
    }

    // 字段与实验指导书给出的 ER 图保持一致：
    // User(ID, FULLNAME, USERNAME, PASSWORD)
    // Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP)
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS User ("
            "  ID       TEXT PRIMARY KEY NOT NULL,"
            "  FULLNAME TEXT NOT NULL,"
            "  USERNAME TEXT NOT NULL UNIQUE,"
            "  PASSWORD TEXT NOT NULL)"),

        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS Patient ("
            "  ID               TEXT PRIMARY KEY NOT NULL,"
            "  ID_CARD          TEXT NOT NULL UNIQUE,"
            "  NAME             TEXT NOT NULL,"
            "  SEX              INTEGER NOT NULL DEFAULT 0,"
            "  DOB              TEXT,"
            "  HEIGHT           REAL DEFAULT 0,"
            "  WEIGHT           REAL DEFAULT 0,"
            "  MOBILEPHONE      TEXT,"
            "  AGE              INTEGER DEFAULT 0,"
            "  CREATEDTIMESTAMP TEXT)")
    };

    for (const QString &sql : statements) {
        QSqlQuery query(m_db);
        if (!query.exec(sql)) {
            if (error)
                *error = query.lastError().text()
                         + QString::fromUtf8("\nSQL: ") + sql;
            return false;
        }
    }
    return true;
}

bool Database::isEmpty()
{
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient")))
        return false;
    if (!query.next())
        return false;
    return query.value(0).toInt() == 0;
}

bool Database::insertDemoData(QString *error)
{
    if (!m_db.isOpen()) {
        if (error)
            *error = QString::fromUtf8("数据库尚未打开。");
        return false;
    }

    if (!m_db.transaction()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }

    // ---------- 登录账号 ----------
    QSqlQuery userQuery(m_db);
    userQuery.prepare(QStringLiteral(
        "INSERT INTO User (ID, FULLNAME, USERNAME, PASSWORD) VALUES (?, ?, ?, ?)"));
    userQuery.addBindValue(QStringLiteral("U0001"));
    userQuery.addBindValue(QString::fromUtf8("杨晓杭"));
    userQuery.addBindValue(QStringLiteral("admin"));
    userQuery.addBindValue(QStringLiteral("123456"));
    if (!userQuery.exec()) {
        if (error)
            *error = userQuery.lastError().text();
        m_db.rollback();
        return false;
    }

    // ---------- 患者记录 ----------
    struct Row {
        const char *id;
        const char *idCard;
        const char *name;
        int sex;          // 0 女 1 男
        const char *dob;
        double height;
        double weight;
        const char *phone;
    };

    const Row rows[] = {
        {"P2026001", "440101199001011234", "陈志明", 1, "1990-01-01", 175.0, 70.5, "13800138001"},
        {"P2026002", "440101199202025678", "李晓芳", 0, "1992-02-02", 162.0, 52.0, "13800138002"},
        {"P2026003", "440101198805053322", "王建国", 1, "1988-05-05", 170.0, 68.0, "13800138003"},
        {"P2026004", "440101199511116688", "赵雨欣", 0, "1995-11-11", 158.5, 48.0, "13800138004"},
        {"P2026005", "440101200003034455", "刘子豪", 1, "2000-03-03", 180.0, 75.0, "13800138005"},
        {"P2026006", "440101197707079977", "周慧兰", 0, "1977-07-07", 160.0, 58.0, "13800138006"},
        {"P2026007", "440101198212125566", "吴国强", 1, "1982-12-12", 172.0, 72.5, "13800138007"},
        {"P2026008", "440101199808081122", "郑小燕", 0, "1998-08-08", 165.0, 55.0, "13800138008"},
    };

    const QString now = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));

    for (const Row &r : rows) {
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral(
            "INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT,"
            " MOBILEPHONE, AGE, CREATEDTIMESTAMP)"
            " VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
        query.addBindValue(QString::fromLatin1(r.id));
        query.addBindValue(QString::fromLatin1(r.idCard));
        query.addBindValue(QString::fromUtf8(r.name));
        query.addBindValue(r.sex);
        query.addBindValue(QString::fromLatin1(r.dob));
        query.addBindValue(r.height);
        query.addBindValue(r.weight);
        query.addBindValue(QString::fromLatin1(r.phone));
        query.addBindValue(calcAge(QString::fromLatin1(r.dob)));
        query.addBindValue(now);

        if (!query.exec()) {
            if (error)
                *error = query.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    if (!m_db.commit()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }
    return true;
}

void Database::close()
{
    if (m_db.isOpen())
        m_db.close();
}
