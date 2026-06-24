#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "addclientdialog.h"
#include "loginform.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlTableModel>
#include <QSqlRecord>
#include <QHeaderView>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QApplication>
#include <QStyle>
#include <QDate>
#include <QDateTime>
#include <QSettings>
#include <QPixmap>
#include <QFile>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QUrl>
#include <QCloseEvent>
#include <QFileDialog>
#include <QTextStream>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QDir>
#include <QRegularExpression>
#include <QStringConverter>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , forceQuit(false)
    , lastMaxVisitId(0)
{
    ui->setupUi(this);
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs, true);

    QSettings settings("Fi_TutanTeam", "Fi_TutanApp");
    isDarkMode = settings.value("darkMode", true).toBool();

    trayIconMenu = new QMenu(this);
    QAction *restoreAction = new QAction("Відкрити Адмін-панель", this);
    connect(restoreAction, &QAction::triggered, this, &QWidget::showNormal);
    QAction *quitAction = new QAction("Закрити повністю", this);
    connect(quitAction, &QAction::triggered, this, &MainWindow::quitApp);

    trayIconMenu->addAction(restoreAction);
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(quitAction);

    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setContextMenu(trayIconMenu);
    trayIcon->setIcon(QApplication::style()->standardIcon(QStyle::SP_ComputerIcon));
    connect(trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::iconActivated);
    trayIcon->show();

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("/Users/uzer/Fi_Tutan/build/Qt_6_11_0_for_macOS-Debug/Tutan.db");
    if (!db.open()) return;

    QSqlQuery q;
    q.exec("ALTER TABLE Clients ADD COLUMN status TEXT DEFAULT 'Активний'");
    q.exec("ALTER TABLE Clients ADD COLUMN visits_left INTEGER DEFAULT 0");
    q.exec("ALTER TABLE Clients ADD COLUMN telegram_id TEXT");
    q.exec("CREATE TABLE IF NOT EXISTS Subscriptions_List (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT, price TEXT, duration_days INTEGER)");
    q.exec("ALTER TABLE products ADD COLUMN category TEXT DEFAULT 'Інше'");
    q.exec("CREATE TABLE IF NOT EXISTS visits (id INTEGER PRIMARY KEY AUTOINCREMENT, client_id INTEGER, visit_datetime TEXT)");

    QSqlQuery qMaxVisit("SELECT MAX(id) FROM visits");
    if(qMaxVisit.exec() && qMaxVisit.next()) {
        lastMaxVisitId = qMaxVisit.value(0).toInt();
    }

    if (ui->centralwidget->layout() != nullptr) {
        delete ui->centralwidget->layout();
    }
    QHBoxLayout *mainLayout = new QHBoxLayout(ui->centralwidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ==========================================
    // 1. БІЧНЕ МЕНЮ (ЛОГОТИП КРУГЛИЙ + ТЕКСТ ЗНИЗУ)
    // ==========================================
    QWidget *sidebar = new QWidget(this);
    sidebar->setObjectName("sidebarWidget");
    sidebar->setFixedWidth(220);
    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);

    QLabel *logoPicLabel = new QLabel(sidebar);
    logoPicLabel->setAlignment(Qt::AlignCenter);

    QLabel *logoTextLabel = new QLabel("Fi_Tutan\nAdmin", sidebar);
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

    QPushButton *btnTabClients = new QPushButton("Клієнти", this);
    QPushButton *btnTabTariffs = new QPushButton("Тарифи", this);
    QPushButton *btnTabProducts = new QPushButton("Склад товарів", this);
    QPushButton *btnTabStats = new QPushButton("Статистика", this);
    QPushButton *btnHelp = new QPushButton("Довідка", this);
    btnThemeToggle = new QPushButton("", this);
    QPushButton *btnLogout = new QPushButton("Вихід", this);

    btnTabClients->setProperty("menuBtn", true);
    btnTabTariffs->setProperty("menuBtn", true);
    btnTabProducts->setProperty("menuBtn", true);
    btnTabStats->setProperty("menuBtn", true);
    btnHelp->setProperty("menuBtn", true);
    btnThemeToggle->setProperty("themeBtn", true);
    btnLogout->setProperty("logoutBtn", true);

    sideLayout->addWidget(btnTabClients);
    sideLayout->addWidget(btnTabTariffs);
    sideLayout->addWidget(btnTabProducts);
    sideLayout->addWidget(btnTabStats);
    sideLayout->addWidget(btnHelp);
    sideLayout->addStretch();
    sideLayout->addWidget(btnThemeToggle);
    sideLayout->addWidget(btnLogout);
    sideLayout->addSpacing(20);

    mainLayout->addWidget(sidebar);

    stackedWidget = new QStackedWidget(this);
    mainLayout->addWidget(stackedWidget);

    // ----- СТОРІНКА 1: КЛІЄНТИ -----
    QWidget *pageClients = new QWidget();
    QVBoxLayout *clientsLayout = new QVBoxLayout(pageClients);
    clientsLayout->setContentsMargins(20, 20, 20, 20);

    QHBoxLayout *searchLayout = new QHBoxLayout();
    QLabel *searchIcon = new QLabel("Пошук:", pageClients);
    searchIcon->setProperty("isIcon", true);
    searchBox = new QLineEdit(pageClients);
    searchBox->setPlaceholderText("Введіть ПІБ або телефон...");
    searchLayout->addWidget(searchIcon);
    searchLayout->addWidget(searchBox);
    clientsLayout->addLayout(searchLayout);

    clientsLayout->addWidget(ui->tableViewData);

    modelClients = new QSqlTableModel(this, db);
    modelClients->setTable("Clients");
    modelClients->setEditStrategy(QSqlTableModel::OnFieldChange);
    modelClients->select();
    ui->tableViewData->setModel(modelClients);

    modelClients->setHeaderData(modelClients->fieldIndex("full_name"), Qt::Horizontal, "ПІБ Клієнта");
    modelClients->setHeaderData(modelClients->fieldIndex("phone"), Qt::Horizontal, "Телефон");
    modelClients->setHeaderData(modelClients->fieldIndex("email"), Qt::Horizontal, "Email");
    modelClients->setHeaderData(modelClients->fieldIndex("registration"), Qt::Horizontal, "Реєстрація");
    modelClients->setHeaderData(modelClients->fieldIndex("client_type"), Qt::Horizontal, "Абонемент");
    modelClients->setHeaderData(modelClients->fieldIndex("user_login"), Qt::Horizontal, "Логін");
    modelClients->setHeaderData(modelClients->fieldIndex("expiry_date"), Qt::Horizontal, "Дійсний до");
    modelClients->setHeaderData(modelClients->fieldIndex("status"), Qt::Horizontal, "Статус");
    modelClients->setHeaderData(modelClients->fieldIndex("visits_left"), Qt::Horizontal, "Залишок візитів");

    ui->tableViewData->hideColumn(modelClients->fieldIndex("ID_CLIENT"));
    ui->tableViewData->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->tableViewData->horizontalHeader()->setStretchLastSection(true);
    ui->tableViewData->setSortingEnabled(true);
    ui->tableViewData->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableViewData->setSelectionMode(QAbstractItemView::SingleSelection);

    QHBoxLayout *panelLayout = new QHBoxLayout();
    QPushButton *btnMarkVisit = new QPushButton("Відмітити візит", pageClients);
    QPushButton *btnAdd = new QPushButton("Додати", pageClients);
    QPushButton *btnReset = new QPushButton("Обнулити", pageClients);
    QPushButton *btnBlock = new QPushButton("Блок / Розблок", pageClients);
    QPushButton *btnDel = new QPushButton("Видалити", pageClients);
    QPushButton *btnExportClients = new QPushButton("Експорт CSV", pageClients);
    QPushButton *btnPrintClients = new QPushButton("Друк HTML", pageClients);

    btnMarkVisit->setStyleSheet("QPushButton { background-color: #7B2CBF; color: white; padding: 10px; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #9D4EDD; }");
    btnBlock->setStyleSheet("QPushButton { background-color: #D90429; color: white; padding: 10px; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #EF233C; }");
    btnDel->setStyleSheet("QPushButton { background-color: transparent; color: #D90429; padding: 10px; border: 1px solid #D90429; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #D90429; color: white; }");

    btnAdd->setProperty("actionBtn", true);
    btnReset->setProperty("actionBtn", true);
    btnExportClients->setProperty("actionBtn", true);
    btnPrintClients->setProperty("actionBtn", true);

    panelLayout->addWidget(btnMarkVisit);
    panelLayout->addWidget(btnAdd);
    panelLayout->addWidget(btnReset);
    panelLayout->addWidget(btnBlock);
    panelLayout->addWidget(btnExportClients);
    panelLayout->addWidget(btnPrintClients);
    panelLayout->addStretch();
    panelLayout->addWidget(btnDel);
    clientsLayout->addLayout(panelLayout);
    stackedWidget->addWidget(pageClients);

    // ----- СТОРІНКА 2: ТАРИФИ -----
    QWidget *pageTariffs = new QWidget();
    QVBoxLayout *tariffsLayout = new QVBoxLayout(pageTariffs);
    tariffsLayout->setContentsMargins(20, 20, 20, 20);

    QLabel *tariffsTitle = new QLabel("УПРАВЛІННЯ ТАРИФАМИ", pageTariffs);
    tariffsTitle->setProperty("titleLabel", true);
    tariffsLayout->addWidget(tariffsTitle);

    tableViewTariffs = new QTableView(pageTariffs);
    tariffsLayout->addWidget(tableViewTariffs);

    modelTariffs = new QSqlTableModel(this, db);
    modelTariffs->setTable("membership_types");
    modelTariffs->setEditStrategy(QSqlTableModel::OnFieldChange);
    modelTariffs->select();
    tableViewTariffs->setModel(modelTariffs);

    modelTariffs->setHeaderData(modelTariffs->fieldIndex("name"), Qt::Horizontal, "Назва Тарифу");
    modelTariffs->setHeaderData(modelTariffs->fieldIndex("price"), Qt::Horizontal, "Ціна (Грн)");
    modelTariffs->setHeaderData(modelTariffs->fieldIndex("duration_days"), Qt::Horizontal, "Тривалість (днів)");
    modelTariffs->setHeaderData(modelTariffs->fieldIndex("visits_limit"), Qt::Horizontal, "Ліміт візитів (999 = Безліміт)");
    tableViewTariffs->hideColumn(modelTariffs->fieldIndex("id"));
    tableViewTariffs->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    QHBoxLayout *tariffsPanel = new QHBoxLayout();
    QPushButton *btnAddTariff = new QPushButton("Додати новий тариф", pageTariffs);
    QPushButton *btnDelTariff = new QPushButton("Видалити обраний", pageTariffs);
    QPushButton *btnExportTariffs = new QPushButton("Експорт CSV", pageTariffs);
    QPushButton *btnPrintTariffs = new QPushButton("Друк HTML", pageTariffs);

    btnAddTariff->setStyleSheet("QPushButton { background-color: #7B2CBF; color: white; padding: 10px; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #9D4EDD; }");
    btnDelTariff->setStyleSheet("QPushButton { background-color: transparent; color: #D90429; padding: 10px; border: 1px solid #D90429; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #D90429; color: white; }");

    btnExportTariffs->setProperty("actionBtn", true);
    btnPrintTariffs->setProperty("actionBtn", true);

    tariffsPanel->addWidget(btnAddTariff); tariffsPanel->addWidget(btnExportTariffs); tariffsPanel->addWidget(btnPrintTariffs); tariffsPanel->addStretch(); tariffsPanel->addWidget(btnDelTariff);
    tariffsLayout->addLayout(tariffsPanel);
    stackedWidget->addWidget(pageTariffs);

    // ----- СТОРІНКА 3: СКЛАД ТОВАРІВ -----
    QWidget *pageProducts = new QWidget();
    QVBoxLayout *productsLayout = new QVBoxLayout(pageProducts);
    productsLayout->setContentsMargins(20, 20, 20, 20);

    QHBoxLayout *prodTopLayout = new QHBoxLayout();
    QLabel *catLabel = new QLabel("Фільтр:", pageProducts);
    catLabel->setProperty("isIcon", true);
    comboCategoryFilter = new QComboBox(pageProducts);
    comboCategoryFilter->addItems({"Всі категорії", "Спортивне харчування", "Інвентар", "Одяг та аксесуари", "Інше"});

    prodTopLayout->addWidget(catLabel);
    prodTopLayout->addWidget(comboCategoryFilter);
    prodTopLayout->addStretch();
    productsLayout->addLayout(prodTopLayout);

    tableViewProducts = new QTableView(pageProducts);
    productsLayout->addWidget(tableViewProducts);

    modelProducts = new QSqlTableModel(this, db);
    modelProducts->setTable("products");
    modelProducts->setEditStrategy(QSqlTableModel::OnFieldChange);
    modelProducts->select();
    tableViewProducts->setModel(modelProducts);

    modelProducts->setHeaderData(modelProducts->fieldIndex("name"), Qt::Horizontal, "Назва товару");
    modelProducts->setHeaderData(modelProducts->fieldIndex("price"), Qt::Horizontal, "Ціна (Грн)");
    modelProducts->setHeaderData(modelProducts->fieldIndex("stock_quantity"), Qt::Horizontal, "Кількість (шт)");
    modelProducts->setHeaderData(modelProducts->fieldIndex("category"), Qt::Horizontal, "Категорія");
    tableViewProducts->hideColumn(modelProducts->fieldIndex("id"));
    tableViewProducts->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    QHBoxLayout *productsPanel = new QHBoxLayout();
    QPushButton *btnAddProduct = new QPushButton("Додати товар", pageProducts);
    QPushButton *btnDelProduct = new QPushButton("Видалити обраний", pageProducts);
    QPushButton *btnExportProducts = new QPushButton("Експорт CSV", pageProducts);
    QPushButton *btnPrintProducts = new QPushButton("Друк HTML", pageProducts);

    btnAddProduct->setStyleSheet("QPushButton { background-color: #7B2CBF; color: white; padding: 10px; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #9D4EDD; }");
    btnDelProduct->setStyleSheet("QPushButton { background-color: transparent; color: #D90429; padding: 10px; border: 1px solid #D90429; border-radius: 5px; font-weight: bold; } QPushButton:hover { background-color: #D90429; color: white; }");

    btnExportProducts->setProperty("actionBtn", true);
    btnPrintProducts->setProperty("actionBtn", true);

    productsPanel->addWidget(btnAddProduct); productsPanel->addWidget(btnExportProducts); productsPanel->addWidget(btnPrintProducts); productsPanel->addStretch(); productsPanel->addWidget(btnDelProduct);
    productsLayout->addLayout(productsPanel);
    stackedWidget->addWidget(pageProducts);

    // ----- СТОРІНКА 4: СТАТИСТИКА -----
    QWidget *pageStats = new QWidget();
    QVBoxLayout *statsLayout = new QVBoxLayout(pageStats);
    statsLayout->setContentsMargins(20, 20, 20, 20);

    QLabel *statsTitle = new QLabel("АНАЛІТИЧНИЙ ДАШБОРД", pageStats);
    statsTitle->setProperty("titleLabel", true);
    statsTitle->setAlignment(Qt::AlignCenter);
    statsLayout->addWidget(statsTitle);

    QHBoxLayout *tablesLayout = new QHBoxLayout();

    QVBoxLayout *vLayout1 = new QVBoxLayout();
    QLabel *lblTopClients = new QLabel("ТОП-3 Найактивніших клієнтів", pageStats);
    lblTopClients->setProperty("isIcon", true);
    QHBoxLayout *statsVisitsTools = new QHBoxLayout();
    QPushButton *btnExportStatsVisits = new QPushButton("Експорт CSV", pageStats);
    QPushButton *btnPrintStatsVisits = new QPushButton("Друк HTML", pageStats);
    btnExportStatsVisits->setProperty("actionBtn", true);
    btnPrintStatsVisits->setProperty("actionBtn", true);
    statsVisitsTools->addWidget(btnExportStatsVisits);
    statsVisitsTools->addWidget(btnPrintStatsVisits);
    statsVisitsTools->addStretch();
    tableViewStatsVisits = new QTableView(pageStats);
    tableViewStatsVisits->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    modelStatsVisits = new QSqlQueryModel(this);
    tableViewStatsVisits->setModel(modelStatsVisits);
    vLayout1->addWidget(lblTopClients);
    vLayout1->addLayout(statsVisitsTools);
    vLayout1->addWidget(tableViewStatsVisits);

    QVBoxLayout *vLayout2 = new QVBoxLayout();
    QLabel *lblTopSubs = new QLabel("ТОП-3 Популярних абонементів", pageStats);
    lblTopSubs->setProperty("isIcon", true);
    QHBoxLayout *statsSubsTools = new QHBoxLayout();
    QPushButton *btnExportStatsSubs = new QPushButton("Експорт CSV", pageStats);
    QPushButton *btnPrintStatsSubs = new QPushButton("Друк HTML", pageStats);
    btnExportStatsSubs->setProperty("actionBtn", true);
    btnPrintStatsSubs->setProperty("actionBtn", true);
    statsSubsTools->addWidget(btnExportStatsSubs);
    statsSubsTools->addWidget(btnPrintStatsSubs);
    statsSubsTools->addStretch();
    tableViewStatsMemberships = new QTableView(pageStats);
    tableViewStatsMemberships->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    modelStatsMemberships = new QSqlQueryModel(this);
    tableViewStatsMemberships->setModel(modelStatsMemberships);
    vLayout2->addWidget(lblTopSubs);
    vLayout2->addLayout(statsSubsTools);
    vLayout2->addWidget(tableViewStatsMemberships);

    tablesLayout->addLayout(vLayout1);
    tablesLayout->addSpacing(20);
    tablesLayout->addLayout(vLayout2);

    statsLayout->addLayout(tablesLayout);
    stackedWidget->addWidget(pageStats);

    // ----- СТОРІНКА 5: ДОВІДКА АДМІНА -----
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
        "<h2 style='color: #9D4EDD;'>Система управління Fi_Tutan CRM</h2>"
        "<b>Версія:</b> 1.0<br>"
        "<b>Розробник:</b> Небелиця Ігор Сергійович<br><br>"
        "<b>Короткий посібник:</b><br>"
        "• <b>Клієнти:</b> Тут ви можете додавати користувачів, блокувати їх або списувати візити вручну.<br>"
        "• <b>Тарифи та Склад:</b> Управління цінами, тривалістю пакетів та наявністю спортивного харчування.<br>"
        "• <b>Статистика:</b> Автоматичний підрахунок найактивніших відвідувачів та популярних тарифів.<br>"
        "• <b>Telegram Бот:</b> Використовуйте бота для швидкого сканування QR-кодів на рецепції та розсилки."
        "</div>"
        );

    helpLayout->addStretch();
    helpLayout->addWidget(helpTitle);
    helpLayout->addWidget(helpText);
    helpLayout->addStretch();
    stackedWidget->addWidget(pageHelp);

    loadStatistics();
    applyTheme();

    // ==========================================
    // ВИДАЛЕНО ТАЙМЕР-СЛУХАЧ, ЯКИЙ ВИКИДАВ ЗАЙВЕ ВІКНО КЛІЄНТУ
    // Залишився лише адмінський слухач
    // ==========================================
    visitMonitorTimer = new QTimer(this);
    connect(visitMonitorTimer, &QTimer::timeout, this, &MainWindow::checkNewVisits);
    visitMonitorTimer->start(2000);

    connect(btnThemeToggle, &QPushButton::clicked, this, &MainWindow::toggleTheme);
    connect(btnTabClients, &QPushButton::clicked, this, [=](){ stackedWidget->setCurrentIndex(0); });
    connect(btnTabTariffs, &QPushButton::clicked, this, [=](){ stackedWidget->setCurrentIndex(1); });
    connect(btnTabProducts, &QPushButton::clicked, this, [=](){ stackedWidget->setCurrentIndex(2); });
    connect(btnTabStats, &QPushButton::clicked, this, [=](){ loadStatistics(); stackedWidget->setCurrentIndex(3); });
    connect(btnHelp, &QPushButton::clicked, this, [=](){ stackedWidget->setCurrentIndex(4); });

    connect(btnLogout, &QPushButton::clicked, this, [=](){
        forceQuit = true;
        trayIcon->hide();
        LoginForm *loginForm = new LoginForm();
        loginForm->show();
        this->close();
    });

    connect(searchBox, &QLineEdit::textChanged, this, [=](const QString &text){
        QString filter = QString("full_name LIKE '%%1%' OR phone LIKE '%%1%'").arg(text);
        modelClients->setFilter(filter);
        modelClients->select();
    });

    connect(comboCategoryFilter, &QComboBox::currentTextChanged, this, [=](const QString &text){
        if (text == "Всі категорії") modelProducts->setFilter("");
        else modelProducts->setFilter(QString("category = '%1'").arg(text));
        modelProducts->select();
    });

    connect(btnAdd, &QPushButton::clicked, this, [=](){
        AddClientDialog *dialog = new AddClientDialog(this);
        dialog->setStyleSheet(isDarkMode ?
                                  "QDialog { background-color: #1E1E1E; color: #FFFFFF; } QLabel { color: #FFFFFF; font-size: 14px; } QLineEdit, QComboBox, QSpinBox { background-color: #252525; color: #FFFFFF; border: 1px solid #333333; border-radius: 6px; padding: 8px; } QPushButton { background-color: #7B2CBF; color: #FFFFFF; padding: 8px 20px; border-radius: 4px; font-weight: bold; } QPushButton:hover { background-color: #9D4EDD; }" :
                                  "QDialog { background-color: #FFFFFF; color: #212529; } QLabel { color: #212529; font-size: 14px; } QLineEdit, QComboBox, QSpinBox { background-color: #FFFFFF; color: #212529; border: 1px solid #CED4DA; border-radius: 6px; padding: 8px; } QPushButton { background-color: #7B2CBF; color: #FFFFFF; padding: 8px 20px; border-radius: 4px; font-weight: bold; } QPushButton:hover { background-color: #5A189A; }");
        if(dialog->exec()) { modelClients->select(); loadStatistics(); }
    });

    connect(btnDel, &QPushButton::clicked, this, [=](){
        QModelIndexList selected = ui->tableViewData->selectionModel()->selectedRows();
        if(selected.isEmpty()) return;
        modelClients->removeRow(selected.first().row());
        modelClients->submitAll();
        modelClients->select();
        loadStatistics();
    });

    connect(btnMarkVisit, &QPushButton::clicked, this, &MainWindow::markVisit);
    connect(btnBlock, &QPushButton::clicked, this, &MainWindow::blockClient);
    connect(btnReset, &QPushButton::clicked, this, &MainWindow::resetSubscription);
    connect(btnAddTariff, &QPushButton::clicked, this, &MainWindow::addNewTariff);
    connect(btnDelTariff, &QPushButton::clicked, this, &MainWindow::deleteTariff);
    connect(btnAddProduct, &QPushButton::clicked, this, &MainWindow::addNewProduct);
    connect(btnDelProduct, &QPushButton::clicked, this, &MainWindow::deleteProduct);
    connect(btnExportClients, &QPushButton::clicked, this, [=](){ exportTableToCsv(modelClients, ui->tableViewData, "clients.csv"); });
    connect(btnPrintClients, &QPushButton::clicked, this, [=](){ printTableAsHtml(modelClients, ui->tableViewData, "Клієнти"); });
    connect(btnExportTariffs, &QPushButton::clicked, this, [=](){ exportTableToCsv(modelTariffs, tableViewTariffs, "tariffs.csv"); });
    connect(btnPrintTariffs, &QPushButton::clicked, this, [=](){ printTableAsHtml(modelTariffs, tableViewTariffs, "Тарифи"); });
    connect(btnExportProducts, &QPushButton::clicked, this, [=](){ exportTableToCsv(modelProducts, tableViewProducts, "products.csv"); });
    connect(btnPrintProducts, &QPushButton::clicked, this, [=](){ printTableAsHtml(modelProducts, tableViewProducts, "Склад товарів"); });
    connect(btnExportStatsVisits, &QPushButton::clicked, this, [=](){ exportTableToCsv(modelStatsVisits, tableViewStatsVisits, "stats_visits.csv"); });
    connect(btnPrintStatsVisits, &QPushButton::clicked, this, [=](){ printTableAsHtml(modelStatsVisits, tableViewStatsVisits, "ТОП-3 Найактивніших клієнтів"); });
    connect(btnExportStatsSubs, &QPushButton::clicked, this, [=](){ exportTableToCsv(modelStatsMemberships, tableViewStatsMemberships, "stats_memberships.csv"); });
    connect(btnPrintStatsSubs, &QPushButton::clicked, this, [=](){ printTableAsHtml(modelStatsMemberships, tableViewStatsMemberships, "ТОП-3 Популярних абонементів"); });
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::exportTableToCsv(QAbstractItemModel *model, QTableView *view, const QString &defaultFileName) {
    if (!model) return;

    QString fileName = QFileDialog::getSaveFileName(this, "Зберегти таблицю CSV", defaultFileName, "CSV файли (*.csv)");
    if (fileName.isEmpty()) return;
    if (!fileName.endsWith(".csv", Qt::CaseInsensitive)) fileName += ".csv";

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Помилка", "Не вдалося створити файл: " + file.errorString());
        return;
    }

    auto csvCell = [](QString value) {
        value.replace("\"", "\"\"");
        if (value.contains(';') || value.contains('\n') || value.contains('\r') || value.contains('"')) {
            value = "\"" + value + "\"";
        }
        return value;
    };

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    QStringList headers;
    for (int col = 0; col < model->columnCount(); ++col) {
        if (view && view->isColumnHidden(col)) continue;
        headers << csvCell(model->headerData(col, Qt::Horizontal, Qt::DisplayRole).toString());
    }
    out << headers.join(";") << "\n";

    for (int row = 0; row < model->rowCount(); ++row) {
        QStringList values;
        for (int col = 0; col < model->columnCount(); ++col) {
            if (view && view->isColumnHidden(col)) continue;
            values << csvCell(model->data(model->index(row, col), Qt::DisplayRole).toString());
        }
        out << values.join(";") << "\n";
    }

    file.close();
    QMessageBox::information(this, "Готово", "Таблицю експортовано:\n" + fileName);
}

void MainWindow::printTableAsHtml(QAbstractItemModel *model, QTableView *view, const QString &title) {
    if (!model) return;

    QString safeTitle = title;
    safeTitle.replace(QRegularExpression("[^A-Za-zА-Яа-яІіЇїЄєҐґ0-9_ -]"), "_");

    QString dirPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (dirPath.isEmpty()) dirPath = QDir::tempPath();
    QString fileName = dirPath + "/" + safeTitle.replace(" ", "_") + "_print.html";

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Помилка", "Не вдалося створити файл для друку: " + file.errorString());
        return;
    }

    auto htmlCell = [](QString value) {
        value.replace("&", "&amp;");
        value.replace("<", "&lt;");
        value.replace(">", "&gt;");
        value.replace("\"", "&quot;");
        value.replace("\n", "<br>");
        return value;
    };

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>" << htmlCell(title) << "</title>"
        << "<style>"
        << "body{font-family:Arial,sans-serif;color:#212529;margin:24px;}"
        << "h1{text-align:center;color:#5A189A;font-size:22px;}"
        << "table{width:100%;border-collapse:collapse;margin-top:18px;font-size:12px;}"
        << "th{background:#7B2CBF;color:white;border:1px solid #5A189A;padding:8px;text-align:left;}"
        << "td{border:1px solid #CED4DA;padding:7px;}"
        << "tr:nth-child(even){background:#F8F9FA;}"
        << "@media print{body{margin:10mm;}button{display:none;}}"
        << "</style></head><body>"
        << "<button onclick='window.print()' style='background:#7B2CBF;color:white;border:0;border-radius:6px;padding:10px 18px;font-weight:bold;'>Друкувати</button>"
        << "<h1>" << htmlCell(title) << "</h1><table><thead><tr>";

    for (int col = 0; col < model->columnCount(); ++col) {
        if (view && view->isColumnHidden(col)) continue;
        out << "<th>" << htmlCell(model->headerData(col, Qt::Horizontal, Qt::DisplayRole).toString()) << "</th>";
    }
    out << "</tr></thead><tbody>";

    for (int row = 0; row < model->rowCount(); ++row) {
        out << "<tr>";
        for (int col = 0; col < model->columnCount(); ++col) {
            if (view && view->isColumnHidden(col)) continue;
            out << "<td>" << htmlCell(model->data(model->index(row, col), Qt::DisplayRole).toString()) << "</td>";
        }
        out << "</tr>";
    }

    out << "</tbody></table></body></html>";
    file.close();

    QDesktopServices::openUrl(QUrl::fromLocalFile(fileName));
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (trayIcon->isVisible() && !forceQuit) {
        hide();
        event->ignore();
    } else {
        event->accept();
    }
}

void MainWindow::iconActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        this->showNormal();
        this->activateWindow();
    }
}

void MainWindow::quitApp() {
    forceQuit = true;
    QApplication::quit();
}

void MainWindow::checkNewVisits() {
    QSqlQuery q;
    if(q.exec("SELECT id, client_id FROM visits ORDER BY id DESC LIMIT 1") && q.next()) {
        int currentMaxId = q.value(0).toInt();
        int clientId = q.value(1).toInt();

        if (currentMaxId > lastMaxVisitId && currentMaxId > 0) {
            lastMaxVisitId = currentMaxId;

            if (!this->isVisible()) {
                return;
            }

            QSqlQuery qClient;
            qClient.prepare("SELECT full_name, client_type, expiry_date, visits_left, status FROM Clients WHERE ID_CLIENT = ?");
            qClient.addBindValue(clientId);

            if (qClient.exec() && qClient.next()) {
                QString name = qClient.value(0).toString();
                QString type = qClient.value(1).toString();
                QString expiry = qClient.value(2).toString();
                int left = qClient.value(3).toInt();
                QString clientStatus = qClient.value(4).toString();

                modelClients->select();
                loadStatistics();

                QMessageBox msgBox(this);
                msgBox.setWindowTitle("Реєстрація відвідування");

                msgBox.setStyleSheet(isDarkMode ?
                                         "QMessageBox { background-color: #1E1E1E; color: #FFFFFF; } QLabel { color: #FFFFFF; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }" :
                                         "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }");

                if (clientStatus == "Заблокований") {
                    msgBox.setIcon(QMessageBox::Critical);
                    msgBox.setText(QString("🚫 ВХІД ЗАБОРОНЕНО!\n\nКлієнт: %1\nСтатус: В акаунті зафіксовано БЛОКУВАННЯ.").arg(name));
                } else if (type.contains("Протерміновано") || type.contains("Обнулено")) {
                    msgBox.setIcon(QMessageBox::Warning);
                    msgBox.setText(QString("❌ ВХІД ЗАБОРОНЕНО!\n\nКлієнт: %1\nПричина: %2").arg(name, type));
                } else {
                    msgBox.setIcon(QMessageBox::Information);
                    msgBox.setText(QString("Фіксація візиту за абонементом.\n\nКлієнт: %1\nТариф: %2\nДійсний до: %3\nЗалишок занять: %4")
                                       .arg(name, type, expiry, QString::number(left)));
                }
                msgBox.exec();
            }
        }
    }
}

void MainWindow::toggleTheme() {
    isDarkMode = !isDarkMode;
    QSettings settings("Fi_TutanTeam", "Fi_TutanApp");
    settings.setValue("darkMode", isDarkMode);
    applyTheme();
}

void MainWindow::applyTheme() {
    QString css;
    if (isDarkMode) {
        btnThemeToggle->setText("⚪ Змінити тему");
        css = "QMainWindow { background-color: #121212; }"
              "QWidget#sidebarWidget { background-color: #1A1A1A; border-right: 1px solid #333333; }"
              "QLabel { color: #FFFFFF; }"
              "QLabel[titleLabel=\"true\"] { color: #9D4EDD; font-size: 20px; font-weight: 900; letter-spacing: 1px; }"
              "QLabel[isIcon=\"true\"] { color: #A0A0A0; font-size: 14px; font-weight: bold; }"
              "QWidget[cardWidget=\"true\"] { background-color: #1E1E1E; border: 1px solid #333333; border-radius: 10px; }"
              "QTableView { background-color: #1E1E1E; color: #FFFFFF; gridline-color: #333333; selection-background-color: #7B2CBF; border: none; font-size: 13px; }"
              "QHeaderView::section { background-color: #2D2D2D; color: #9D4EDD; font-weight: bold; border: 1px solid #333333; padding: 6px; }"
              "QLineEdit, QComboBox { background-color: #1E1E1E; color: #FFFFFF; border: 1px solid #333333; border-radius: 6px; padding: 10px; font-size: 14px; }"
              "QLineEdit:focus, QComboBox:focus { border: 1px solid #9D4EDD; background-color: #252525; }"
              "QComboBox::drop-down { border: none; }"
              "QPushButton[menuBtn=\"true\"] { background-color: transparent; color: #A0A0A0; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[menuBtn=\"true\"]:hover { color: #FFFFFF; background-color: #252525; border-radius: 8px; }"
              "QPushButton[themeBtn=\"true\"] { background-color: transparent; color: #A0A0A0; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[themeBtn=\"true\"]:hover { color: #FFFFFF; background-color: #252525; border-radius: 8px; }"
              "QPushButton[logoutBtn=\"true\"] { background-color: transparent; color: #D90429; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[logoutBtn=\"true\"]:hover { background-color: #2A1A1A; border-radius: 8px; }"
              "QPushButton[actionBtn=\"true\"] { background-color: #2D2D2D; color: #FFFFFF; border: 1px solid #555555; padding: 10px; border-radius: 5px; font-weight: bold; }"
              "QPushButton[actionBtn=\"true\"]:hover { background-color: #333333; }";
    } else {
        btnThemeToggle->setText("⚫ Змінити тему");
        css = "QMainWindow { background-color: #F8F9FA; }"
              "QWidget#sidebarWidget { background-color: #FFFFFF; border-right: 1px solid #E9ECEF; }"
              "QLabel { color: #212529; }"
              "QLabel[titleLabel=\"true\"] { color: #7B2CBF; font-size: 20px; font-weight: 900; letter-spacing: 1px; }"
              "QLabel[isIcon=\"true\"] { color: #6C757D; font-size: 14px; font-weight: bold; }"
              "QWidget[cardWidget=\"true\"] { background-color: #FFFFFF; border: 1px solid #CED4DA; border-radius: 10px; }"
              "QTableView { background-color: #FFFFFF; color: #212529; gridline-color: #E9ECEF; selection-background-color: #7B2CBF; selection-color: white; border: 1px solid #E9ECEF; font-size: 13px; }"
              "QHeaderView::section { background-color: #F8F9FA; color: #7B2CBF; font-weight: bold; border: 1px solid #E9ECEF; padding: 6px; }"
              "QLineEdit, QComboBox { background-color: #FFFFFF; color: #212529; border: 1px solid #CED4DA; border-radius: 6px; padding: 10px; font-size: 14px; }"
              "QLineEdit:focus, QComboBox:focus { border: 1px solid #7B2CBF; }"
              "QComboBox::drop-down { border: none; }"
              "QPushButton[menuBtn=\"true\"] { background-color: transparent; color: #6C757D; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[menuBtn=\"true\"]:hover { color: #212529; background-color: #F8F9FA; border-radius: 8px; }"
              "QPushButton[themeBtn=\"true\"] { background-color: transparent; color: #6C757D; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[themeBtn=\"true\"]:hover { color: #212529; background-color: #F8F9FA; border-radius: 8px; }"
              "QPushButton[logoutBtn=\"true\"] { background-color: transparent; color: #D90429; font-size: 15px; font-weight: bold; text-align: left; padding: 15px 20px; border: none; }"
              "QPushButton[logoutBtn=\"true\"]:hover { background-color: #FFEDF0; border-radius: 8px; }"
              "QPushButton[actionBtn=\"true\"] { background-color: #FFFFFF; color: #212529; border: 1px solid #CED4DA; padding: 10px; border-radius: 5px; font-weight: bold; }"
              "QPushButton[actionBtn=\"true\"]:hover { background-color: #F8F9FA; }";
    }
    this->setStyleSheet(css);
}

void MainWindow::loadStatistics() {
    QString queryVisits = "SELECT Clients.full_name AS 'ПІБ Клієнта', COUNT(visits.id) AS 'Всього візитів' "
                          "FROM visits "
                          "JOIN Clients ON visits.client_id = Clients.ID_CLIENT "
                          "GROUP BY visits.client_id "
                          "ORDER BY COUNT(visits.id) DESC "
                          "LIMIT 3";
    modelStatsVisits->setQuery(queryVisits);

    QString querySubs = "SELECT client_type AS 'Тип абонемента', COUNT(ID_CLIENT) AS 'Кількість клієнтів' "
                        "FROM Clients "
                        "WHERE client_type != 'Без абонемента' AND client_type NOT LIKE '%Обнулено%' "
                        "GROUP BY client_type "
                        "ORDER BY COUNT(ID_CLIENT) DESC "
                        "LIMIT 3";
    modelStatsMemberships->setQuery(querySubs);
}

void MainWindow::markVisit() {
    QModelIndexList selected = ui->tableViewData->selectionModel()->selectedRows();
    if(selected.isEmpty()) {
        QMessageBox msgWarn(this);
        msgWarn.setWindowTitle("Увага");
        msgWarn.setIcon(QMessageBox::Warning);
        msgWarn.setStyleSheet(isDarkMode ?
                                  "QMessageBox { background-color: #1E1E1E; color: #FFFFFF; } QLabel { color: #FFFFFF; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }" :
                                  "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }");
        msgWarn.setText("Оберіть клієнта в таблиці!");
        msgWarn.exec();
        return;
    }

    int row = selected.first().row();
    QSqlRecord record = modelClients->record(row);
    int id = record.value("ID_CLIENT").toInt();
    QString type = record.value("client_type").toString();
    QString status = record.value("status").toString();
    QString expiryStr = record.value("expiry_date").toString();
    int visitsLeft = record.value("visits_left").toInt();

    if (status == "Заблокований") {
        QMessageBox msgErr(this);
        msgErr.setWindowTitle("Помилка");
        msgErr.setIcon(QMessageBox::Critical);
        msgErr.setStyleSheet(isDarkMode ?
                                 "QMessageBox { background-color: #1E1E1E; color: #FFFFFF; } QLabel { color: #FFFFFF; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }" :
                                 "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }");
        msgErr.setText("Цей клієнт заблокований у системі!");
        msgErr.exec();
        return;
    }

    QDate expDate = QDate::fromString(expiryStr, "dd.MM.yyyy");
    if (type == "Без абонемента" || type.contains("Обнулено") || expDate < QDate::currentDate()) {
        QMessageBox msgErr(this);
        msgErr.setWindowTitle("Помилка");
        msgErr.setIcon(QMessageBox::Critical);
        msgErr.setStyleSheet(isDarkMode ?
                                 "QMessageBox { background-color: #1E1E1E; color: #FFFFFF; } QLabel { color: #FFFFFF; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }" :
                                 "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }");
        msgErr.setText("Абонемент недійсний!");
        msgErr.exec();
        return;
    }

    visitsLeft -= 1;
    QString now = QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss");

    QSqlQuery q;
    q.prepare("UPDATE Clients SET visits_left = ? WHERE ID_CLIENT = ?");
    q.addBindValue(visitsLeft); q.addBindValue(id);
    q.exec();

    q.prepare("INSERT INTO visits (client_id, visit_datetime) VALUES (?, ?)");
    q.addBindValue(id); q.addBindValue(now);

    if(q.exec()) {
        lastMaxVisitId = q.lastInsertId().toInt();
    }

    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Успіх");
    msgBox.setStyleSheet(isDarkMode ?
                             "QMessageBox { background-color: #1E1E1E; color: #FFFFFF; } QLabel { color: #FFFFFF; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }" :
                             "QMessageBox { background-color: #FFFFFF; } QLabel { color: #212529; font-size: 14px; } QPushButton { background-color: #7B2CBF; color: white; padding: 8px 20px; border-radius: 4px; font-weight: bold; }");
    msgBox.setText(QString("Візит клієнта <b>%1</b> успішно відмічено вручну!<br><br>Залишилось занять: <b>%2</b>").arg(record.value("full_name").toString(), QString::number(visitsLeft)));
    msgBox.exec();

    modelClients->select();
}

void MainWindow::blockClient() {
    QModelIndexList selected = ui->tableViewData->selectionModel()->selectedRows();
    if(selected.isEmpty()) return;

    int row = selected.first().row();
    QSqlRecord record = modelClients->record(row);
    int id = record.value("ID_CLIENT").toInt();
    QString currentStatus = record.value("status").toString();
    QString tgId = record.value("telegram_id").toString();

    QString newStatus = (currentStatus == "Заблокований") ? "Активний" : "Заблокований";

    QSqlQuery q;
    q.prepare("UPDATE Clients SET status = ? WHERE ID_CLIENT = ?");
    q.addBindValue(newStatus); q.addBindValue(id);

    if(q.exec()) {
        modelClients->select();

        if (!tgId.isEmpty()) {
            QString text = (newStatus == "Заблокований")
                               ? "🚫 <b>Ваш акаунт ЗАБЛОКОВАНО!</b>\nДоступ до фітнес-центру обмежено через порушення внутрішніх правил комплексу."
                               : "✅ <b>Ваш акаунт успішно РОЗБЛОКОВАНО!</b>\nЛаскаво просимо назад до залу.";

            QString urlStr = QString("https://api.telegram.org/bot8744606187:AAFBYMy9HDZxP5x1VFndCOOG1DQHsfVuw-o/sendMessage?chat_id=%1&text=%2&parse_mode=HTML")
                                 .arg(tgId, QUrl::toPercentEncoding(text));
            QNetworkAccessManager *manager = new QNetworkAccessManager(this);
            manager->get(QNetworkRequest(QUrl(urlStr)));
        }
    }
}

void MainWindow::resetSubscription() {
    QModelIndexList selected = ui->tableViewData->selectionModel()->selectedRows();
    if(selected.isEmpty()) return;

    int row = selected.first().row();
    QSqlRecord record = modelClients->record(row);
    int id = record.value("ID_CLIENT").toInt();
    QString tgId = record.value("telegram_id").toString();

    QString yesterday = QDate::currentDate().addDays(-1).toString("dd.MM.yyyy");

    QSqlQuery q;
    q.prepare("UPDATE Clients SET client_type = 'Обнулено', expiry_date = ?, visits_left = 0 WHERE ID_CLIENT = ?");
    q.addBindValue(yesterday); q.addBindValue(id);

    if(q.exec()) {
        modelClients->select();
        loadStatistics();

        if (!tgId.isEmpty()) {
            QString text = "⚠️ <b>Ваш абонемент ОБНУЛЕНО!</b>\nДію поточної перепустки анульовано адміністрацією фітнес-центру.";
            QString urlStr = QString("https://api.telegram.org/bot8744606187:AAFBYMy9HDZxP5x1VFndCOOG1DQHsfVuw-o/sendMessage?chat_id=%1&text=%2&parse_mode=HTML")
                                 .arg(tgId, QUrl::toPercentEncoding(text));
            QNetworkAccessManager *manager = new QNetworkAccessManager(this);
            manager->get(QNetworkRequest(QUrl(urlStr)));
        }
    }
}

void MainWindow::addNewTariff() {
    int row = modelTariffs->rowCount();
    modelTariffs->insertRow(row);
    modelTariffs->setData(modelTariffs->index(row, modelTariffs->fieldIndex("name")), "Новий тариф");
    modelTariffs->setData(modelTariffs->index(row, modelTariffs->fieldIndex("price")), 0.0);
    modelTariffs->setData(modelTariffs->index(row, modelTariffs->fieldIndex("duration_days")), 30);
    modelTariffs->setData(modelTariffs->index(row, modelTariffs->fieldIndex("visits_limit")), 999);
    modelTariffs->submitAll();
}

void MainWindow::deleteTariff() {
    QModelIndexList selected = tableViewTariffs->selectionModel()->selectedRows();
    if(selected.isEmpty()) return;
    modelTariffs->removeRow(selected.first().row());
    modelTariffs->submitAll();
    modelTariffs->select();
}

void MainWindow::addNewProduct() {
    int row = modelProducts->rowCount();
    modelProducts->insertRow(row);
    modelProducts->setData(modelProducts->index(row, modelProducts->fieldIndex("name")), "Новий товар");
    modelProducts->setData(modelProducts->index(row, modelProducts->fieldIndex("price")), 0.0);
    modelProducts->setData(modelProducts->index(row, modelProducts->fieldIndex("stock_quantity")), 10);
    modelProducts->setData(modelProducts->index(row, modelProducts->fieldIndex("category")), "Інше");
    modelProducts->submitAll();
}

void MainWindow::deleteProduct() {
    QModelIndexList selected = tableViewProducts->selectionModel()->selectedRows();
    if(selected.isEmpty()) return;
    modelProducts->removeRow(selected.first().row());
    modelProducts->submitAll();
    modelProducts->select();
}
