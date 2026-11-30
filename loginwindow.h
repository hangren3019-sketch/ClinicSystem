#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QDialog>
#include <QString>

namespace Ui {
class LoginWindow;
}

/**
 * @brief 登录窗口
 *
 * 账号密码取自 User 表，校验通过后 accept()，
 * 主程序再据此构造主窗口。
 */
class LoginWindow : public QDialog
{
    Q_OBJECT

public:
    explicit LoginWindow(QWidget *parent = nullptr);
    ~LoginWindow() override;

    /// 登录成功后的用户姓名（用于状态栏显示）
    QString loggedFullName() const { return m_fullName; }
    /// 登录成功后的用户 ID
    QString loggedUserId() const { return m_userId; }

private slots:
    void onLoginClicked();

private:
    /// 到 User 表里核对账号密码，成功则回填姓名和 ID
    bool checkUser(const QString &username, const QString &password,
                   QString *fullName, QString *userId);

    Ui::LoginWindow *ui;
    QString m_fullName;
    QString m_userId;
};

#endif // LOGINWINDOW_H
