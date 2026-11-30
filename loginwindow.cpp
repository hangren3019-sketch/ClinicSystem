#include "loginwindow.h"
#include "ui_loginwindow.h"

#include "database.h"

#include <QDebug>
#include <QLineEdit>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>

LoginWindow::LoginWindow(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::LoginWindow)
{
    ui->setupUi(this);
    setFixedSize(660, 430);

    // 演示时省得每次手敲账号，回车直接到密码框
    ui->userEdit->setText(QStringLiteral("admin"));
    ui->pwdEdit->setFocus();

    connect(ui->loginButton, &QPushButton::clicked,
            this, &LoginWindow::onLoginClicked);
    connect(ui->pwdEdit, &QLineEdit::returnPressed,
            this, &LoginWindow::onLoginClicked);
    // 用户名框回车 → 跳到密码框
    connect(ui->userEdit, &QLineEdit::returnPressed, this, [this]() {
        ui->pwdEdit->setFocus();
    });
}

LoginWindow::~LoginWindow()
{
    delete ui;
}

void LoginWindow::onLoginClicked()
{
    const QString username = ui->userEdit->text().trimmed();
    const QString password = ui->pwdEdit->text();

    // ★ 空值检查：不能把空账号直接丢给 SQL
    if (username.isEmpty() || password.isEmpty()) {
        ui->tipLabel->setText(QString::fromUtf8("用户名和密码不能为空"));
        return;
    }

    QString fullName;
    QString userId;
    if (!checkUser(username, password, &fullName, &userId)) {
        // ★ 只显示"用户名或密码错误"，不提示是哪一个错，
        //   避免泄露账号是否存在
        ui->tipLabel->setText(QString::fromUtf8("用户名或密码错误"));
        ui->pwdEdit->selectAll();
        ui->pwdEdit->setFocus();
        return;
    }

    m_fullName = fullName;
    m_userId = userId;
    accept();
}

bool LoginWindow::checkUser(const QString &username, const QString &password,
                            QString *fullName, QString *userId)
{
    // ★ 用预处理语句（? 占位符）而不是字符串拼接，
    //   既避免单引号导致 SQL 语法错误，也避免 SQL 注入
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "SELECT ID, FULLNAME FROM User WHERE USERNAME = ? AND PASSWORD = ?"));
    query.addBindValue(username);
    query.addBindValue(password);

    if (!query.exec()) {
        // ★ 查询本身出错（如表不存在、连接断开）要和"密码错"区分开
        QMessageBox::warning(this,
                             QString::fromUtf8("数据库错误"),
                             QString::fromUtf8("查询用户失败：\n%1")
                                 .arg(query.lastError().text()));
        return false;
    }

    if (query.next()) {
        if (userId)
            *userId = query.value(0).toString();
        if (fullName)
            *fullName = query.value(1).toString();
        return true;
    }
    return false;
}
