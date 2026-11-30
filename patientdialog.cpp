#include "patientdialog.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlField>
#include <QVBoxLayout>

PatientDialog::PatientDialog(bool isNew, QWidget *parent)
    : QDialog(parent)
    , m_isNew(isNew)
{
    buildUi();
}

void PatientDialog::buildUi()
{
    setWindowTitle(m_isNew ? QString::fromUtf8("新增患者信息")
                           : QString::fromUtf8("编辑患者信息"));
    setFixedSize(440, 420);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setObjectName(QStringLiteral("idEdit"));
    m_idEdit->setPlaceholderText(QString::fromUtf8("如 P2026009"));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("nameEdit"));
    m_cardEdit = new QLineEdit(this);
    m_cardEdit->setObjectName(QStringLiteral("cardEdit"));
    m_cardEdit->setPlaceholderText(QString::fromUtf8("18 位身份证号"));
    m_cardEdit->setMaxLength(18);

    m_sexBox = new QComboBox(this);
    m_sexBox->setObjectName(QStringLiteral("sexBox"));
    m_sexBox->addItem(QString::fromUtf8("女"));   // 下标 0
    m_sexBox->addItem(QString::fromUtf8("男"));   // 下标 1

    m_dobEdit = new QDateEdit(QDate(2000, 1, 1), this);
    m_dobEdit->setObjectName(QStringLiteral("dobEdit"));
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setCalendarPopup(true);

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setObjectName(QStringLiteral("heightSpin"));
    m_heightSpin->setRange(30.0, 250.0);
    m_heightSpin->setValue(170.0);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(QString::fromUtf8(" cm"));

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("weightSpin"));
    m_weightSpin->setRange(2.0, 300.0);
    m_weightSpin->setValue(60.0);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(QString::fromUtf8(" kg"));

    m_phoneEdit = new QLineEdit(this);
    m_phoneEdit->setObjectName(QStringLiteral("phoneEdit"));
    m_phoneEdit->setMaxLength(11);
    m_phoneEdit->setPlaceholderText(QString::fromUtf8("11 位手机号"));

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setSpacing(10);
    form->addRow(QString::fromUtf8("编　号："), m_idEdit);
    form->addRow(QString::fromUtf8("姓　名："), m_nameEdit);
    form->addRow(QString::fromUtf8("身份证："), m_cardEdit);
    form->addRow(QString::fromUtf8("性　别："), m_sexBox);
    form->addRow(QString::fromUtf8("出生日期："), m_dobEdit);
    form->addRow(QString::fromUtf8("身　高："), m_heightSpin);
    form->addRow(QString::fromUtf8("体　重："), m_weightSpin);
    form->addRow(QString::fromUtf8("手机号："), m_phoneEdit);

    if (!m_isNew) {
        // 主键不允许修改，改成只读并给出视觉提示
        m_idEdit->setReadOnly(true);
        m_idEdit->setStyleSheet(QStringLiteral("background:#eeeeee;"));
    }

    QPushButton *saveButton = new QPushButton(QString::fromUtf8("保存"), this);
    QPushButton *cancelButton = new QPushButton(QString::fromUtf8("取消"), this);
    saveButton->setFixedWidth(90);
    cancelButton->setFixedWidth(90);
    saveButton->setDefault(true);

    connect(saveButton, &QPushButton::clicked, this, &PatientDialog::accept);
    connect(cancelButton, &QPushButton::clicked, this, &PatientDialog::reject);

    QHBoxLayout *buttonRow = new QHBoxLayout;
    buttonRow->addStretch();
    buttonRow->addWidget(saveButton);
    buttonRow->addWidget(cancelButton);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 24, 30, 20);
    mainLayout->addLayout(form);
    mainLayout->addStretch();
    mainLayout->addLayout(buttonRow);
}

void PatientDialog::setRecord(const QSqlRecord &r)
{
    m_idEdit->setText(r.value(QStringLiteral("ID")).toString());
    m_nameEdit->setText(r.value(QStringLiteral("NAME")).toString());
    m_cardEdit->setText(r.value(QStringLiteral("ID_CARD")).toString());
    m_sexBox->setCurrentIndex(r.value(QStringLiteral("SEX")).toInt());

    const QDate dob = QDate::fromString(r.value(QStringLiteral("DOB")).toString(),
                                        QStringLiteral("yyyy-MM-dd"));
    if (dob.isValid())
        m_dobEdit->setDate(dob);

    m_heightSpin->setValue(r.value(QStringLiteral("HEIGHT")).toDouble());
    m_weightSpin->setValue(r.value(QStringLiteral("WEIGHT")).toDouble());
    m_phoneEdit->setText(r.value(QStringLiteral("MOBILEPHONE")).toString());
}

QString PatientDialog::calcAge(const QString &dob) const
{
    const QDate birth = QDate::fromString(dob, QStringLiteral("yyyy-MM-dd"));
    if (!birth.isValid())
        return QStringLiteral("0");

    const QDate today = QDate::currentDate();
    int age = today.year() - birth.year();
    if (today.month() < birth.month()
        || (today.month() == birth.month() && today.day() < birth.day())) {
        --age;
    }
    return QString::number(age < 0 ? 0 : age);
}

QSqlRecord PatientDialog::record() const
{
    QSqlRecord rec;
    const auto addField = [&rec](const QString &name, const QVariant &value) {
        QSqlField field(name, value.type());
        field.setValue(value);
        rec.append(field);
    };

    const QString dob = m_dobEdit->date().toString(QStringLiteral("yyyy-MM-dd"));

    addField(QStringLiteral("ID"), m_idEdit->text().trimmed());
    addField(QStringLiteral("ID_CARD"), m_cardEdit->text().trimmed());
    addField(QStringLiteral("NAME"), m_nameEdit->text().trimmed());
    addField(QStringLiteral("SEX"), m_sexBox->currentIndex());
    addField(QStringLiteral("DOB"), dob);
    addField(QStringLiteral("HEIGHT"), m_heightSpin->value());
    addField(QStringLiteral("WEIGHT"), m_weightSpin->value());
    addField(QStringLiteral("MOBILEPHONE"), m_phoneEdit->text().trimmed());
    addField(QStringLiteral("AGE"), calcAge(dob).toInt());
    addField(QStringLiteral("CREATEDTIMESTAMP"),
             QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    return rec;
}

void PatientDialog::accept()
{
    // ★ 必填项校验：缺字段就不要往下走，避免把空记录写进数据库
    if (m_idEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QString::fromUtf8("提示"),
                             QString::fromUtf8("编号不能为空。"));
        m_idEdit->setFocus();
        return;
    }
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QString::fromUtf8("提示"),
                             QString::fromUtf8("姓名不能为空。"));
        m_nameEdit->setFocus();
        return;
    }

    const QString card = m_cardEdit->text().trimmed();
    if (card.length() != 18) {
        QMessageBox::warning(this, QString::fromUtf8("提示"),
                             QString::fromUtf8("身份证号必须是 18 位。"));
        m_cardEdit->setFocus();
        return;
    }

    const QString phone = m_phoneEdit->text().trimmed();
    if (phone.length() != 11) {
        QMessageBox::warning(this, QString::fromUtf8("提示"),
                             QString::fromUtf8("手机号必须是 11 位。"));
        m_phoneEdit->setFocus();
        return;
    }

    QDialog::accept();
}
