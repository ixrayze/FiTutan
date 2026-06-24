#ifndef LOGINFORM_H
#define LOGINFORM_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>

namespace Ui {
class LoginForm;
}

class LoginForm : public QWidget
{
    Q_OBJECT

public:
    explicit LoginForm(QWidget *parent = nullptr);
    ~LoginForm();

private slots:
    void loginUser();

private:
    Ui::LoginForm *ui;

    QLineEdit *editLogin;
    QLineEdit *editPassword;
    QCheckBox *checkRemember;
    QPushButton *btnLogin;
};

#endif