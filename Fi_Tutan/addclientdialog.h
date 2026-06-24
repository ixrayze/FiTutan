#ifndef ADDCLIENTDIALOG_H
#define ADDCLIENTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

namespace Ui {
class AddClientDialog;
}

class AddClientDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AddClientDialog(QWidget *parent = nullptr);
    ~AddClientDialog();

private:
    Ui::AddClientDialog *ui;

    QLineEdit *editFullName;
    QLineEdit *editPhone;
    QLineEdit *editEmail;
    QComboBox *comboSub;
    QPushButton *btnSave;
    QPushButton *btnCancel;
};

#endif