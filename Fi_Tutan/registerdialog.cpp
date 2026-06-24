#include "registerdialog.h"
#include "ui_registerdialog.h"
#include "loginform.h"
#include "clientwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QSettings>

RegisterDialog::RegisterDialog(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::RegisterDialog)
{
    this->setObjectName("RegisterWindow");

    editLogin = new QLineEdit(this);
    editPassword = new QLineEdit(this);
    comboAccountType = new QComboBox(this);
    adminCodeLabel = new QLabel("Секретний код адміністратора", this);
    editAdminCode = new QLineEdit(this);
    btnRegister = new QPushButton("ЗАРЕЄСТРУВАТИСЯ", this);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addStretch();
    QHBoxLayout *centerLayout = new QHBoxLayout();
    mainLayout->addLayout(centerLayout);
    QVBoxLayout *formLayout = new QVBoxLayout();
    centerLayout->addStretch();
    centerLayout->addLayout(formLayout);
    centerLayout->addStretch();
    mainLayout->addStretch();

    QLabel *titleLabel = new QLabel("РЕЄСТРАЦІЯ", this);
    titleLabel->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(titleLabel);

    formLayout->addWidget(new QLabel("Придумайте логін", this));
    formLayout->addWidget(editLogin);

    QLabel *passLabel = new QLabel("Придумайте пароль", this);
    passLabel->setStyleSheet("margin-top: 10px;");
    formLayout->addWidget(passLabel);
    formLayout->addWidget(editPassword);

    QLabel *accountTypeLabel = new QLabel("Тип акаунта", this);
    accountTypeLabel->setStyleSheet("margin-top: 10px;");
    formLayout->addWidget(accountTypeLabel);
    comboAccountType->addItem("Звичайний акаунт", 0);
    comboAccountType->addItem("Адмінський акаунт", 1);
    formLayout->addWidget(comboAccountType);

    adminCodeLabel->setStyleSheet("margin-top: 10px;");
    formLayout->addWidget(adminCodeLabel);
    formLayout->addWidget(editAdminCode);

    formLayout->addWidget(btnRegister);

    QPushButton *btnGoLogin = new QPushButton("Вже є акаунт? Увійти", this);
    formLayout->addWidget(btnGoLogin);

    connect(btnGoLogin, &QPushButton::clicked, this, [=](){
        LoginForm *lf = new LoginForm();
        lf->show();
        this->close();
    });

    connect(btnRegister, &QPushButton::clicked, this, &RegisterDialog::registerUser);

    editLogin->setPlaceholderText("Логін...");
    editPassword->setPlaceholderText("Пароль (мін. 4 символи)...");
    editPassword->setEchoMode(QLineEdit::Password);
    editAdminCode->setPlaceholderText("Введіть секретний код...");
    editAdminCode->setEchoMode(QLineEdit::Password);
    adminCodeLabel->setVisible(false);
    editAdminCode->setVisible(false);

    connect(comboAccountType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=](int index){
        bool isAdminSelected = comboAccountType->itemData(index).toInt() == 1;
        adminCodeLabel->setVisible(isAdminSelected);
        editAdminCode->setVisible(isAdminSelected);
        if (!isAdminSelected) editAdminCode->clear();
    });

    // ГЛОБАЛЬНА ТЕМА ДЛЯ РЕЄСТРАЦІЇ
    QSettings settings("Fi_TutanTeam", "Fi_TutanApp");
    bool isDarkMode = settings.value("darkMode", true).toBool();

    if (isDarkMode) {
        titleLabel->setStyleSheet("font-size: 26px; font-weight: 900; color: #9D4EDD; margin-bottom: 20px; letter-spacing: 2px;");
        btnGoLogin->setStyleSheet("color: #9D4EDD; border: none; background: none; text-decoration: underline; margin-top: 10px;");
        this->setStyleSheet(
            "QWidget#RegisterWindow { background-color: #121212; }"
            "QLabel { color: #A0A0A0; font-size: 13px; font-weight: bold; }"
            "QLineEdit, QComboBox { background-color: #1E1E1E; color: #FFFFFF !important; border: 1px solid #333333; border-radius: 6px; padding: 12px; font-size: 14px; min-width: 280px; }"
            "QLineEdit:focus, QComboBox:focus { border: 1px solid #9D4EDD; background-color: #252525; }"
            "QComboBox::drop-down { border: none; }"
            "QPushButton { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 14px; font-size: 15px; font-weight: bold; margin-top: 20px; }"
            "QPushButton:hover { background-color: #9D4EDD; }"
            );
    } else {
        titleLabel->setStyleSheet("font-size: 26px; font-weight: 900; color: #7B2CBF; margin-bottom: 20px; letter-spacing: 2px;");
        btnGoLogin->setStyleSheet("color: #7B2CBF; border: none; background: none; text-decoration: underline; margin-top: 10px;");
        this->setStyleSheet(
            "QWidget#RegisterWindow { background-color: #F8F9FA; }"
            "QLabel { color: #6C757D; font-size: 13px; font-weight: bold; }"
            "QLineEdit, QComboBox { background-color: #FFFFFF; color: #212529 !important; border: 1px solid #CED4DA; border-radius: 6px; padding: 12px; font-size: 14px; min-width: 280px; }"
            "QLineEdit:focus, QComboBox:focus { border: 1px solid #7B2CBF; }"
            "QComboBox::drop-down { border: none; }"
            "QPushButton { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 14px; font-size: 15px; font-weight: bold; margin-top: 20px; }"
            "QPushButton:hover { background-color: #5A189A; }"
            );
    }
}

RegisterDialog::~RegisterDialog() { delete ui; }

void RegisterDialog::registerUser()
{
    QString login = editLogin->text();
    QString password = editPassword->text();
    bool isAdminAccount = comboAccountType->currentData().toInt() == 1;
    const QString adminSecretCode = "TITAN_ADMIN_2026";

    if (login.isEmpty() || password.length() < 4) {
        QMessageBox::warning(this, "Помилка", "Введіть логін та пароль (мінімум 4 символи)!");
        return;
    }

    if (isAdminAccount && editAdminCode->text() != adminSecretCode) {
        QMessageBox::critical(this, "Помилка", "Невірний секретний код адміністратора!");
        editAdminCode->clear();
        editAdminCode->setFocus();
        return;
    }

    QSqlQuery checkQuery;
    checkQuery.prepare("SELECT id FROM Users WHERE login = ?");
    checkQuery.addBindValue(login);
    checkQuery.exec();

    if(checkQuery.next()) {
        QMessageBox::critical(this, "Помилка", "Цей логін вже зайнятий! Будь ласка, придумайте інший.");
        return;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO Users (login, password, is_admin) VALUES (:log, :pass, :is_admin)");
    query.bindValue(":log", login);
    query.bindValue(":pass", password);
    query.bindValue(":is_admin", isAdminAccount ? 1 : 0);

    if(query.exec()) {
        QMessageBox::information(this, "Успіх", "Реєстрація пройшла успішно!");
        if (isAdminAccount) {
            LoginForm *lf = new LoginForm();
            lf->show();
        } else {
            ClientWindow *cw = new ClientWindow(login);
            cw->show();
        }
        this->close();
    } else {
        QMessageBox::critical(this, "Помилка", "Не вдалося зареєструвати: " + query.lastError().text());
    }
}
