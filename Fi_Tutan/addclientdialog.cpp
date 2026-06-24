#include "addclientdialog.h"
#include "ui_addclientdialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QDate>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QSettings>

AddClientDialog::AddClientDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AddClientDialog)
{
    ui->setupUi(this);
    this->setObjectName("AddClientWindow");
    this->setWindowTitle("Новий клієнт");

    QSettings settings("Fi_TutanTeam", "Fi_TutanApp");
    bool darkMode = settings.value("darkMode", true).toBool();

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(15);
    layout->setContentsMargins(30, 30, 30, 30);

    QLabel *title = new QLabel("ДОДАТИ КЛІЄНТА ВРУЧНУ", this);
    title->setStyleSheet("font-size: 22px; color: #9D4EDD; font-weight: bold;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    editFullName = new QLineEdit(this);
    editFullName->setPlaceholderText("ПІБ (напр. Іванов Іван Іванович)...");
    layout->addWidget(editFullName);

    editPhone = new QLineEdit(this);
    editPhone->setInputMask("+380 (00) 000-00-00");
    layout->addWidget(editPhone);

    editEmail = new QLineEdit(this);
    editEmail->setPlaceholderText("Email (необов'язково)...");
    layout->addWidget(editEmail);

    QLabel *subLabel = new QLabel("Тип абонемента:", this);
    layout->addWidget(subLabel);

    comboSub = new QComboBox(this);
    comboSub->addItem("Разове тренування");
    comboSub->addItem("Місяць (Безліміт)");
    comboSub->addItem("Півроку (Безліміт)");
    comboSub->addItem("Річний (Преміум)");
    layout->addWidget(comboSub);

    btnSave = new QPushButton("ЗБЕРЕГТИ В БАЗУ", this);
    layout->addWidget(btnSave);

    connect(btnSave, &QPushButton::clicked, this, [=](){
        QString name = editFullName->text();
        QString phone = editPhone->text().replace(" ", "").replace("(", "").replace(")", "").replace("-", "");
        QString email = editEmail->text();
        QString sub = comboSub->currentText();
        QString date = QDate::currentDate().toString("dd.MM.yyyy");

        if(name.isEmpty() || phone.length() < 13) {
            QMessageBox::warning(this, "Помилка", "Введіть правильне ПІБ та повний номер телефону!");
            return;
        }

        QSqlQuery q;
        q.prepare("INSERT INTO Clients (full_name, phone, email, registration, client_type) "
                  "VALUES (?, ?, ?, ?, ?)");

        q.addBindValue(name);
        q.addBindValue(phone);
        q.addBindValue(email);
        q.addBindValue(date);
        q.addBindValue(sub);

        if(q.exec()) {
            this->accept();
        } else {
            QMessageBox::critical(this, "Помилка БД", "Перевір назви колонок у базі даних!\n\nДеталі: " + q.lastError().text());
        }
    });

    if (darkMode) {
        this->setStyleSheet(
            "QDialog { background-color: #121212; }"
            "QLabel { color: #A0A0A0; font-size: 13px; font-weight: bold; }"
            "QLineEdit, QComboBox { background-color: #1E1E1E; color: #FFFFFF !important; border: 1px solid #333333; border-radius: 6px; padding: 10px; font-size: 14px; min-width: 300px; }"
            "QLineEdit:focus, QComboBox:focus { border: 1px solid #9D4EDD; background-color: #252525; }"
            "QComboBox::drop-down { border: none; }"
            "QComboBox QAbstractItemView { background-color: #1E1E1E; color: white; selection-background-color: #7B2CBF; }"
            "QPushButton { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 12px; font-size: 14px; font-weight: bold; margin-top: 10px; }"
            "QPushButton:hover { background-color: #9D4EDD; }"
            "QPushButton:pressed { background-color: #5A189A; }"
            );
    } else {
        this->setStyleSheet(
            "QDialog { background-color: #FFFFFF; }"
            "QLabel { color: #212529; font-size: 13px; font-weight: bold; }"
            "QLineEdit, QComboBox { background-color: #F8F9FA; color: #212529 !important; border: 1px solid #CED4DA; border-radius: 6px; padding: 10px; font-size: 14px; min-width: 300px; }"
            "QLineEdit:focus, QComboBox:focus { border: 1px solid #7B2CBF; background-color: #FFFFFF; }"
            "QComboBox::drop-down { border: none; }"
            "QComboBox QAbstractItemView { background-color: #FFFFFF; color: #212529; selection-background-color: #7B2CBF; selection-color: white; }"
            "QPushButton { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 12px; font-size: 14px; font-weight: bold; margin-top: 10px; }"
            "QPushButton:hover { background-color: #9D4EDD; }"
            "QPushButton:pressed { background-color: #5A189A; }"
            );
    }
}

AddClientDialog::~AddClientDialog() { delete ui; }