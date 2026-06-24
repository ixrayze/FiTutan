#include "mainwindow.h"
#include "loginform.h"
#include <QApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>

void initDatabase() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("/Users/uzer/Fi_Tutan/build/Qt_6_11_0_for_macOS-Debug/Tutan.db");

    if (db.open()) {
        QSqlQuery query;
        query.exec("CREATE TABLE IF NOT EXISTS Users ("
                   "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                   "login TEXT UNIQUE, "
                   "password TEXT, "
                   "is_admin INTEGER DEFAULT 0)");

        query.exec("INSERT OR IGNORE INTO Users (login, password, is_admin) "
                   "VALUES ('admin', 'titan2026', 1)");
    }
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    initDatabase();

    LoginForm w;
    w.show();

    return a.exec();
}