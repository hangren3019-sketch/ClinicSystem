#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "database.h"
#include "patientdialog.h"

#include <QAction>
#include <QDebug>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QStyledItemDelegate>

namespace {

/**
 * @brief 性别列的自定义代理
 *
 * 数据库里 SEX 存 0/1（与 ER 图一致），界面上要显示「男 / 女」，
 * 所以在代理里做一层值到文字的转换，避免污染模型数据。
 */
class SexDelegate : public QStyledItemDelegate
{
public:
    explicit SexDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent) {}

    QString displayText(const QVariant &value, const QLocale &) const override
    {
        return value.toInt() == 1 ? QString::fromUtf8("男")
                                  : QString::fromUtf8("女");
    }
};

} // namespace

MainWindow::MainWindow(const QString &userFullName, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_userFullName(userFullName)
{
    ui->setupUi(this);
    resize(1080, 560);

    setupPatientModel();

    // ★ 题目要求：界面上要有开发者的学号和姓名
    QLabel *authorLabel = new QLabel(QString::fromUtf8("2024414300120  杨晓杭"), this);
    ui->statusBar->addPermanentWidget(authorLabel);
    ui->statusBar->showMessage(QString::fromUtf8("当前用户：%1").arg(m_userFullName));

    // ---- 导航 ----
    connect(ui->actionBack, &QAction::triggered, this, &MainWindow::onBackClicked);
    connect(ui->btnPatient, &QPushButton::clicked, this, &MainWindow::onPatientClicked);
    connect(ui->btnDepartment, &QPushButton::clicked, this, &MainWindow::onUnsupportedClicked);
    connect(ui->btnDoctor, &QPushButton::clicked, this, &MainWindow::onUnsupportedClicked);

    // ---- 患者管理 ----
    connect(ui->btnSearch, &QPushButton::clicked, this, &MainWindow::onSearchClicked);
    connect(ui->searchEdit, &QLineEdit::returnPressed, this, &MainWindow::onSearchClicked);
    connect(ui->btnReset, &QPushButton::clicked, this, &MainWindow::onResetClicked);
    connect(ui->btnAdd, &QPushButton::clicked, this, &MainWindow::onAddClicked);
    connect(ui->btnDelete, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
    connect(ui->btnModify, &QPushButton::clicked, this, &MainWindow::onModifyClicked);
    connect(ui->tableView, &QTableView::doubleClicked, this, &MainWindow::onModifyClicked);

    showWelcomePage();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupPatientModel()
{
    // ★ QSqlTableModel 直接绑定一张表，负责 SQL 的增删改查，
    //   界面端 QTableView 只负责展示，这就是 Model/View 的分离
    m_model = new QSqlTableModel(this, Database::instance().db());
    m_model->setTable(QStringLiteral("Patient"));
    // 手动提交：所有改动先放缓冲区，submitAll() 时一次性写库，
    // 出错可以整体回滚，保证数据一致
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setSort(0, Qt::AscendingOrder);
    m_model->select();

    // 注意：列标题必须按建表字段的真实顺序写
    // 0=ID 1=ID_CARD 2=NAME 3=SEX 4=DOB 5=HEIGHT 6=WEIGHT 7=MOBILEPHONE 8=AGE 9=CREATEDTIMESTAMP
    const char *headers[] = {
        "编号", "身份证号", "姓名", "性别", "出生日期",
        "身高(cm)", "体重(kg)", "手机号", "年龄", "创建时间"
    };
    for (int i = 0; i < 10; ++i) {
        m_model->setHeaderData(i, Qt::Horizontal, QString::fromUtf8(headers[i]));
    }

    ui->tableView->setModel(m_model);
    ui->tableView->setItemDelegateForColumn(3, new SexDelegate(ui->tableView));

    // 创建时间只在数据库里保留，界面上不显示，避免列太挤
    ui->tableView->setColumnHidden(9, true);

    ui->tableView->setColumnWidth(0, 105);
    ui->tableView->setColumnWidth(1, 230);
    ui->tableView->setColumnWidth(2, 85);
    ui->tableView->setColumnWidth(3, 60);
    ui->tableView->setColumnWidth(4, 115);
    ui->tableView->setColumnWidth(5, 90);
    ui->tableView->setColumnWidth(6, 90);
    ui->tableView->setColumnWidth(7, 140);
    ui->tableView->setColumnWidth(8, 65);
    ui->tableView->horizontalHeader()->setStretchLastSection(false);
}

void MainWindow::showWelcomePage()
{
    ui->stackedWidget->setCurrentWidget(ui->pageWelcome);
    ui->titleLabel->setText(QString::fromUtf8("欢迎"));
    ui->actionBack->setEnabled(false);
}

void MainWindow::showPatientPage()
{
    ui->stackedWidget->setCurrentWidget(ui->pagePatient);
    ui->titleLabel->setText(QString::fromUtf8("患者管理"));
    ui->actionBack->setEnabled(true);
}

void MainWindow::onBackClicked()
{
    showWelcomePage();
}

void MainWindow::onPatientClicked()
{
    showPatientPage();
    reloadAll();
}

void MainWindow::onUnsupportedClicked()
{
    QMessageBox::information(
        this,
        QString::fromUtf8("提示"),
        QString::fromUtf8("医生管理、科室管理属于本次实验的选做内容，\n"
                          "本次仅完成必做部分，故未实现。"));
}

void MainWindow::reloadAll()
{
    ui->searchEdit->clear();
    m_model->setFilter(QString());
    m_model->select();
    ui->statusBar->showMessage(
        QString::fromUtf8("共 %1 条患者记录").arg(m_model->rowCount()), 4000);
}

void MainWindow::onResetClicked()
{
    reloadAll();
}

void MainWindow::onSearchClicked()
{
    const QString keyword = ui->searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        reloadAll();
        return;
    }

    // ★ 单引号要转义成两个单引号，否则用户输入 O'Brien 这类内容会让 SQL 语法出错
    QString safe = keyword;
    safe.replace(QStringLiteral("'"), QStringLiteral("''"));

    const QString pattern = QStringLiteral("%") + safe + QStringLiteral("%");
    m_model->setFilter(
        QStringLiteral("ID LIKE '%1' OR NAME LIKE '%1'"
                       " OR ID_CARD LIKE '%1' OR MOBILEPHONE LIKE '%1'")
            .arg(pattern));
    m_model->select();

    if (m_model->rowCount() == 0) {
        // ★ 查询无结果时明确告诉用户，而不是留一张空表让人猜
        ui->statusBar->showMessage(
            QString::fromUtf8("没有找到与 “%1” 匹配的患者记录").arg(keyword), 5000);
    } else {
        ui->statusBar->showMessage(
            QString::fromUtf8("找到 %1 条记录").arg(m_model->rowCount()), 4000);
    }
}

int MainWindow::currentRow() const
{
    const QModelIndex index = ui->tableView->currentIndex();
    return index.isValid() ? index.row() : -1;
}

bool MainWindow::existsValue(const QString &column, const QString &value,
                             const QString &excludeId) const
{
    if (value.isEmpty())
        return false;

    QString sql = QStringLiteral("SELECT COUNT(*) FROM Patient WHERE %1 = ?")
                      .arg(column);
    if (!excludeId.isEmpty())
        sql += QStringLiteral(" AND ID <> ?");

    QSqlQuery query(Database::instance().db());
    query.prepare(sql);
    query.addBindValue(value);
    if (!excludeId.isEmpty())
        query.addBindValue(excludeId);

    if (!query.exec() || !query.next())
        return false;
    return query.value(0).toInt() > 0;
}

void MainWindow::onAddClicked()
{
    PatientDialog dialog(true, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QSqlRecord rec = dialog.record();
    const QString id = rec.value(QStringLiteral("ID")).toString();
    const QString card = rec.value(QStringLiteral("ID_CARD")).toString();

    // ★ 唯一性检查放在写库之前，给用户一句人能看懂的话，
    //   而不是把 SQLite 的 "UNIQUE constraint failed" 直接糊到脸上
    if (existsValue(QStringLiteral("ID"), id)) {
        QMessageBox::warning(this, QString::fromUtf8("编号重复"),
                             QString::fromUtf8("编号 “%1” 已存在，请换一个。").arg(id));
        return;
    }
    if (existsValue(QStringLiteral("ID_CARD"), card)) {
        QMessageBox::warning(this, QString::fromUtf8("身份证重复"),
                             QString::fromUtf8("身份证号 “%1” 已被其他患者使用。").arg(card));
        return;
    }

    if (!m_model->insertRecord(-1, rec)) {
        QMessageBox::warning(this, QString::fromUtf8("添加失败"),
                             m_model->lastError().text());
        return;
    }
    if (!m_model->submitAll()) {
        QMessageBox::warning(this, QString::fromUtf8("保存失败"),
                             m_model->lastError().text());
        m_model->revertAll();
        return;
    }

    const QString name = rec.value(QStringLiteral("NAME")).toString();
    reloadAll();
    ui->statusBar->showMessage(
        QString::fromUtf8("已新增患者 “%1”").arg(name), 5000);
}

void MainWindow::onModifyClicked()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QString::fromUtf8("提示"),
                                 QString::fromUtf8("请先在表格中选中要修改的患者。"));
        return;
    }

    const QSqlRecord oldRecord = m_model->record(row);
    PatientDialog dialog(false, this);
    dialog.setRecord(oldRecord);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlRecord rec = dialog.record();
    // 主键和创建时间不允许被对话框覆盖
    rec.setValue(QStringLiteral("ID"), oldRecord.value(QStringLiteral("ID")));
    rec.setValue(QStringLiteral("CREATEDTIMESTAMP"),
                 oldRecord.value(QStringLiteral("CREATEDTIMESTAMP")));

    if (existsValue(QStringLiteral("ID_CARD"),
                    rec.value(QStringLiteral("ID_CARD")).toString(),
                    oldRecord.value(QStringLiteral("ID")).toString())) {
        QMessageBox::warning(this, QString::fromUtf8("身份证重复"),
                             QString::fromUtf8("该身份证号已被其他患者使用。"));
        return;
    }

    if (!m_model->setRecord(row, rec)) {
        QMessageBox::warning(this, QString::fromUtf8("修改失败"),
                             m_model->lastError().text());
        return;
    }
    if (!m_model->submitAll()) {
        QMessageBox::warning(this, QString::fromUtf8("保存失败"),
                             QString::fromUtf8("修改未能写入数据库：\n%1")
                                 .arg(m_model->lastError().text()));
        m_model->revertAll();
        return;
    }

    const QString name = rec.value(QStringLiteral("NAME")).toString();
    reloadAll();
    ui->statusBar->showMessage(
        QString::fromUtf8("已修改患者 “%1”").arg(name), 5000);
}

void MainWindow::onDeleteClicked()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QString::fromUtf8("提示"),
                                 QString::fromUtf8("请先在表格中选中要删除的患者。"));
        return;
    }

    const QSqlRecord rec = m_model->record(row);
    const QString name = rec.value(QStringLiteral("NAME")).toString();
    const QString id = rec.value(QStringLiteral("ID")).toString();

    // ★ 删除必须二次确认，按钮用中文自己指定，避免出现 Yes / No
    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(QString::fromUtf8("确认删除"));
    box.setText(QString::fromUtf8("确定要删除患者 “%1”（编号 %2）吗？\n该操作不可撤销。")
                    .arg(name, id));
    QPushButton *yesButton = box.addButton(QString::fromUtf8("删除"),
                                           QMessageBox::AcceptRole);
    QPushButton *noButton = box.addButton(QString::fromUtf8("取消"),
                                          QMessageBox::RejectRole);
    box.setDefaultButton(noButton);
    box.exec();
    if (box.clickedButton() != yesButton)
        return;

    m_model->removeRow(row);
    if (!m_model->submitAll()) {
        QMessageBox::warning(this, QString::fromUtf8("删除失败"),
                             QString::fromUtf8("删除未能写入数据库：\n%1")
                                 .arg(m_model->lastError().text()));
        m_model->revertAll();
        return;
    }

    reloadAll();
    ui->statusBar->showMessage(
        QString::fromUtf8("已删除患者 “%1”").arg(name), 5000);
}
