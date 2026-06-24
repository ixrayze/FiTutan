#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlTableModel>
#include <QSqlQueryModel>
#include <QLineEdit>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QCloseEvent>
#include <QStackedWidget>
#include <QTableView>
#include <QComboBox>
#include <QPushButton>
#include <QAbstractItemModel>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void iconActivated(QSystemTrayIcon::ActivationReason reason);
    void quitApp();

    void markVisit();
    void blockClient();
    void resetSubscription();
    void addNewTariff();
    void deleteTariff();
    void addNewProduct();
    void deleteProduct();
    void loadStatistics();

    // НОВЕ: Зміна теми
    void toggleTheme();

private:
    Ui::MainWindow *ui;

    QSqlTableModel *modelClients;
    QSqlTableModel *modelTariffs;
    QSqlTableModel *modelProducts;

    QSqlQueryModel *modelStatsVisits;
    QSqlQueryModel *modelStatsMemberships;

    QStackedWidget *stackedWidget;
    QLineEdit *searchBox;
    QTableView *tableViewTariffs;
    QTableView *tableViewProducts;
    QTableView *tableViewStatsVisits;
    QTableView *tableViewStatsMemberships;
    QComboBox *comboCategoryFilter;

    // НОВЕ: Елементи для теми та логотипу
    QPushButton *btnThemeToggle;
    bool isDarkMode;
    void applyTheme(); // Функція застосування CSS-стилів
    void exportTableToCsv(QAbstractItemModel *model, QTableView *view, const QString &defaultFileName);
    void printTableAsHtml(QAbstractItemModel *model, QTableView *view, const QString &title);

    QSystemTrayIcon *trayIcon;
    QMenu *trayIconMenu;
    bool forceQuit;
    // Компоненти для реалтайм сповіщень візитів
    QTimer *visitMonitorTimer;
    int lastMaxVisitId;
    void checkNewVisits(); // Функція перевірки
};

#endif // MAINWINDOW_H
