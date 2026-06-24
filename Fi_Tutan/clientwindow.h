#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QLabel>
#include <QComboBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QCloseEvent>
#include <QTableWidget>

namespace Ui {
class ClientWindow;
}

class ClientWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ClientWindow(QString userLogin, QWidget *parent = nullptr);
    ~ClientWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void buySubscription();
    void saveProfile();
    void loadUserData();
    void changePassword();
    void openPurchaseForm(QString tariffName, double tariffPrice);
    void onQrDownloaded(QNetworkReply *reply);
    void iconActivated(QSystemTrayIcon::ActivationReason reason);
    void quitApp();
    void updateTotalPrice();
    void updateTotalBarPrice();
    void buyBarProducts();

    void toggleTheme();

private:
    Ui::ClientWindow *ui;
    QString currentUser;

    QStackedWidget *stackedWidget;
    QStackedWidget *storeStackedWidget;

    QLabel *statusLabel;
    QLabel *qrStatusLabel;
    QLabel *qrExpiryLabel;
    QLabel *qrLabel;

    QLineEdit *editFullName;
    QLineEdit *editPhone;
    QLineEdit *editSelectedSub;
    QLabel *totalPriceLabel;
    QLabel *totalPriceBarLabel;
    QPushButton *btnBuy;
    double currentTariffPrice;

    QLineEdit *profLogin;
    QLineEdit *profName;
    QLineEdit *profPhone;
    QLineEdit *profEmail;
    QPushButton *btnChangePass;

    QNetworkAccessManager *networkManager;
    void loadQrCode(QString data);
    void loadFitnessBarProducts();

    QSystemTrayIcon *trayIcon;
    QMenu *trayIconMenu;
    bool forceQuit;

    QTableWidget *tableProductsCart;
    QPushButton *btnThemeToggle;
    QPushButton *btnBuyProducts; // Винесено для зміни тексту

    bool isDarkMode;
    bool isRedirectedFromSub; // ЛОГІКА СЕСІЇ КОШИКА

    void applyTheme();
};

#endif // CLIENTWINDOW_H