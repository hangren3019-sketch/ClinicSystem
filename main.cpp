#include "database.h"
#include "loginwindow.h"
#include "mainwindow.h"

#include <QApplication>
#include <QMessageBox>
#include <QSqlError>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ClinicSystem"));

    // 加载 Qt 自带的中文翻译，让 QMessageBox 的按钮显示「确定 / 是 / 否」而不是 OK/Yes/No
    QTranslator translator;
    if (translator.load(QStringLiteral("qt_zh_CN"),
                        QCoreApplication::applicationDirPath()
                            + QStringLiteral("/translations"))) {
        app.installTranslator(&translator);
    }

    QString error;

    // ① 连接数据库（失败要有明确提示，不能直接崩）
    if (!Database::instance().open(Database::defaultDbPath(), &error)) {
        QMessageBox::critical(
            nullptr,
            QString::fromUtf8("数据库连接失败"),
            QString::fromUtf8("无法打开数据库文件：\n%1\n\n原因：%2")
                .arg(Database::defaultDbPath(), error));
        return 1;
    }

    // ② 建表（IF NOT EXISTS，重复启动无副作用）
    if (!Database::instance().createTables(&error)) {
        QMessageBox::critical(nullptr,
                              QString::fromUtf8("建表失败"),
                              QString::fromUtf8("初始化表结构失败：\n%1").arg(error));
        return 1;
    }

    // ③ 首次运行才灌演示数据，避免每次启动都重复插入
    if (Database::instance().isEmpty()) {
        if (!Database::instance().insertDemoData(&error)) {
            QMessageBox::critical(nullptr,
                                  QString::fromUtf8("初始化数据失败"),
                                  QString::fromUtf8("写入演示数据失败：\n%1").arg(error));
            return 1;
        }
    }

    // ④ 登录
    LoginWindow login;
    if (login.exec() != QDialog::Accepted)
        return 0;

    // ⑤ 进入主界面
    MainWindow window(login.loggedFullName());
    window.show();

    const int ret = app.exec();
    Database::instance().close();
    return ret;
}
