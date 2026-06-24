#include "loginform.h"
#include "ui_loginform.h"
#include "mainwindow.h"
#include "clientwindow.h"
#include "registerdialog.h"
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSqlQuery>
#include <QVariant>
#include <QSettings>
#include <QInputDialog>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>

LoginForm::LoginForm(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::LoginForm)
{
    this->setObjectName("LoginFormWindow");

    editLogin = new QLineEdit(this);
    editPassword = new QLineEdit(this);
    checkRemember = new QCheckBox("Запам'ятати пристрій", this);
    btnLogin = new QPushButton("УВІЙТИ", this);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addStretch();
    QHBoxLayout *centerLayout = new QHBoxLayout();
    mainLayout->addLayout(centerLayout);
    QVBoxLayout *formLayout = new QVBoxLayout();
    centerLayout->addStretch();
    centerLayout->addLayout(formLayout);
    centerLayout->addStretch();
    mainLayout->addStretch();

    QLabel *titleLabel = new QLabel("Fi_Tutan CRM", this);
    titleLabel->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(titleLabel);

    QLabel *loginLabel = new QLabel("Ім'я користувача", this);
    formLayout->addWidget(loginLabel);
    formLayout->addWidget(editLogin);

    QLabel *passLabel = new QLabel("Пароль доступу", this);
    passLabel->setStyleSheet("margin-top: 10px;");
    formLayout->addWidget(passLabel);
    formLayout->addWidget(editPassword);

    formLayout->addWidget(checkRemember);
    formLayout->addWidget(btnLogin);

    QPushButton *btnGoReg = new QPushButton("Немає акаунту? Реєстрація", this);
    formLayout->addWidget(btnGoReg);

    connect(btnGoReg, &QPushButton::clicked, this, [=](){
        RegisterDialog *rd = new RegisterDialog();
        rd->show();
        this->close();
    });

    connect(btnLogin, &QPushButton::clicked, this, &LoginForm::loginUser);

    editLogin->setPlaceholderText("Введіть логін...");
    editPassword->setPlaceholderText("Введіть пароль...");
    editPassword->setEchoMode(QLineEdit::Password);

    QSettings settings("Fi_TutanTeam", "Fi_TutanApp");
    QString savedLogin = settings.value("login", "").toString();
    QString savedPass = settings.value("password", "").toString();

    if (!savedLogin.isEmpty()) {
        editLogin->setText(savedLogin);
        editPassword->setText(savedPass);
        checkRemember->setChecked(true);
    }

    bool isDarkMode = settings.value("darkMode", true).toBool();

    if (isDarkMode) {
        titleLabel->setStyleSheet("font-size: 28px; font-weight: 900; color: #9D4EDD; margin-bottom: 20px; letter-spacing: 2px;");
        btnGoReg->setStyleSheet("color: #9D4EDD; border: none; background: none; text-decoration: underline; margin-top: 10px;");
        this->setStyleSheet(
            "QWidget#LoginFormWindow { background-color: #121212; }"
            "QLabel { color: #A0A0A0; font-size: 13px; font-weight: bold; }"
            "QLineEdit { background-color: #1E1E1E; color: #FFFFFF !important; border: 1px solid #333333; border-radius: 6px; padding: 12px; font-size: 14px; min-width: 280px; }"
            "QLineEdit:focus { border: 1px solid #9D4EDD; background-color: #252525; }"
            "QCheckBox { color: #A0A0A0; margin-top: 10px; font-size: 13px; font-weight: bold; }"
            "QCheckBox::indicator { width: 18px; height: 18px; border-radius: 4px; border: 1px solid #9D4EDD; background-color: #1E1E1E; }"
            "QCheckBox::indicator:checked { background-color: #7B2CBF; border: 1px solid #7B2CBF; }"
            "QPushButton { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 14px; font-size: 15px; font-weight: bold; margin-top: 20px; }"
            "QPushButton:hover { background-color: #9D4EDD; }"
            );
    } else {
        titleLabel->setStyleSheet("font-size: 28px; font-weight: 900; color: #7B2CBF; margin-bottom: 20px; letter-spacing: 2px;");
        btnGoReg->setStyleSheet("color: #7B2CBF; border: none; background: none; text-decoration: underline; margin-top: 10px;");
        this->setStyleSheet(
            "QWidget#LoginFormWindow { background-color: #F8F9FA; }"
            "QLabel { color: #6C757D; font-size: 13px; font-weight: bold; }"
            "QLineEdit { background-color: #FFFFFF; color: #212529 !important; border: 1px solid #CED4DA; border-radius: 6px; padding: 12px; font-size: 14px; min-width: 280px; }"
            "QLineEdit:focus { border: 1px solid #7B2CBF; }"
            "QCheckBox { color: #6C757D; margin-top: 10px; font-size: 13px; font-weight: bold; }"
            "QCheckBox::indicator { width: 18px; height: 18px; border-radius: 4px; border: 1px solid #CED4DA; background-color: #FFFFFF; }"
            "QCheckBox::indicator:checked { background-color: #7B2CBF; border: 1px solid #7B2CBF; }"
            "QPushButton { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 14px; font-size: 15px; font-weight: bold; margin-top: 20px; }"
            "QPushButton:hover { background-color: #5A189A; }"
            );
    }
}

LoginForm::~LoginForm() { delete ui; }

void LoginForm::loginUser()
{
    QString login = editLogin->text();
    QString password = editPassword->text();

    QSqlQuery query;
    query.prepare("SELECT is_admin FROM Users WHERE login = :log AND password = :pass");
    query.bindValue(":log", login);
    query.bindValue(":pass", password);

    if(query.exec() && query.next()) {
        int isAdmin = query.value(0).toInt();

        if (isAdmin == 0) {
            QSqlQuery statusQuery;
            statusQuery.prepare("SELECT status FROM Clients WHERE user_login = ?");
            statusQuery.addBindValue(login);
            if (statusQuery.exec() && statusQuery.next()) {
                if (statusQuery.value(0).toString() == "Заблокований") {
                    QMessageBox msgBox(this);
                    msgBox.setStyleSheet("QMessageBox { background-color: #1E1E1E; } QLabel { color: #FFFFFF; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px; border-radius: 4px; font-weight: bold; }");
                    msgBox.setWindowTitle("Увага");
                    msgBox.setText("❌ ВАШ АКАУНТ ЗАБЛОКОВАНО!\n\nВи порушили правила фітнес-центру.\nДоступ до системи обмежено.");
                    QPushButton *btnSupport = msgBox.addButton("Звернутись у підтримку", QMessageBox::ActionRole);
                    msgBox.addButton("Закрити", QMessageBox::RejectRole);
                    msgBox.exec();

                    if (msgBox.clickedButton() == btnSupport) {
                        bool ok;
                        QString msg = QInputDialog::getText(this, "Звернення", "Введіть ваше повідомлення:", QLineEdit::Normal, "", &ok);
                        if (ok && !msg.isEmpty()) {
                            // ФІКС: Прописали реальні реквізити твого робочого бота
                            QString botToken = "8744606187:AAFBYMy9HDZxP5x1VFndCOOG1DQHsfVuw-o"; // Оновлено тут
                            QString chatId = "1203509016";
                            QString text = "🚨 ЗВЕРНЕННЯ ВІД ЗАБЛОКОВАНОГО:\nЛогін: " + login + "\nПовідомлення: " + msg;
                            QString urlStr = QString("https://api.telegram.org/bot%1/sendMessage?chat_id=%2&text=%3").arg(botToken, chatId, QUrl::toPercentEncoding(text));
                            QNetworkAccessManager *manager = new QNetworkAccessManager(this);
                            manager->get(QNetworkRequest(QUrl(urlStr)));
                            QMessageBox::information(this, "Надіслано", "Ваше повідомлення відправлено адміністратору.");
                        }
                    }
                    return;
                }
            }
        }

        QSettings settings("Fi_TutanTeam", "Fi_TutanApp");
        if (checkRemember->isChecked()) {
            settings.setValue("login", login);
            settings.setValue("password", password);
        } else {
            settings.remove("login");
            settings.remove("password");
        }

        if (isAdmin == 1) {
            MainWindow *mw = new MainWindow();
            mw->show();
        } else {
            ClientWindow *cw = new ClientWindow(login);
            cw->show();
        }
        this->close();
    } else {
        QMessageBox::warning(this, "Помилка доступу", "Невірний логін або пароль!");
    }
}