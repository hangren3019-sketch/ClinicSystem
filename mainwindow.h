#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QSqlTableModel;

namespace Ui {
class MainWindow;
}

/**
 * @brief 主窗口
 *
 * 用 QStackedWidget 承载两个页面：
 *   pageWelcome —— 三宫格功能入口
 *   pagePatient —— 患者信息管理（QSqlTableModel + QTableView）
 * 顶部 QToolBar 的「返回」在各个页面之间导航。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(const QString &userFullName, QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onBackClicked();          // 返回欢迎页
    void onPatientClicked();       // 进入患者管理页
    void onSearchClicked();        // 按关键字过滤记录
    void onResetClicked();         // 清空条件，显示全部
    void onAddClicked();           // 新增患者
    void onDeleteClicked();        // 删除选中患者
    void onModifyClicked();        // 修改选中患者
    void onUnsupportedClicked();   // 科室 / 医生管理（选做项，未实现）

private:
    void setupPatientModel();      // 挂模型、设表头、设代理
    void showWelcomePage();
    void showPatientPage();
    void reloadAll();              // 清条件并重新查询

    int currentRow() const;        // 当前选中行，无效返回 -1
    bool existsValue(const QString &column, const QString &value,
                     const QString &excludeId = QString()) const;

    Ui::MainWindow *ui;
    QSqlTableModel *m_model = nullptr;
    QString m_userFullName;
};

#endif // MAINWINDOW_H
