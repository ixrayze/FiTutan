#ifndef REGISTERDIALOG_H
#define REGISTERDIALOG_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>

namespace Ui {
class RegisterDialog;
}

class RegisterDialog : public QWidget
{
    Q_OBJECT

public:
    explicit RegisterDialog(QWidget *parent = nullptr);
    ~RegisterDialog();

private slots:
    void registerUser();

private:
    Ui::RegisterDialog *ui;

    QLineEdit *editLogin;
    QLineEdit *editPassword;
    QComboBox *comboAccountType;
    QLabel *adminCodeLabel;
    QLineEdit *editAdminCode;
    QPushButton *btnRegister;
};

#endif
