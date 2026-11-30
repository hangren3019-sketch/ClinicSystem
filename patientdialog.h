#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>
#include <QSqlRecord>

QT_BEGIN_NAMESPACE
class QLineEdit;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
QT_END_NAMESPACE

/**
 * @brief 新增 / 编辑患者信息对话框
 *
 * 刻意不用 .ui 文件，全部用 QFormLayout 代码搭建，
 * 与主窗口的设计器方式形成对比。
 */
class PatientDialog : public QDialog
{
    Q_OBJECT

public:
    /// isNew = true 表示新增（编号可填），false 表示修改（编号只读）
    explicit PatientDialog(bool isNew, QWidget *parent = nullptr);

    /// 把一条记录填进各输入框（修改时用）
    void setRecord(const QSqlRecord &record);

    /// 把各输入框的内容组装成一条记录
    QSqlRecord record() const;

protected:
    void accept() override;   // 点「保存」时先做字段校验

private:
    void buildUi();
    QString calcAge(const QString &dob) const;

    bool m_isNew;

    QLineEdit *m_idEdit;
    QLineEdit *m_nameEdit;
    QLineEdit *m_cardEdit;
    QComboBox *m_sexBox;
    QDateEdit *m_dobEdit;
    QDoubleSpinBox *m_heightSpin;
    QDoubleSpinBox *m_weightSpin;
    QLineEdit *m_phoneEdit;
};

#endif // PATIENTDIALOG_H
