#include "clientwindow.h"
#include "ui_clientwindow.h"
#include "loginform.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDate>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QInputDialog>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QApplication>
#include <QStyle>
#include <QSettings>
#include <QFile>
#include <QDesktopServices>
#include <QUrl>
#include <QRegularExpression>
#include <QCloseEvent>
#include <QTableWidget>
#include <QHeaderView>
#include <QSpinBox>

ClientWindow::ClientWindow(QString userLogin, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ClientWindow),
    currentUser(userLogin),
    forceQuit(false),
    currentTariffPrice(0.0),
    isRedirectedFromSub(false)
{
    ui->setupUi(this);
    this->setObjectName("ClientWindowBg");

    QSettings settings("Fi_TutanTeam", "Fi_TutanApp");
    isDarkMode = settings.value("darkMode", true).toBool();

    trayIconMenu = new QMenu(this);
    QAction *restoreAction = new QAction("Відкрити Fi_Tutan", this);
    connect(restoreAction, &QAction::triggered, this, &QWidget::showNormal);

    QAction *quitAction = new QAction("Закрити повністю", this);
    connect(quitAction, &QAction::triggered, this, &ClientWindow::quitApp);

    trayIconMenu->addAction(restoreAction);
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(quitAction);

    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setContextMenu(trayIconMenu);
    trayIcon->setIcon(QApplication::style()->standardIcon(QStyle::SP_ComputerIcon));
    connect(trayIcon, &QSystemTrayIcon::activated, this, &ClientWindow::iconActivated);
    trayIcon->show();

    networkManager = new QNetworkAccessManager(this);
    connect(networkManager, &QNetworkAccessManager::finished, this, &ClientWindow::onQrDownloaded);

    QSqlQuery alterQuery;
    alterQuery.exec("ALTER TABLE Clients ADD COLUMN user_login TEXT");
    alterQuery.exec("ALTER TABLE Clients ADD COLUMN expiry_date TEXT");
    alterQuery.exec("ALTER TABLE Clients ADD COLUMN telegram_id TEXT");

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ==========================================
    // 1. БІЧНЕ МЕНЮ
    // ==========================================
    QWidget *sidebar = new QWidget(this);
    sidebar->setObjectName("sidebarWidget");
    sidebar->setFixedWidth(240);
    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);

    QLabel *logoPicLabel = new QLabel(sidebar);
    logoPicLabel->setAlignment(Qt::AlignCenter);

    QLabel *logoTextLabel = new QLabel("Fi_Tutan", sidebar);
    logoTextLabel->setAlignment(Qt::AlignCenter);
    logoTextLabel->setStyleSheet("color: #9D4EDD; font-size: 16px; font-weight: 900; margin-bottom: 15px; border: none; letter-spacing: 2px;");

    QString logoPath = "/Users/uzer/Fi_Tutan/build/Qt_6_11_0_for_macOS-Debug/An_elegant_corporate_geometric_emblem_202606231324.jpeg";
    QPixmap original(logoPath);

    if (!original.isNull()) {
        int size = qMin(original.width(), original.height());
        QPixmap squarePix = original.copy((original.width() - size) / 2, 0, size, size);

        QPixmap circularPix(size, size);
        circularPix.fill(Qt::transparent);

        QPainter painter(&circularPix);
        painter.setRenderHint(QPainter::Antialiasing);
        QPainterPath path;
        path.addEllipse(0, 0, size, size);
        painter.setClipPath(path);
        painter.drawPixmap(0, 0, squarePix);
        painter.end();

        logoPicLabel->setPixmap(circularPix.scaled(110, 110, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        logoPicLabel->setStyleSheet("margin-top: 25px; margin-bottom: 5px; border: none;");
    } else {
        logoPicLabel->setText("ЛОГО НЕ\nЗНАЙДЕНО");
        logoPicLabel->setStyleSheet("color: #D90429; font-size: 10px; font-weight: bold; margin-top: 25px; border: 1px dashed #D90429; padding: 10px;");
    }

    sideLayout->addWidget(logoPicLabel);
    sideLayout->addWidget(logoTextLabel);

    QPushButton *btnHome = new QPushButton("Головна", this);
    QPushButton *btnStore = new QPushButton("Тарифи", this);
    QPushButton *btnQr = new QPushButton("Моя перепустка", this);
    QPushButton *btnFitnessBar = new QPushButton("Фітнес-бар", this);
    QPushButton *btnProfile = new QPushButton("Мій профіль", this);
    QPushButton *btnHelp = new QPushButton("Довідка", this);
    btnThemeToggle = new QPushButton("", this);
    QPushButton *btnLogout = new QPushButton("Вийти з акаунта", this);

    btnHome->setProperty("menuBtn", true);
    btnStore->setProperty("menuBtn", true);
    btnQr->setProperty("menuBtn", true);
    btnFitnessBar->setProperty("menuBtn", true);
    btnProfile->setProperty("menuBtn", true);
    btnHelp->setProperty("menuBtn", true);
    btnThemeToggle->setProperty("themeBtn", true);
    btnLogout->setProperty("logoutBtn", true);

    sideLayout->addWidget(btnHome);
    sideLayout->addWidget(btnStore);
    sideLayout->addWidget(btnQr);
    sideLayout->addWidget(btnFitnessBar);
    sideLayout->addWidget(btnProfile);
    sideLayout->addWidget(btnHelp);
    sideLayout->addStretch();
    sideLayout->addWidget(btnThemeToggle);
    sideLayout->addWidget(btnLogout);
    sideLayout->addSpacing(20);

    mainLayout->addWidget(sidebar);

    // ==========================================
    // 2. СТОРІНКИ (Stacked Widget)
    // ==========================================
    stackedWidget = new QStackedWidget(this);
    mainLayout->addWidget(stackedWidget);

    // --- СТОРІНКА 0: ГОЛОВНА ---
    QWidget *pageHome = new QWidget();
    QVBoxLayout *homeLayout = new QVBoxLayout(pageHome);
    homeLayout->setContentsMargins(40, 40, 40, 40);

    QLabel *homeTitle = new QLabel("ФІТНЕС ЦЕНТР «ТИТАН»", pageHome);
    homeTitle->setProperty("titleLabel", true);
    homeTitle->setAlignment(Qt::AlignCenter);

    QLabel *infoBox = new QLabel("📍 Адреса: проспект Незалежності, 111 (2-й поверх)\n\n🕒 ГРАФІК РОБОТИ:\nПН-СБ: 07:00 - 21:00\nНД: 07:00 - 20:00", pageHome);
    infoBox->setProperty("cardWidget", true);
    infoBox->setAlignment(Qt::AlignCenter);

    QLabel *bonusBox = new QLabel("🔥 БОНУС ДОДАТКУ: Знижка -10% на всі тарифи при оформленні онлайн!", pageHome);
    bonusBox->setStyleSheet("background-color: #5A189A; color: #FFFFFF; font-size: 16px; font-weight: bold; border-radius: 10px; padding: 15px; margin-top: 20px;");
    bonusBox->setAlignment(Qt::AlignCenter);

    QPushButton *btnConnectBot = new QPushButton("📱 ПІДКЛЮЧИТИ TELEGRAM-СПОВІЩЕННЯ", pageHome);
    btnConnectBot->setStyleSheet("QPushButton { background-color: #2D2D2D; color: #9D4EDD; border: 1px solid #7B2CBF; border-radius: 6px; padding: 12px; font-weight: bold; margin-top: 10px; } QPushButton:hover { background-color: #7B2CBF; color: white; }");
    connect(btnConnectBot, &QPushButton::clicked, this, [=](){
        QDesktopServices::openUrl(QUrl("https://t.me/FiTutan_bot"));
    });

    QPushButton *btnGoToStore = new QPushButton("ПЕРЕЙТИ ДО ТАРИФІВ", pageHome);
    btnGoToStore->setFixedWidth(300);
    btnGoToStore->setProperty("actionBtn", true);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch(); btnLayout->addWidget(btnGoToStore); btnLayout->addStretch();

    homeLayout->addStretch();
    homeLayout->addWidget(homeTitle);
    homeLayout->addWidget(infoBox);
    homeLayout->addWidget(bonusBox);
    homeLayout->addWidget(btnConnectBot);
    homeLayout->addLayout(btnLayout);
    homeLayout->addStretch();
    stackedWidget->addWidget(pageHome);

    // --- СТОРІНКА 1: МАГАЗИН (Тарифи) ---
    QWidget *pageStore = new QWidget();
    QVBoxLayout *storeMainLayout = new QVBoxLayout(pageStore);
    storeStackedWidget = new QStackedWidget(pageStore);
    storeMainLayout->addWidget(storeStackedWidget);

    QWidget *subPageList = new QWidget();
    QVBoxLayout *listLayout = new QVBoxLayout(subPageList);
    listLayout->setSpacing(15); listLayout->setContentsMargins(30, 20, 30, 20);

    QLabel *catalogTitle = new QLabel("ОБЕРІТЬ ВАРІАНТ ПЕРЕПУСТКИ", subPageList);
    catalogTitle->setProperty("titleLabel", true);
    catalogTitle->setAlignment(Qt::AlignCenter);
    listLayout->addWidget(catalogTitle);

    QSqlQuery qTariffs("SELECT name, price FROM membership_types");
    bool hasTariffs = false;
    while(qTariffs.next()) {
        hasTariffs = true;
        QString tNameStr = qTariffs.value(0).toString();
        double tPriceVal = qTariffs.value(1).toDouble();
        QString tPriceStr = QString::number(tPriceVal) + " грн";

        QWidget *card = new QWidget(subPageList);
        card->setProperty("cardWidget", true);
        QHBoxLayout *cardLayout = new QHBoxLayout(card);
        cardLayout->setContentsMargins(20, 15, 20, 15);

        QLabel *tName = new QLabel(tNameStr, card);
        tName->setProperty("cardText", true);

        QLabel *tPrice = new QLabel(tPriceStr, card);
        tPrice->setProperty("cardText", true);

        QPushButton *btnSelect = new QPushButton("Обрати", card);
        btnSelect->setFixedWidth(100);
        btnSelect->setProperty("actionBtn", true);

        cardLayout->addWidget(tName); cardLayout->addStretch(); cardLayout->addWidget(tPrice); cardLayout->addSpacing(20); cardLayout->addWidget(btnSelect);
        listLayout->addWidget(card);
        connect(btnSelect, &QPushButton::clicked, this, [=](){ openPurchaseForm(tNameStr, tPriceVal); });
    }

    if(!hasTariffs) {
        QLabel *emptyLabel = new QLabel("Тарифи ще не додані адміністратором.", subPageList);
        emptyLabel->setProperty("isIcon", true);
        emptyLabel->setAlignment(Qt::AlignCenter);
        listLayout->addWidget(emptyLabel);
    }
    listLayout->addStretch();
    storeStackedWidget->addWidget(subPageList);

    // --- ФОРМА ОПЛАТИ АБОНЕМЕНТА ---
    QWidget *subPageForm = new QWidget();
    QVBoxLayout *subFormLayout = new QVBoxLayout(subPageForm);
    QHBoxLayout *c1 = new QHBoxLayout(); QVBoxLayout *f1 = new QVBoxLayout();
    c1->addStretch(); c1->addLayout(f1); c1->addStretch();
    subPageForm->setLayout(subFormLayout);
    subFormLayout->addStretch(); subFormLayout->addLayout(c1); subFormLayout->addStretch();

    QLabel *formTitle = new QLabel("ПІДТВЕРДЖЕННЯ ОПЛАТИ", subPageForm);
    formTitle->setProperty("titleLabel", true);
    formTitle->setAlignment(Qt::AlignCenter);
    f1->addWidget(formTitle);

    f1->addWidget(new QLabel("Обраний пакет:", subPageForm));
    editSelectedSub = new QLineEdit(subPageForm);
    editSelectedSub->setReadOnly(true);
    f1->addWidget(editSelectedSub);

    f1->addWidget(new QLabel("Ваше ПІБ:", subPageForm));
    editFullName = new QLineEdit(subPageForm);
    editFullName->setPlaceholderText("Введіть ваше ПІБ...");
    f1->addWidget(editFullName);

    f1->addWidget(new QLabel("Телефон:", subPageForm));
    editPhone = new QLineEdit(subPageForm);
    editPhone->setInputMask("\\+38 (000) 000-00-00");
    connect(editPhone, &QLineEdit::cursorPositionChanged, this, [=](int oldPos, int newPos){
        if (newPos < 5) editPhone->setCursorPosition(5);
    });
    f1->addWidget(editPhone);

    // Блок допродажу (Перенаправлення у Фітнес-бар)
    QWidget *barPromoCard = new QWidget(subPageForm);
    barPromoCard->setProperty("cardWidget", true);
    QVBoxLayout *barPromoLayout = new QVBoxLayout(barPromoCard);
    barPromoLayout->setContentsMargins(20, 15, 20, 15);
    barPromoLayout->setSpacing(10);

    QLabel *barPromoLabel = new QLabel("🛒 Хочете додати спорт-харч чи інвентар?", barPromoCard);
    barPromoLabel->setProperty("isIcon", true);
    barPromoLabel->setAlignment(Qt::AlignCenter);
    barPromoLayout->addWidget(barPromoLabel);

    QPushButton *btnGoToFitnessBar = new QPushButton("Обрати товари у Фітнес-барі →", barPromoCard);
    btnGoToFitnessBar->setProperty("actionBtn", true);
    barPromoLayout->addWidget(btnGoToFitnessBar);
    f1->addWidget(barPromoCard);

    totalPriceLabel = new QLabel("Разом до сплати: 0 грн", subPageForm);
    totalPriceLabel->setProperty("titleLabel", true);
    totalPriceLabel->setAlignment(Qt::AlignCenter);
    f1->addWidget(totalPriceLabel);

    btnBuy = new QPushButton("ОПЛАТИТИ ТА АКТИВУВАТИ", subPageForm);
    btnBuy->setProperty("actionBtn", true);
    f1->addWidget(btnBuy);

    QPushButton *btnBack = new QPushButton("повернутись до вибору тарифів", subPageForm);
    btnBack->setProperty("themeBtn", true);
    QHBoxLayout *backBtnLayout = new QHBoxLayout();
    backBtnLayout->addStretch();
    backBtnLayout->addWidget(btnBack);
    backBtnLayout->addStretch();
    f1->addLayout(backBtnLayout);

    connect(btnBack, &QPushButton::clicked, this, [=](){ storeStackedWidget->setCurrentIndex(0); });
    storeStackedWidget->addWidget(subPageForm);
    stackedWidget->addWidget(pageStore); // index 1

    // --- СТОРІНКА 2: ПРОФІЛЬ ---
    QWidget *pageProfile = new QWidget();
    QVBoxLayout *profileLayout = new QVBoxLayout(pageProfile);
    QHBoxLayout *c2 = new QHBoxLayout(); QVBoxLayout *f2 = new QVBoxLayout();
    c2->addStretch(); c2->addLayout(f2); c2->addStretch();
    profileLayout->addStretch(); profileLayout->addLayout(c2); profileLayout->addStretch();

    QLabel *profTitle = new QLabel("ОСОБИСТІ ДАНІ", pageProfile);
    profTitle->setProperty("titleLabel", true);
    profTitle->setAlignment(Qt::AlignCenter);
    f2->addWidget(profTitle);

    statusLabel = new QLabel("", pageProfile);
    statusLabel->setAlignment(Qt::AlignCenter);
    f2->addWidget(statusLabel);

    profLogin = new QLineEdit(pageProfile);
    f2->addWidget(new QLabel("Логін (Увага: змінює дані входу):", pageProfile));
    f2->addWidget(profLogin);

    f2->addWidget(new QLabel("ПІБ:", pageProfile));
    profName = new QLineEdit(pageProfile);
    profName->setPlaceholderText("Ваше ПІБ...");
    f2->addWidget(profName);

    f2->addWidget(new QLabel("Телефон:", pageProfile));
    profPhone = new QLineEdit(pageProfile);
    profPhone->setInputMask("\\+38 (000) 000-00-00");
    connect(profPhone, &QLineEdit::cursorPositionChanged, this, [=](int oldPos, int newPos){
        if (newPos < 5) profPhone->setCursorPosition(5);
    });
    f2->addWidget(profPhone);

    f2->addWidget(new QLabel("Email:", pageProfile));
    profEmail = new QLineEdit(pageProfile);
    profEmail->setPlaceholderText("Ваш Email...");
    f2->addWidget(profEmail);

    btnChangePass = new QPushButton("🔑 Змінити пароль", pageProfile);
    btnChangePass->setProperty("themeBtn", true);

    QHBoxLayout *passBtnLayout = new QHBoxLayout();
    passBtnLayout->addStretch();
    passBtnLayout->addWidget(btnChangePass);
    passBtnLayout->addStretch();
    f2->addLayout(passBtnLayout);

    QPushButton *btnSaveProf = new QPushButton("ЗБЕРЕГТИ ЗМІНИ", pageProfile);
    btnSaveProf->setProperty("actionBtn", true);
    f2->addWidget(btnSaveProf);

    stackedWidget->addWidget(pageProfile); // index 2

    // --- СТОРІНКА 3: QR ПЕРЕПУСТКА ---
    QWidget *pageQr = new QWidget();
    QVBoxLayout *qrLayout = new QVBoxLayout(pageQr);

    QLabel *qrTitle = new QLabel("ЕЛЕКТРОННА ПЕРЕПУСТКА", pageQr);
    qrTitle->setProperty("titleLabel", true);
    qrTitle->setAlignment(Qt::AlignCenter);

    qrStatusLabel = new QLabel("Завантаження...", pageQr);
    qrStatusLabel->setAlignment(Qt::AlignCenter);

    qrExpiryLabel = new QLabel("", pageQr);
    qrExpiryLabel->setAlignment(Qt::AlignCenter);

    qrLabel = new QLabel(pageQr);
    qrLabel->setAlignment(Qt::AlignCenter);

    // ==========================================
    // ФІКС QR-КОДУ: PADDING 15PX ДЛЯ "QUIET ZONE"
    // ==========================================
    qrLabel->setStyleSheet("background-color: #FFFFFF; border: 4px solid #7B2CBF; border-radius: 12px; padding: 15px; margin-top: 20px;");
    qrLabel->setFixedSize(310, 310);

    QHBoxLayout *qrCenterLayout = new QHBoxLayout();
    qrCenterLayout->addStretch();
    qrCenterLayout->addWidget(qrLabel);
    qrCenterLayout->addStretch();

    qrLayout->addStretch();
    qrLayout->addWidget(qrTitle);
    qrLayout->addWidget(qrStatusLabel);
    qrLayout->addWidget(qrExpiryLabel);
    qrLayout->addLayout(qrCenterLayout);
    qrLayout->addStretch();
    stackedWidget->addWidget(pageQr); // index 3

    // --- СТОРІНКА 4: ФІТНЕС-БАР ---
    QWidget *pageFitnessBar = new QWidget();
    QVBoxLayout *barLayout = new QVBoxLayout(pageFitnessBar);
    barLayout->setContentsMargins(30, 20, 30, 20);
    barLayout->setSpacing(15);

    QLabel *barTitle = new QLabel("🥤 ФІТНЕС-БАР", pageFitnessBar);
    barTitle->setProperty("titleLabel", true);
    barTitle->setAlignment(Qt::AlignCenter);
    barLayout->addWidget(barTitle);

    QLabel *barDiscountLabel = new QLabel("🔥 Ексклюзивна знижка -10% для користувачів додатку!", pageFitnessBar);
    barDiscountLabel->setStyleSheet("background-color: #5A189A; color: #FFFFFF; font-size: 14px; font-weight: bold; border-radius: 8px; padding: 10px;");
    barDiscountLabel->setAlignment(Qt::AlignCenter);
    barLayout->addWidget(barDiscountLabel);

    tableProductsCart = new QTableWidget(pageFitnessBar);
    tableProductsCart->setColumnCount(4);
    tableProductsCart->setHorizontalHeaderLabels({"✔", "Назва товару", "Ціна (-10%)", "Кіл-ть"});
    tableProductsCart->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    tableProductsCart->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tableProductsCart->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    tableProductsCart->setSelectionMode(QAbstractItemView::NoSelection);
    barLayout->addWidget(tableProductsCart);

    totalPriceBarLabel = new QLabel("Разом до сплати: 0 грн", pageFitnessBar);
    totalPriceBarLabel->setProperty("titleLabel", true);
    totalPriceBarLabel->setAlignment(Qt::AlignCenter);
    barLayout->addWidget(totalPriceBarLabel);

    btnBuyProducts = new QPushButton("ОПЛАТИТИ ТОВАРИ", pageFitnessBar);
    btnBuyProducts->setStyleSheet("QPushButton { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 14px; font-size: 15px; font-weight: bold; margin-top: 10px; } QPushButton:hover { background-color: #9D4EDD; }");
    barLayout->addWidget(btnBuyProducts);

    stackedWidget->addWidget(pageFitnessBar); // index 4

    // --- СТОРІНКА 5: ДОВІДКА ---
    QWidget *pageHelp = new QWidget();
    QVBoxLayout *helpLayout = new QVBoxLayout(pageHelp);
    helpLayout->setContentsMargins(40, 40, 40, 40);

    QLabel *helpTitle = new QLabel("ДОВІДКА", pageHelp);
    helpTitle->setProperty("titleLabel", true);
    helpTitle->setAlignment(Qt::AlignCenter);

    QLabel *helpText = new QLabel(pageHelp);
    helpText->setProperty("cardWidget", true);
    helpText->setWordWrap(true);
    helpText->setTextFormat(Qt::RichText);
    helpText->setText(
        "<div style='line-height: 1.5; padding: 15px;'>"
        "<h2 style='color: #9D4EDD;'>Особистий кабінет Fi_Tutan</h2>"
        "<b>Версія:</b> 1.0<br>"
        "<b>Розробник:</b> Небелиця Ігор Сергійович<br><br>"
        "<b>Короткий посібник:</b><br>"
        "• <b>Тарифи:</b> Обирайте абонементи та оплачуйте онлайн.<br>"
        "• <b>Фітнес-бар:</b> Купуйте спорт-харч та інвентар зі знижкою 10% ексклюзивно в додатку.<br>"
        "• <b>Моя перепустка:</b> Ваш унікальний QR-код. Покажіть його адміністратору на рецепції для входу.<br>"
        "• <b>Мій профіль:</b> Слідкуйте за залишком тренувань та змінюйте пароль (мінімум 6 символів, літери, цифри та спецсимволи).<br>"
        "• <b>Telegram-сповіщення:</b> Підключіть бота, щоб отримувати чеки та нагадування про кінець абонемента."
        "</div>"
        );

    helpLayout->addStretch();
    helpLayout->addWidget(helpTitle);
    helpLayout->addWidget(helpText);
    helpLayout->addStretch();
    stackedWidget->addWidget(pageHelp); // index 5

    applyTheme();

    // ==========================================
    // НАВІГАЦІЯ (Логіка сесії кошика)
    // ==========================================
    connect(btnThemeToggle, &QPushButton::clicked, this, &ClientWindow::toggleTheme);
    connect(btnHome, &QPushButton::clicked, this, [=](){ stackedWidget->setCurrentIndex(0); });
    connect(btnStore, &QPushButton::clicked, this, [=](){ storeStackedWidget->setCurrentIndex(0); stackedWidget->setCurrentIndex(1); });
    connect(btnGoToStore, &QPushButton::clicked, this, [=](){ storeStackedWidget->setCurrentIndex(0); stackedWidget->setCurrentIndex(1); });
    connect(btnProfile, &QPushButton::clicked, this, [=](){ stackedWidget->setCurrentIndex(2); });
    connect(btnQr, &QPushButton::clicked, this, [=](){ stackedWidget->setCurrentIndex(3); });

    // ПРЯМИЙ ВХІД У БАР (з меню)
    connect(btnFitnessBar, &QPushButton::clicked, this, [=](){
        isRedirectedFromSub = false;
        btnBuyProducts->setText("ОПЛАТИТИ ТОВАРИ");
        updateTotalBarPrice();
        stackedWidget->setCurrentIndex(4);
    });

    // ПЕРЕХІД ІЗ ФОРМИ АБОНЕМЕНТА (сесія)
    connect(btnGoToFitnessBar, &QPushButton::clicked, this, [=](){
        isRedirectedFromSub = true;
        updateTotalBarPrice();
        stackedWidget->setCurrentIndex(4);
    });

    connect(btnHelp, &QPushButton::clicked, this, [=](){ stackedWidget->setCurrentIndex(5); });

    connect(btnBuyProducts, &QPushButton::clicked, this, &ClientWindow::buyBarProducts);
    connect(btnBuy, &QPushButton::clicked, this, &ClientWindow::buySubscription);
    connect(btnSaveProf, &QPushButton::clicked, this, &ClientWindow::saveProfile);
    connect(btnChangePass, &QPushButton::clicked, this, &ClientWindow::changePassword);

    connect(btnLogout, &QPushButton::clicked, this, [=](){
        forceQuit = true;
        trayIcon->hide();
        LoginForm *loginForm = new LoginForm();
        loginForm->show();
        this->close();
    });

    loadUserData();
    loadFitnessBarProducts(); // Завантажуємо таблицю товарів 1 раз при старті
}

ClientWindow::~ClientWindow() { delete ui; }

void ClientWindow::toggleTheme() {
    isDarkMode = !isDarkMode;
    QSettings settings("Fi_TutanTeam", "Fi_TutanApp");
    settings.setValue("darkMode", isDarkMode);
    applyTheme();
}

void ClientWindow::applyTheme() {
    QString css;
    if (isDarkMode) {
        btnThemeToggle->setText("⚪ Змінити тему");
        css = "QWidget#ClientWindowBg { background-color: #121212; }"
              "QWidget#sidebarWidget { background-color: #1A1A1A; border-right: 1px solid #333333; }"
              "QLabel { color: #A0A0A0; font-size: 13px; font-weight: bold; border: none; }"
              "QLabel[titleLabel=\"true\"] { color: #9D4EDD; font-size: 24px; font-weight: 900; margin-bottom: 20px; }"
              "QLabel[isIcon=\"true\"] { color: #9D4EDD; font-size: 14px; font-weight: bold; margin-top: 15px; }"
              "QLabel[cardText=\"true\"] { color: #FFFFFF; font-size: 16px; font-weight: bold; }"
              "QWidget[cardWidget=\"true\"] { background-color: #1E1E1E; border: 1px solid #333333; border-radius: 10px; }"
              "QLineEdit, QComboBox, QSpinBox { background-color: #1E1E1E; color: #FFFFFF !important; border: 1px solid #333333; border-radius: 6px; padding: 12px; font-size: 14px; min-width: 300px; }"
              "QSpinBox { min-width: 60px; }"
              "QTableWidget QSpinBox { background-color: #2D2D2D; color: #FFFFFF !important; border: 1px solid #7B2CBF; border-radius: 4px; padding: 3px; min-width: 84px; max-width: 100px; }"
              "QTableWidget { background-color: #1E1E1E; color: white; gridline-color: #333333; border: 1px solid #333333; font-size: 12px; }"
              "QTableWidget::item { color: #FFFFFF; }"
              "QTableWidget::indicator { width: 18px; height: 18px; border: 2px solid #9D4EDD; background-color: #1E1E1E; }"
              "QTableWidget::indicator:checked { background-color: #7B2CBF; border: 2px solid #9D4EDD; }"
              "QHeaderView::section { background-color: #2D2D2D; color: #9D4EDD; font-weight: bold; border: 1px solid #333333; }"
              "QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border: 1px solid #9D4EDD; background-color: #252525; }"
              "QPushButton[menuBtn=\"true\"] { background-color: transparent; color: #A0A0A0; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[menuBtn=\"true\"]:hover { color: #FFFFFF; background-color: #252525; border-radius: 8px; }"
              "QPushButton[themeBtn=\"true\"] { background-color: transparent; color: #A0A0A0; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[themeBtn=\"true\"]:hover { color: #FFFFFF; background-color: #252525; border-radius: 8px; }"
              "QPushButton[logoutBtn=\"true\"] { background-color: transparent; color: #D90429; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[logoutBtn=\"true\"]:hover { background-color: #2A1A1A; border-radius: 8px; }"
              "QPushButton[actionBtn=\"true\"] { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 14px; font-size: 15px; font-weight: bold; margin-top: 15px; }"
              "QPushButton[actionBtn=\"true\"]:hover { background-color: #9D4EDD; }";
    } else {
        btnThemeToggle->setText("⚫ Змінити тему");
        css = "QWidget#ClientWindowBg { background-color: #F8F9FA; }"
              "QWidget#sidebarWidget { background-color: #FFFFFF; border-right: 1px solid #E9ECEF; }"
              "QLabel { color: #6C757D; font-size: 13px; font-weight: bold; border: none; }"
              "QLabel[titleLabel=\"true\"] { color: #7B2CBF; font-size: 24px; font-weight: 900; margin-bottom: 20px; }"
              "QLabel[isIcon=\"true\"] { color: #7B2CBF; font-size: 14px; font-weight: bold; margin-top: 15px; }"
              "QLabel[cardText=\"true\"] { color: #212529; font-size: 16px; font-weight: bold; }"
              "QWidget[cardWidget=\"true\"] { background-color: #FFFFFF; border: 1px solid #CED4DA; border-radius: 10px; }"
              "QLineEdit, QComboBox, QSpinBox { background-color: #FFFFFF; color: #212529 !important; border: 1px solid #CED4DA; border-radius: 6px; padding: 12px; font-size: 14px; min-width: 300px; }"
              "QSpinBox { min-width: 60px; }"
              "QTableWidget QSpinBox { background-color: #FFFFFF; color: #212529 !important; border: 1px solid #7B2CBF; border-radius: 4px; padding: 3px; min-width: 84px; max-width: 100px; }"
              "QTableWidget { background-color: #FFFFFF; color: #212529; gridline-color: #E9ECEF; border: 1px solid #CED4DA; font-size: 12px; }"
              "QTableWidget::item { color: #212529; }"
              "QTableWidget::indicator { width: 18px; height: 18px; border: 2px solid #7B2CBF; background-color: #FFFFFF; }"
              "QTableWidget::indicator:checked { background-color: #7B2CBF; border: 2px solid #5A189A; }"
              "QHeaderView::section { background-color: #F8F9FA; color: #7B2CBF; font-weight: bold; border: 1px solid #E9ECEF; }"
              "QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border: 1px solid #7B2CBF; background-color: #FFFFFF; }"
              "QPushButton[menuBtn=\"true\"] { background-color: transparent; color: #6C757D; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[menuBtn=\"true\"]:hover { color: #212529; background-color: #F8F9FA; border-radius: 8px; }"
              "QPushButton[themeBtn=\"true\"] { background-color: transparent; color: #6C757D; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[themeBtn=\"true\"]:hover { color: #212529; background-color: #F8F9FA; border-radius: 8px; }"
              "QPushButton[logoutBtn=\"true\"] { background-color: transparent; color: #D90429; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[logoutBtn=\"true\"]:hover { background-color: #FFEDF0; border-radius: 8px; }"
              "QPushButton[actionBtn=\"true\"] { background-color: #7B2CBF; color: #FFFFFF; border-radius: 6px; padding: 14px; font-size: 15px; font-weight: bold; margin-top: 15px; }"
              "QPushButton[actionBtn=\"true\"]:hover { background-color: #5A189A; }";
    }
    this->setStyleSheet(css);
    // ЗБЕРЕЖЕННЯ ПАДДІНГУ ДЛЯ QR ПРИ ЗМІНІ ТЕМИ
    qrLabel->setStyleSheet("background-color: #FFFFFF; border: 4px solid #7B2CBF; border-radius: 12px; padding: 15px; margin-top: 20px;");
}

void ClientWindow::closeEvent(QCloseEvent *event) {
    if (trayIcon->isVisible() && !forceQuit) {
        hide();
        event->ignore();
    } else {
        event->accept();
    }
}

void ClientWindow::iconActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        this->showNormal();
        this->activateWindow();
    }
}

void ClientWindow::quitApp() {
    forceQuit = true;
    QApplication::quit();
}

void ClientWindow::loadQrCode(QString data) {
    QString url = "https://api.qrserver.com/v1/create-qr-code/?size=250x250&data=FITUTAN_" + data;
    networkManager->get(QNetworkRequest(QUrl(url)));
}

void ClientWindow::onQrDownloaded(QNetworkReply *reply) {
    if (reply->error() == QNetworkReply::NoError) {
        QByteArray bytes = reply->readAll();
        QPixmap pixmap;
        pixmap.loadFromData(bytes);
        qrLabel->setPixmap(pixmap);
    }
    reply->deleteLater();
}

void ClientWindow::openPurchaseForm(QString tariffName, double tariffPrice) {
    if (tariffName.contains("Студент", Qt::CaseInsensitive)) {
        QMessageBox::information(this, "Студентський тариф", "Увага!\nЦей тариф діє лише за умови пред'явлення діючого студентського квитка адміністратору на рецепції.");
    }
    currentTariffPrice = tariffPrice;
    editSelectedSub->setText(tariffName);

    updateTotalPrice();
    loadUserData();
    storeStackedWidget->setCurrentIndex(1);
}

void ClientWindow::loadFitnessBarProducts() {
    tableProductsCart->setRowCount(0);
    disconnect(tableProductsCart, &QTableWidget::itemChanged, this, &ClientWindow::updateTotalBarPrice);

    QSqlQuery qProd("SELECT name, price, stock_quantity FROM products WHERE stock_quantity > 0");
    int rowIdx = 0;
    while(qProd.next()) {
        tableProductsCart->insertRow(rowIdx);

        QTableWidgetItem *checkItem = new QTableWidgetItem();
        checkItem->setCheckState(Qt::Unchecked);
        tableProductsCart->setItem(rowIdx, 0, checkItem);

        tableProductsCart->setItem(rowIdx, 1, new QTableWidgetItem(qProd.value(0).toString()));

        double originalPrice = qProd.value(1).toDouble();
        double discountedPrice = qRound(originalPrice * 0.9 * 100.0) / 100.0;
        tableProductsCart->setItem(rowIdx, 2, new QTableWidgetItem(QString::number(discountedPrice) + " грн"));

        QSpinBox *sb = new QSpinBox(tableProductsCart);
        sb->setMinimum(1); sb->setMaximum(qProd.value(2).toInt()); sb->setValue(1);
        sb->setFixedWidth(90);
        sb->setAlignment(Qt::AlignCenter);
        tableProductsCart->setCellWidget(rowIdx, 3, sb);

        connect(sb, QOverload<int>::of(&QSpinBox::valueChanged), this, &ClientWindow::updateTotalBarPrice);
        rowIdx++;
    }
    tableProductsCart->resizeColumnToContents(0);
    tableProductsCart->resizeColumnToContents(2);
    tableProductsCart->resizeColumnToContents(3);
    connect(tableProductsCart, &QTableWidget::itemChanged, this, &ClientWindow::updateTotalBarPrice);
    updateTotalBarPrice();
}

void ClientWindow::updateTotalBarPrice() {
    double total = 0.0;
    for (int i = 0; i < tableProductsCart->rowCount(); ++i) {
        if (tableProductsCart->item(i, 0) && tableProductsCart->item(i, 0)->checkState() == Qt::Checked) {
            double price = tableProductsCart->item(i, 2)->text().replace(" грн", "").toDouble();
            QSpinBox *sb = qobject_cast<QSpinBox*>(tableProductsCart->cellWidget(i, 3));
            int qty = sb ? sb->value() : 1;
            total += (price * qty);
        }
    }
    totalPriceBarLabel->setText("Разом до сплати: " + QString::number(total) + " грн");
    if (isRedirectedFromSub) {
        btnBuyProducts->setText(total > 0.0 ? "✅ ПІДТВЕРДИТИ І ПОВЕРНУТИСЬ" : "НАЗАД");
    }
}

void ClientWindow::updateTotalPrice() {
    double totalProductsPrice = 0.0;
    for (int i = 0; i < tableProductsCart->rowCount(); ++i) {
        if (tableProductsCart->item(i, 0) && tableProductsCart->item(i, 0)->checkState() == Qt::Checked) {
            double price = tableProductsCart->item(i, 2)->text().replace(" грн", "").toDouble();
            QSpinBox *sb = qobject_cast<QSpinBox*>(tableProductsCart->cellWidget(i, 3));
            int qty = sb ? sb->value() : 1;
            totalProductsPrice += (price * qty);
        }
    }
    double total = currentTariffPrice + totalProductsPrice;
    totalPriceLabel->setText("Разом до сплати: " + QString::number(total) + " грн");
}

void ClientWindow::buyBarProducts() {
    if (isRedirectedFromSub) {
        // Якщо клієнт прийшов з форми абонемента - просто повертаємо його назад
        stackedWidget->setCurrentIndex(1);
        updateTotalPrice();
        return;
    }

    // Якщо це пряма покупка товарів
    QString itemsBought = "";
    double totalPaid = 0.0;
    int checkedCount = 0;

    for (int i = 0; i < tableProductsCart->rowCount(); ++i) {
        if (tableProductsCart->item(i, 0) && tableProductsCart->item(i, 0)->checkState() == Qt::Checked) {
            QString prodName = tableProductsCart->item(i, 1)->text();
            double price = tableProductsCart->item(i, 2)->text().replace(" грн", "").toDouble();
            QSpinBox *sb = qobject_cast<QSpinBox*>(tableProductsCart->cellWidget(i, 3));
            int qty = sb ? sb->value() : 1;

            itemsBought += QString("\n📦 %1 (%2 шт) — %3 грн").arg(prodName, QString::number(qty), QString::number(price * qty));
            totalPaid += price * qty;
            checkedCount++;

            QSqlQuery updProd;
            updProd.prepare("UPDATE products SET stock_quantity = stock_quantity - ? WHERE name = ?");
            updProd.addBindValue(qty);
            updProd.addBindValue(prodName);
            updProd.exec();
        }
    }

    if (checkedCount == 0) {
        QMessageBox msgWarn(this);
        msgWarn.setWindowTitle("Увага");
        msgWarn.setIcon(QMessageBox::Warning);
        msgWarn.setStyleSheet(isDarkMode ?
                                  "QMessageBox { background-color: #1E1E1E; } QLabel { color: #FFFFFF; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }" :
                                  "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }");
        msgWarn.setText("Оберіть хоча б один товар у кошику!");
        msgWarn.exec();
        return;
    }

    QMessageBox msgOk(this);
    msgOk.setWindowTitle("Успіх");
    msgOk.setStyleSheet(isDarkMode ?
                            "QMessageBox { background-color: #1E1E1E; } QLabel { color: #FFFFFF; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }" :
                            "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }");
    msgOk.setText(QString("✅ Покупку успішно здійснено!%1\n\nЗагальна сума (зі знижкою -10%): %2 грн").arg(itemsBought, QString::number(totalPaid)));
    msgOk.exec();

    QSqlQuery checkTg;
    checkTg.prepare("SELECT telegram_id FROM Clients WHERE user_login = ?");
    checkTg.addBindValue(currentUser);
    if (checkTg.exec() && checkTg.next()) {
        QString tgId = checkTg.value(0).toString();
        if (!tgId.isEmpty()) {
            QString text = QString("🛒 <b>Чек Фітнес-бару (знижка -10%):</b>%1\n\nСума: <b>%2 грн</b>\n\nДякуємо, що обираєте «Титан»!").arg(itemsBought, QString::number(totalPaid));
            QString urlStr = QString("https://api.telegram.org/bot8744606187:AAFBYMy9HDZxP5x1VFndCOOG1DQHsfVuw-o/sendMessage?chat_id=%1&text=%2&parse_mode=HTML")
                                 .arg(tgId, QUrl::toPercentEncoding(text));
            QNetworkAccessManager *pushManager = new QNetworkAccessManager(this);
            pushManager->get(QNetworkRequest(QUrl(urlStr)));
        }
    }

    loadFitnessBarProducts();
}

void ClientWindow::loadUserData() {
    profLogin->setText(currentUser);

    QSqlQuery q;
    q.prepare("SELECT full_name, phone, email, client_type, expiry_date FROM Clients WHERE user_login = ?");
    q.addBindValue(currentUser);

    if(q.exec() && q.next()) {
        profName->setText(q.value(0).toString());
        profPhone->setText(q.value(1).toString());
        profEmail->setText(q.value(2).toString());

        QString type = q.value(3).toString();
        QString expiryStr = q.value(4).toString();
        QDate expDate = QDate::fromString(expiryStr, "dd.MM.yyyy");

        if (type == "Обнулено") {
            qrStatusLabel->setText("❌ Ваш абонемент ОБНУЛЕНО!");
            qrStatusLabel->setStyleSheet("font-size: 20px; color: #D90429; font-weight: bold; border: none;");
            qrExpiryLabel->setText("Причина: Порушення правил фітнес-центру.\nВи можете придбати нову перепустку у вкладці «Тарифи».");
            qrLabel->clear();
            statusLabel->setText("Статус: Обнулено адміністратором ❌");
            statusLabel->setStyleSheet("font-size: 14px; color: #D90429; margin-bottom: 20px; border: none;");
        } else if (type == "Без абонемента" || type.isEmpty() || expDate < QDate::currentDate()) {
            qrStatusLabel->setText("❌ Абонемент недійсний або протермінований");
            qrStatusLabel->setStyleSheet("font-size: 18px; color: #D90429; font-weight: bold; border: none;");
            qrExpiryLabel->setText("Перейдіть у вкладку «Тарифи», щоб оформити нову перепустку.");
            qrLabel->clear();
            statusLabel->setText("Статус: Неактивний ❌");
            statusLabel->setStyleSheet("font-size: 14px; color: #D90429; margin-bottom: 20px; border: none;");
        } else {
            qrStatusLabel->setText("ПОТОЧНИЙ ТАРИФ: " + type.toUpper());
            qrStatusLabel->setStyleSheet("font-size: 22px; color: #7B2CBF; font-weight: 900; border: none;");
            qrExpiryLabel->setText("Дійсний до: " + expiryStr);
            qrExpiryLabel->setStyleSheet("font-size: 18px; color: #A0A0A0; margin-bottom: 20px; border: none;");
            loadQrCode(currentUser);
            statusLabel->setText("Статус абонемента: Активний ✅");
            statusLabel->setStyleSheet("font-size: 16px; color: #2ECC71; font-weight: bold; border: none; margin-bottom: 20px;");
        }

        editFullName->setText(q.value(0).toString());
        editPhone->setText(q.value(1).toString());
    } else {
        qrStatusLabel->setText("❌ У вас немає активного абонемента.");
        qrStatusLabel->setStyleSheet("font-size: 18px; color: #D90429; font-weight: bold; border: none;");
        qrExpiryLabel->setText("Перейдіть у вкладку «Тарифи», щоб оформити перепустку.");
        qrLabel->clear();
        statusLabel->setText("Статус: Активних абонементів немає.");
        statusLabel->setStyleSheet("font-size: 14px; color: #A0A0A0; margin-bottom: 20px; border: none;");
    }
}

void ClientWindow::buySubscription() {
    QString name = editFullName->text();
    QString phone = editPhone->text().replace(" ", "").replace("(", "").replace(")", "").replace("-", "");
    QString sub = editSelectedSub->text();

    QDate today = QDate::currentDate();
    QString dateReg = today.toString("dd.MM.yyyy");

    int visitsLimit = 999;
    QDate expiryDate = today.addDays(1);

    QSqlQuery tariffQ;
    tariffQ.prepare("SELECT duration_days, visits_limit FROM membership_types WHERE name = ?");
    tariffQ.addBindValue(sub);
    if(tariffQ.exec() && tariffQ.next()) {
        int days = tariffQ.value(0).toInt();
        int vLimit = tariffQ.value(1).toInt();
        expiryDate = today.addDays(days);
        if (vLimit > 0) visitsLimit = vLimit;
    }
    QString expiryStr = expiryDate.toString("dd.MM.yyyy");

    if(name.isEmpty() || phone.length() < 13) {
        QMessageBox::warning(this, "Помилка", "Введіть ПІБ та повний номер телефону!");
        return;
    }

    QSqlQuery check;
    check.prepare("SELECT ID_CLIENT, telegram_id FROM Clients WHERE user_login = ?");
    check.addBindValue(currentUser);
    check.exec();

    QSqlQuery q;
    QString tgId = "";
    if(check.next()) {
        tgId = check.value(1).toString();
        q.prepare("UPDATE Clients SET full_name=?, phone=?, client_type=?, registration=?, expiry_date=?, visits_left=? WHERE user_login=?");
        q.addBindValue(name); q.addBindValue(phone); q.addBindValue(sub); q.addBindValue(dateReg); q.addBindValue(expiryStr); q.addBindValue(visitsLimit); q.addBindValue(currentUser);
    } else {
        q.prepare("INSERT INTO Clients (full_name, phone, email, registration, client_type, user_login, expiry_date, visits_left) VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
        q.addBindValue(name); q.addBindValue(phone); q.addBindValue("-"); q.addBindValue(dateReg); q.addBindValue(sub); q.addBindValue(currentUser); q.addBindValue(expiryStr); q.addBindValue(visitsLimit);
    }

    if(q.exec()) {
        QString itemBought = "";
        for (int i = 0; i < tableProductsCart->rowCount(); ++i) {
            if (tableProductsCart->item(i, 0) && tableProductsCart->item(i, 0)->checkState() == Qt::Checked) {
                QString prodName = tableProductsCart->item(i, 1)->text();
                QSpinBox *sb = qobject_cast<QSpinBox*>(tableProductsCart->cellWidget(i, 3));
                int qty = sb ? sb->value() : 1;

                itemBought += QString("\n📦 %1 (%2 шт)").arg(prodName, QString::number(qty));

                QSqlQuery updProd;
                updProd.prepare("UPDATE products SET stock_quantity = stock_quantity - ? WHERE name = ?");
                updProd.addBindValue(qty); updProd.addBindValue(prodName); updProd.exec();
            }
        }

        QMessageBox msgBox(this);
        msgBox.setStyleSheet(isDarkMode ? "QMessageBox { background-color: #1E1E1E; } QLabel { color: #FFFFFF; } QPushButton { background-color: #7B2CBF; color: white; padding: 5px; border-radius: 3px; }" : "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; } QPushButton { background-color: #7B2CBF; color: white; padding: 5px; border-radius: 3px; }");
        msgBox.setWindowTitle("Успіх");
        msgBox.setText("Оплата пройшла успішно!");
        msgBox.exec();

        if (!tgId.isEmpty()) {
            QString text = QString("🎉 <b>Успішна оплата онлайн!</b>\n\nАктивовано абонемент: <b>%1</b>\nДійсний до: %2\nДоступно занять: %3%4\n\nДякуємо, що обираєте «Титан»!")
                               .arg(sub, expiryStr, QString::number(visitsLimit), itemBought);
            QString urlStr = QString("https://api.telegram.org/bot8744606187:AAFBYMy9HDZxP5x1VFndCOOG1DQHsfVuw-o/sendMessage?chat_id=%1&text=%2&parse_mode=HTML")
                                 .arg(tgId, QUrl::toPercentEncoding(text));
            QNetworkAccessManager *pushManager = new QNetworkAccessManager(this);
            pushManager->get(QNetworkRequest(QUrl(urlStr)));
        }

        loadUserData();
        loadFitnessBarProducts(); // Оновити кошик
        stackedWidget->setCurrentIndex(3);
    } else {
        QMessageBox::critical(this, "Помилка БД", "Деталі: " + q.lastError().text());
    }
}

void ClientWindow::saveProfile() {
    QString newLogin = profLogin->text();
    QString name = profName->text();
    QString phone = profPhone->text().replace(" ", "").replace("(", "").replace(")", "").replace("-", "");
    QString email = profEmail->text();

    if(name.isEmpty() || phone.length() < 13 || newLogin.isEmpty()) {
        QMessageBox::warning(this, "Помилка", "Заповніть всі обов'язкові поля!");
        return;
    }

    if (newLogin != currentUser) {
        QSqlQuery checkLogin;
        checkLogin.prepare("SELECT id FROM Users WHERE login = ?");
        checkLogin.addBindValue(newLogin);
        if (checkLogin.exec() && checkLogin.next()) {
            QMessageBox::warning(this, "Помилка", "Цей логін вже зайнятий!");
            return;
        }

        QSqlQuery upUsers;
        upUsers.prepare("UPDATE Users SET login = ? WHERE login = ?");
        upUsers.addBindValue(newLogin);  upUsers.addBindValue(currentUser);
        upUsers.exec();

        QSqlQuery upClients;
        upClients.prepare("UPDATE Clients SET user_login = ? WHERE user_login = ?");
        upClients.addBindValue(newLogin); upUsers.addBindValue(currentUser);
        upClients.exec();

        currentUser = newLogin;
    }

    QSqlQuery check;
    check.prepare("SELECT ID_CLIENT FROM Clients WHERE user_login = ?");
    check.addBindValue(currentUser);
    check.exec();

    QSqlQuery q;
    if(check.next()) {
        q.prepare("UPDATE Clients SET full_name=?, phone=?, email=? WHERE user_login=?");
        q.addBindValue(name); q.addBindValue(phone); q.addBindValue(email); q.addBindValue(currentUser);
    } else {
        QString date = QDate::currentDate().toString("dd.MM.yyyy");
        q.prepare("INSERT INTO Clients (full_name, phone, email, registration, client_type, user_login, expiry_date, visits_left) VALUES (?, ?, ?, ?, ?, ?, ?, 0)");
        q.addBindValue(name); q.addBindValue(phone); q.addBindValue(email); q.addBindValue(date); q.addBindValue("Без абонемента"); q.addBindValue(currentUser); q.addBindValue(date);
    }

    if(q.exec()) {
        QMessageBox::information(this, "Успіх", "Профіль успішно оновлено!");
        loadUserData();
    }
}

void ClientWindow::changePassword() {
    bool ok;
    QString newPass = QInputDialog::getText(this, "Зміна пароля", "Введіть новий пароль:", QLineEdit::Password, "", &ok);
    if (ok && !newPass.isEmpty()) {

        QRegularExpression upperLetter("[A-Z]");
        QRegularExpression digit("[0-9]");
        QRegularExpression specChar("[#@$!%*?&]");

        if (newPass.length() < 6 || !newPass.contains(upperLetter) || !newPass.contains(digit) || !newPass.contains(specChar)) {
            QMessageBox msgBox(this);
            msgBox.setWindowTitle("Помилка безпеки");
            msgBox.setIcon(QMessageBox::Warning);
            msgBox.setStyleSheet(isDarkMode ? "QMessageBox { background-color: #1E1E1E; } QLabel { color: #FFFFFF; }" : "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; }");
            msgBox.setText("<b>Пароль занадто простий!</b><br><br>"
                           "Вимоги до безпеки акаунту:<br>"
                           "• Довжина не менше 6 символів;<br>"
                           "• Мінімум одна велика літера (A-Z);<br>"
                           "• Мінімум одна цифра (0-9);<br>"
                           "• Мінімум один спецсимвол (обов'язково <b>#</b> або @, $, !).");
            msgBox.exec();
            return;
        }

        QSqlQuery q;
        q.prepare("UPDATE Users SET password = ? WHERE login = ?");
        q.addBindValue(newPass); q.addBindValue(currentUser);
        if (q.exec()) {
            QMessageBox::information(this, "Успіх", "Пароль успішно змінено! Дані безпеки оновлено.");
        }
    }
}
