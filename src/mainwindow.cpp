#include "mainwindow.h"
#include "systeminfo.h"
#include "javamanager.h"
#include "minecraftversionmanager.h"
#include "javaruntimeinstaller.h"
#include "minecraftlauncher.h"
#include "minecraftinstaller.h"

#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QComboBox>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListView>
#include <QMessageBox>
#include <QInputDialog>
#include <QApplication>
#include <QClipboard>
#include <QRegularExpression>
#include <QSaveFile>
#include <QCryptographicHash>
#include <QFileInfo>
#include <QImageReader>
#include <QPushButton>
#include <QProgressBar>
#include <QSettings>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QSizePolicy>
#include <QScrollArea>
#include <QUrl>
#include <QUrlQuery>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVBoxLayout>

static QString saveSystemReport(const SystemInfo &info)
{
    const QString reportPath = QDir(appDataDirectory()).filePath("system-info.txt");
    QFile report(reportPath);
    if (!report.open(QIODevice::WriteOnly | QIODevice::Text))
        return QString();

    report.write(info.report().toUtf8());
    report.close();
    return reportPath;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), pages(0), statusLabel(0)
{
    setWindowTitle("Kryvoryn");
#ifdef Q_OS_ANDROID
    resize(390, 760);
    setMinimumSize(320, 480);
#else
    resize(1000, 650);
    setMinimumSize(760, 500);
#endif

    QWidget *root = new QWidget(this);
    root->setObjectName("root");
    QVBoxLayout *layout = new QVBoxLayout(root);
#ifdef Q_OS_ANDROID
    layout->setContentsMargins(7, 7, 7, 7);
    layout->setSpacing(7);
#else
    layout->setContentsMargins(18, 14, 18, 12);
    layout->setSpacing(10);
#endif

    QFrame *topbar = new QFrame(root);
    topbar->setObjectName("sidebar");
    QVBoxLayout *topbarLayout = new QVBoxLayout(topbar);
#ifdef Q_OS_ANDROID
    topbarLayout->setContentsMargins(10, 7, 10, 7);
    topbarLayout->setSpacing(5);
#else
    topbarLayout->setContentsMargins(16, 10, 16, 8);
    topbarLayout->setSpacing(7);
#endif
    QHBoxLayout *brandLayout = new QHBoxLayout;
    QLabel *brand = new QLabel("MineHub", topbar);
    brand->setStyleSheet("font-size: 20px; font-weight: 800; color: white;");
    brandLayout->addWidget(brand);
    QLabel *subtitle = new QLabel("Minecraft launcher", topbar);
    subtitle->setStyleSheet("color: rgba(255,255,255,170);");
    brandLayout->addWidget(subtitle);
    brandLayout->addStretch();
    topbarLayout->addLayout(brandLayout);

    QListWidget *nav = new QListWidget(topbar);
    nav->addItems(QStringList()
        << "Играть" << "Аккаунты" << "Серверы" << "Моды и ресурсы"
        << "Мои сборки" << "Версии Minecraft" << "Настройки");
    nav->setCurrentRow(0);
    nav->setFlow(QListView::LeftToRight);
    nav->setWrapping(false);
    nav->setResizeMode(QListView::Adjust);
    nav->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    nav->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    nav->setFixedHeight(48);
    nav->setFrameShape(QFrame::NoFrame);
    nav->setStyleSheet(
        "QListWidget { background: transparent; color: white; border: 0; font-size: 13px; font-weight: 600; }"
        "QListWidget::item { padding: 10px 13px; margin-right: 5px; border-radius: 8px; background: rgba(35,65,100,210); }"
        "QListWidget::item:selected { background: #2876c7; color: white; }"
        "QListWidget::item:hover { background: #356fa8; }"
        "QScrollBar:horizontal { height: 4px; background: transparent; }"
        "QScrollBar::handle:horizontal { background: rgba(255,255,255,90); border-radius: 2px; }");
    topbarLayout->addWidget(nav);

    pages = new QStackedWidget(root);

    QWidget *homePage = new QWidget(root);
    QVBoxLayout *homeLayout = new QVBoxLayout(homePage);
    homeLayout->setContentsMargins(28, 28, 28, 28);
    homeLayout->setSpacing(12);
    QLabel *homeTitle = new QLabel("MineHub", homePage);
    homeTitle->setStyleSheet("font-size: 32px; font-weight: 700; color: white;");
    homeLayout->addWidget(homeTitle);
    QLabel *homeSubtitle = new QLabel("Minecraft Java Edition", homePage);
    homeSubtitle->setStyleSheet("font-size: 16px; color: rgba(255,255,255,205);");
    homeLayout->addWidget(homeSubtitle);
    QLabel *versionCaption = new QLabel("Версия Minecraft", homePage);
    homeLayout->addWidget(versionCaption);
    QComboBox *playVersionBox = new QComboBox(homePage);
    playVersionBox->setObjectName("versionPicker");
    playVersionBox->setMinimumWidth(0);
    playVersionBox->setMinimumHeight(42);
    playVersionBox->setMaximumWidth(420);
    homeLayout->addWidget(playVersionBox);
    QPushButton *playButton = new QPushButton("ИГРАТЬ", homePage);
    playButton->setMinimumHeight(48);
    playButton->setMaximumWidth(240);
    playButton->setStyleSheet("font-size: 18px; font-weight: 700; background: #2876c7; color: white; border-radius: 9px; padding: 10px 24px;");
    homeLayout->addWidget(playButton);
    QLabel *playInfoLabel = new QLabel("Активный профиль выбирается в разделе «Аккаунты». Лаунчер проверит игровые файлы перед запуском.", homePage);
    playInfoLabel->setWordWrap(true);
    playInfoLabel->setStyleSheet("color: rgba(255,255,255,190);");
    homeLayout->addWidget(playInfoLabel);
    homeLayout->addStretch();
    pages->addWidget(homePage); // Играть
    QWidget *accountsPage = new QWidget(root);
    QVBoxLayout *accountsLayout = new QVBoxLayout(accountsPage);
    accountsLayout->setContentsMargins(28, 24, 28, 24);
    QLabel *accountsTitle = new QLabel("Аккаунты", accountsPage);
    accountsTitle->setStyleSheet("font-size: 28px; font-weight: 700; color: white;");
    accountsLayout->addWidget(accountsTitle);
    QLabel *accountsHint = new QLabel("Локальные офлайн-профили. Сетевой вход Microsoft/Ely.by добавим отдельным безопасным потоком авторизации.", accountsPage);
    accountsHint->setWordWrap(true);
    accountsHint->setStyleSheet("color: rgba(255,255,255,190);");
    accountsLayout->addWidget(accountsHint);
    QListWidget *accountList = new QListWidget(accountsPage);
    accountList->setObjectName("themedList");
    accountsLayout->addWidget(accountList, 1);
    QLineEdit *accountNameEdit = new QLineEdit(accountsPage);
    accountNameEdit->setPlaceholderText("Ник Minecraft (3–16 символов)");
    accountNameEdit->setMaximumWidth(360);
    accountsLayout->addWidget(accountNameEdit);
    QHBoxLayout *accountButtons = new QHBoxLayout;
    QPushButton *addAccountButton = new QPushButton("Добавить профиль", accountsPage);
    QPushButton *activateAccountButton = new QPushButton("Сделать активным", accountsPage);
    QPushButton *removeAccountButton = new QPushButton("Удалить", accountsPage);
    accountButtons->addWidget(addAccountButton);
    accountButtons->addWidget(activateAccountButton);
    accountButtons->addWidget(removeAccountButton);
    accountButtons->addStretch();
    accountsLayout->addLayout(accountButtons);
    const auto refreshAccounts = [=]() {
        QSettings settings("MyLauncher", "MyLauncher");
        QStringList names = settings.value("accounts/profiles").toStringList();
        const QString legacy = settings.value("accounts/offlineName", "Player").toString();
        if (names.isEmpty()) names << legacy;
        const QString active = settings.value("accounts/activeName", legacy).toString();
        accountList->clear();
        for (int i = 0; i < names.size(); ++i) {
            QListWidgetItem *item = new QListWidgetItem(
                names.at(i) + (names.at(i) == active ? "  •  активный" : ""), accountList);
            item->setData(Qt::UserRole, names.at(i));
        }
        settings.setValue("accounts/profiles", names);
        settings.setValue("accounts/activeName", active);
    };
    connect(addAccountButton, &QPushButton::clicked, this, [=]() {
        const QString name = accountNameEdit->text().trimmed();
        if (!QRegularExpression("^[A-Za-z0-9_]{3,16}$").match(name).hasMatch()) {
            QMessageBox::warning(this, "Аккаунты", "Ник должен содержать 3–16 латинских букв, цифр или подчёркиваний.");
            return;
        }
        QSettings settings("MyLauncher", "MyLauncher");
        QStringList names = settings.value("accounts/profiles").toStringList();
        if (!names.contains(name)) names << name;
        settings.setValue("accounts/profiles", names);
        accountNameEdit->clear();
        refreshAccounts();
    });
    connect(activateAccountButton, &QPushButton::clicked, this, [=]() {
        QListWidgetItem *item = accountList->currentItem();
        if (!item) return;
        const QString name = item->data(Qt::UserRole).toString();
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("accounts/activeName", name);
        settings.setValue("accounts/offlineName", name);
        refreshAccounts();
    });
    connect(removeAccountButton, &QPushButton::clicked, this, [=]() {
        QListWidgetItem *item = accountList->currentItem();
        if (!item) return;
        const QString name = item->data(Qt::UserRole).toString();
        QSettings settings("MyLauncher", "MyLauncher");
        QStringList names = settings.value("accounts/profiles").toStringList();
        names.removeAll(name);
        if (names.isEmpty()) names << "Player";
        settings.setValue("accounts/profiles", names);
        if (settings.value("accounts/activeName").toString() == name) {
            settings.setValue("accounts/activeName", names.first());
            settings.setValue("accounts/offlineName", names.first());
        }
        refreshAccounts();
    });
    refreshAccounts();
    pages->addWidget(accountsPage);

    QWidget *serversPage = new QWidget(root);
    QVBoxLayout *serversLayout = new QVBoxLayout(serversPage);
    serversLayout->setContentsMargins(28, 24, 28, 24);
    QLabel *serversTitle = new QLabel("Серверы Minecraft", serversPage);
    serversTitle->setStyleSheet("font-size: 28px; font-weight: 700; color: white;");
    serversLayout->addWidget(serversTitle);
    QLabel *serversHint = new QLabel("Сохраняй адреса серверов, копируй их и добавляй собственные записи в каталог.", serversPage);
    serversHint->setWordWrap(true);
    serversHint->setStyleSheet("color: rgba(255,255,255,190);");
    serversLayout->addWidget(serversHint);
    QListWidget *serverList = new QListWidget(serversPage);
    serverList->setObjectName("themedList");
    serversLayout->addWidget(serverList, 1);
    QHBoxLayout *serverButtons = new QHBoxLayout;
    QPushButton *addServerButton = new QPushButton("Добавить сервер", serversPage);
    QPushButton *removeServerButton = new QPushButton("Удалить", serversPage);
    QPushButton *copyServerButton = new QPushButton("Копировать адрес", serversPage);
    QPushButton *joinServerButton = new QPushButton("Играть на сервере", serversPage);
    serverButtons->addWidget(addServerButton);
    serverButtons->addWidget(removeServerButton);
    serverButtons->addWidget(copyServerButton);
    serverButtons->addWidget(joinServerButton);
    serverButtons->addStretch();
    serversLayout->addLayout(serverButtons);
    const auto refreshServers = [=]() {
        QSettings settings("MyLauncher", "MyLauncher");
        const QStringList entries = settings.value("servers/entries").toStringList();
        serverList->clear();
        for (int i = 0; i < entries.size(); ++i) {
            const QString name = entries.at(i).section('|', 0, 0);
            const QString address = entries.at(i).section('|', 1, 1);
            QListWidgetItem *item = new QListWidgetItem(name + "    " + address, serverList);
            item->setData(Qt::UserRole, address);
        }
    };
    connect(addServerButton, &QPushButton::clicked, this, [=]() {
        bool ok = false;
        const QString name = QInputDialog::getText(this, "Новый сервер", "Название:", QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        const QString address = QInputDialog::getText(this, "Новый сервер", "Адрес (например play.example.net:25565):", QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || address.isEmpty()) return;
        if (!QRegularExpression("^[A-Za-z0-9.-]+(:[0-9]{1,5})?$").match(address).hasMatch()) {
            QMessageBox::warning(this, "Серверы", "Некорректный адрес сервера.");
            return;
        }
        QSettings settings("MyLauncher", "MyLauncher");
        QStringList entries = settings.value("servers/entries").toStringList();
        entries << name + "|" + address;
        settings.setValue("servers/entries", entries);
        refreshServers();
    });
    connect(removeServerButton, &QPushButton::clicked, this, [=]() {
        QListWidgetItem *item = serverList->currentItem();
        if (!item) return;
        QSettings settings("MyLauncher", "MyLauncher");
        QStringList entries = settings.value("servers/entries").toStringList();
        const QString address = item->data(Qt::UserRole).toString();
        for (int i = entries.size() - 1; i >= 0; --i)
            if (entries.at(i).section('|', 1, 1) == address) entries.removeAt(i);
        settings.setValue("servers/entries", entries);
        refreshServers();
    });
    connect(copyServerButton, &QPushButton::clicked, this, [=]() {
        QListWidgetItem *item = serverList->currentItem();
        if (!item) return;
        QApplication::clipboard()->setText(item->data(Qt::UserRole).toString());
        statusLabel->setText("Адрес сервера скопирован.");
    });
    connect(joinServerButton, &QPushButton::clicked, this, [=]() {
        QListWidgetItem *item = serverList->currentItem();
        if (!item) return;
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("servers/quickJoin", item->data(Qt::UserRole).toString());
        nav->setCurrentRow(0);
        statusLabel->setText("Выбран сервер " + item->data(Qt::UserRole).toString() + ". Нажми «Играть».");
    });
    refreshServers();
    pages->addWidget(serversPage);
    QWidget *modsPage = new QWidget(root);
    QVBoxLayout *modsLayout = new QVBoxLayout(modsPage);
#ifdef Q_OS_ANDROID
    modsLayout->setContentsMargins(10, 10, 10, 10);
#else
    modsLayout->setContentsMargins(28, 28, 28, 28);
#endif
    modsLayout->setSpacing(10);
    QLabel *modsTitle = new QLabel("Моды и ресурсы", modsPage);
    modsTitle->setStyleSheet("font-size: 30px; font-weight: 700; color: white;");
    modsLayout->addWidget(modsTitle);
    QLabel *modsDescription = new QLabel(
        "Ищи проекты в Modrinth прямо в лаунчере или открывай каталоги CurseForge и Minecraft Inside. "
        "Перед установкой проверяй загрузчик и версию Minecraft.", modsPage);
    modsDescription->setWordWrap(true);
    modsDescription->setStyleSheet("color: rgba(255,255,255,210);");
    modsLayout->addWidget(modsDescription);

    QHBoxLayout *providerLayout = new QHBoxLayout;
    QPushButton *modrinthButton = new QPushButton("Modrinth", modsPage);
    QPushButton *curseForgeButton = new QPushButton("CurseForge", modsPage);
    QPushButton *minecraftInsideButton = new QPushButton("Minecraft Inside", modsPage);
    providerLayout->addWidget(modrinthButton);
    providerLayout->addWidget(curseForgeButton);
    providerLayout->addWidget(minecraftInsideButton);
    providerLayout->addStretch();
    modsLayout->addLayout(providerLayout);

    QHBoxLayout *modSearchLayout = new QHBoxLayout;
    QComboBox *modContentType = new QComboBox(modsPage);
    modContentType->addItem("Моды", "mod");
    modContentType->addItem("Ресурспаки", "resourcepack");
    modContentType->addItem("Шейдеры", "shader");
    modContentType->addItem("Датапаки", "datapack");
    modSearchLayout->addWidget(modContentType);
    QLineEdit *modSearchEdit = new QLineEdit(modsPage);
    modSearchEdit->setPlaceholderText("Название проекта…");
    QPushButton *modSearchButton = new QPushButton("Найти", modsPage);
    modSearchLayout->addWidget(modSearchEdit, 1);
    modSearchLayout->addWidget(modSearchButton);
    modsLayout->addLayout(modSearchLayout);
    QPushButton *installModButton = new QPushButton("Установить выбранный проект", modsPage);
    installModButton->setEnabled(false);
    modsLayout->addWidget(installModButton);
    QLabel *modSearchStatus = new QLabel(
        "Modrinth доступен через публичный API. Для CurseForge используется официальный каталог в браузере.",
        modsPage);
    modSearchStatus->setWordWrap(true);
    modSearchStatus->setStyleSheet("color: rgba(255,255,255,175);");
    modsLayout->addWidget(modSearchStatus);
    QListWidget *modResults = new QListWidget(modsPage);
    modResults->setMinimumHeight(150);
    modsLayout->addWidget(modResults, 1);

    connect(modrinthButton, &QPushButton::clicked, this, [modSearchStatus]() {
        modSearchStatus->setText("Выбран встроенный каталог Modrinth. Поиск и установка работают прямо в лаунчере.");
    });
    connect(curseForgeButton, &QPushButton::clicked, this, [modSearchStatus]() {
        modSearchStatus->setText("CurseForge пока не подключён: его официальный API требует отдельного ключа. Браузер не открывается.");
    });
    connect(minecraftInsideButton, &QPushButton::clicked, this, [modSearchStatus]() {
        modSearchStatus->setText("Minecraft Inside пока не предоставляет подключённый встроенный API в этой версии лаунчера.");
    });

    QNetworkAccessManager *modsNetwork = new QNetworkAccessManager(this);
    const auto searchModrinth = [=]() {
        const QString query = modSearchEdit->text().trimmed();
        if (query.isEmpty()) {
            modSearchStatus->setText("Введи название для поиска.");
            return;
        }
        QUrl url("https://api.modrinth.com/v2/search");
        QUrlQuery params;
        params.addQueryItem("query", query);
        params.addQueryItem("facets", "[[\"project_type:" + modContentType->currentData().toString() + "\"]]");
        params.addQueryItem("limit", "30");
        url.setQuery(params);
        QNetworkRequest request(url);
        request.setRawHeader("User-Agent", "Kryvoryn/0.1 (mod browser)");
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                             QNetworkRequest::NoLessSafeRedirectPolicy);
        modSearchStatus->setText("Поиск в Modrinth…");
        modSearchButton->setEnabled(false);
        QNetworkReply *reply = modsNetwork->get(request);
        connect(reply, &QNetworkReply::finished, this, [=]() {
            const QByteArray payload = reply->readAll();
            const QString error = reply->errorString();
            const bool ok = reply->error() == QNetworkReply::NoError;
            reply->deleteLater();
            modSearchButton->setEnabled(true);
            modResults->clear();
            if (!ok) {
                modSearchStatus->setText("Не удалось выполнить поиск Modrinth: " + error);
                return;
            }
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
            if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                modSearchStatus->setText("Modrinth вернул некорректный ответ.");
                return;
            }
            const QJsonArray hits = document.object().value("hits").toArray();
            for (int i = 0; i < hits.size(); ++i) {
                const QJsonObject hit = hits.at(i).toObject();
                const QString slug = hit.value("slug").toString();
                const QString projectId = hit.value("project_id").toString();
                const QString title = hit.value("title").toString();
                const QString author = hit.value("author").toString();
                const QString description = hit.value("description").toString();
                const QString projectUrl = "https://modrinth.com/" +
                    hit.value("project_type").toString() + "/" + slug;
                QListWidgetItem *item = new QListWidgetItem(
                    title + "  ·  " + author + "\n" + description, modResults);
                item->setData(Qt::UserRole, projectUrl);
                item->setData(Qt::UserRole + 1, projectId);
                item->setData(Qt::UserRole + 2, hit.value("project_type").toString());
                item->setToolTip(projectId + "\n" + projectUrl);
            }
            installModButton->setEnabled(false);
            modSearchStatus->setText(QString("Найдено проектов: %1. Выбери проект и нажми «Установить» или открой двойным щелчком.")
                                     .arg(hits.size()));
        });
    };
    connect(modSearchButton, &QPushButton::clicked, this, searchModrinth);
    connect(modSearchEdit, &QLineEdit::returnPressed, this, searchModrinth);
    connect(modResults, &QListWidget::currentItemChanged, this,
            [=](QListWidgetItem *current) {
        installModButton->setEnabled(current && !current->data(Qt::UserRole + 1).toString().isEmpty());
    });
    connect(installModButton, &QPushButton::clicked, this, [=]() {
        QListWidgetItem *selected = modResults->currentItem();
        if (!selected) return;
        const QString projectId = selected->data(Qt::UserRole + 1).toString();
        const QString type = selected->data(Qt::UserRole + 2).toString();
        QSettings settings("MyLauncher", "MyLauncher");
        const QString gameDirectory = settings.value("minecraft/directory",
            QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)).filePath(".minecraft")).toString();
        const QString gameVersion = playVersionBox->currentData().toString();
        if (gameVersion.isEmpty()) {
            modSearchStatus->setText("Сначала выбери версию Minecraft на вкладке «Играть».");
            return;
        }
        QString destinationFolder = type == "resourcepack" ? "resourcepacks" :
            (type == "shader" ? "shaderpacks" : (type == "datapack" ? "datapacks" : "mods"));
        QStringList loaders;
        if (type == "mod") loaders << "fabric" << "forge" << "neoforge";
        else if (type == "shader") loaders << "iris" << "optifine";
        QUrl versionsUrl("https://api.modrinth.com/v2/project/" + projectId + "/version");
        QUrlQuery versionQuery;
        versionQuery.addQueryItem("game_versions", "[\"" + gameVersion + "\"]");
        if (!loaders.isEmpty())
            versionQuery.addQueryItem("loaders", "[\"" + loaders.join("\",\"") + "\"]");
        versionsUrl.setQuery(versionQuery);
        modSearchStatus->setText("Проверяю совместимость с Minecraft " + gameVersion + "…");
        installModButton->setEnabled(false);
        QNetworkRequest versionRequest(versionsUrl);
        versionRequest.setRawHeader("User-Agent", "Kryvoryn/0.1 (mod installer)");
        QNetworkReply *versionReply = modsNetwork->get(versionRequest);
        connect(versionReply, &QNetworkReply::finished, this, [=]() {
            const QByteArray data = versionReply->readAll();
            const QString networkError = versionReply->errorString();
            const bool ok = versionReply->error() == QNetworkReply::NoError;
            versionReply->deleteLater();
            if (!ok) {
                modSearchStatus->setText("Не удалось получить версии проекта: " + networkError);
                installModButton->setEnabled(true);
                return;
            }
            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
            if (parseError.error != QJsonParseError::NoError || !doc.isArray() || doc.array().isEmpty()) {
                modSearchStatus->setText("Для выбранной версии Minecraft совместимый файл не найден.");
                installModButton->setEnabled(true);
                return;
            }
            const QJsonArray versions = doc.array();
            QJsonObject primaryFile;
            for (int v = 0; v < versions.size() && primaryFile.isEmpty(); ++v) {
                const QJsonArray files = versions.at(v).toObject().value("files").toArray();
                for (int f = 0; f < files.size(); ++f) {
                    const QJsonObject file = files.at(f).toObject();
                    if (file.value("primary").toBool()) { primaryFile = file; break; }
                    if (primaryFile.isEmpty()) primaryFile = file;
                }
            }
            const QString downloadUrl = primaryFile.value("url").toString();
            const QString filename = QFileInfo(primaryFile.value("filename").toString()).fileName();
            const QUrl fileUrl(downloadUrl);
            if (filename.isEmpty() || !fileUrl.isValid() || fileUrl.scheme() != "https" ||
                (fileUrl.host() != "cdn.modrinth.com" && !fileUrl.host().endsWith(".modrinth.com"))) {
                modSearchStatus->setText("Сервис вернул недопустимый адрес файла.");
                installModButton->setEnabled(true);
                return;
            }
            modSearchStatus->setText("Загружаю " + filename + "…");
            QNetworkRequest fileRequest(fileUrl);
            fileRequest.setRawHeader("User-Agent", "Kryvoryn/0.1 (mod installer)");
            QNetworkReply *fileReply = modsNetwork->get(fileRequest);
            connect(fileReply, &QNetworkReply::finished, this, [=]() {
                const QByteArray bytes = fileReply->readAll();
                const QString fileError = fileReply->errorString();
                const bool fileOk = fileReply->error() == QNetworkReply::NoError && !bytes.isEmpty();
                fileReply->deleteLater();
                installModButton->setEnabled(true);
                if (!fileOk) {
                    modSearchStatus->setText("Ошибка загрузки файла: " + fileError);
                    return;
                }
                const QJsonObject hashes = primaryFile.value("hashes").toObject();
                const QString expectedSha512 = hashes.value("sha512").toString();
                const QString expectedSha1 = hashes.value("sha1").toString();
                if (!expectedSha512.isEmpty() &&
                    QCryptographicHash::hash(bytes, QCryptographicHash::Sha512).toHex()
                        .compare(expectedSha512.toLatin1(), Qt::CaseInsensitive) != 0) {
                    modSearchStatus->setText("Проверка SHA-512 не пройдена. Файл отклонён.");
                    return;
                }
                if (expectedSha512.isEmpty() && !expectedSha1.isEmpty() &&
                    QCryptographicHash::hash(bytes, QCryptographicHash::Sha1).toHex()
                        .compare(expectedSha1.toLatin1(), Qt::CaseInsensitive) != 0) {
                    modSearchStatus->setText("Проверка SHA-1 не пройдена. Файл отклонён.");
                    return;
                }
                QString targetDir = QDir(gameDirectory).filePath(destinationFolder);
                if (type == "datapack") {
                    const QString savesRoot = QDir(gameDirectory).filePath("saves");
                    const QString worldDir = QFileDialog::getExistingDirectory(
                        this, "Выберите папку мира для датапака", savesRoot);
                    if (worldDir.isEmpty()) {
                        modSearchStatus->setText("Установка датапака отменена.");
                        return;
                    }
                    const QString canonicalSaves = QFileInfo(savesRoot).canonicalFilePath();
                    const QString canonicalWorld = QFileInfo(worldDir).canonicalFilePath();
                    if (canonicalSaves.isEmpty() || canonicalWorld.isEmpty() ||
                        !(canonicalWorld == canonicalSaves ||
                          canonicalWorld.startsWith(canonicalSaves + QDir::separator()))) {
                        modSearchStatus->setText("Выберите папку мира внутри .minecraft/saves.");
                        return;
                    }
                    targetDir = QDir(worldDir).filePath("datapacks");
                }
                if (!QDir().mkpath(targetDir)) {
                    modSearchStatus->setText("Не удалось создать папку " + targetDir);
                    return;
                }
                QSaveFile output(QDir(targetDir).filePath(filename));
                if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit()) {
                    modSearchStatus->setText("Не удалось сохранить " + filename);
                    return;
                }
                modSearchStatus->setText("Установлено: " + filename + " → " + destinationFolder);
            });
        });
    });
    pages->addWidget(modsPage);
    pages->addWidget(makePage("Мои сборки",
        "Здесь появятся независимые профили Minecraft."));

    QWidget *versionsPage = new QWidget;
    QVBoxLayout *versionsLayout = new QVBoxLayout(versionsPage);
#ifdef Q_OS_ANDROID
    versionsLayout->setContentsMargins(10, 10, 10, 10);
#else
    versionsLayout->setContentsMargins(28, 28, 28, 28);
#endif
    versionsLayout->setSpacing(7);
    versionsPage->setStyleSheet("background: transparent;");
    QLabel *versionsTitle = new QLabel("Версии Minecraft", versionsPage);
    versionsTitle->setStyleSheet("font-size: 30px; font-weight: 700; color: white;");
    versionsLayout->addWidget(versionsTitle);
    QLabel *versionsDescription = new QLabel(
        "Официальный каталог Minecraft: Java Edition. Список кешируется для работы без интернета.",
        versionsPage);
    versionsDescription->setWordWrap(true);
    versionsDescription->setStyleSheet("color: rgba(255,255,255,210);");
    versionsLayout->addWidget(versionsDescription);
    QLabel *latestReleaseLabel = new QLabel("Последний релиз: загрузка…", versionsPage);
    latestReleaseLabel->setStyleSheet("font-size: 16px; font-weight: 600; color: white;");
    versionsLayout->addWidget(latestReleaseLabel);
    QComboBox *minecraftVersionsBox = new QComboBox(versionsPage);
    minecraftVersionsBox->setObjectName("versionPicker");
    minecraftVersionsBox->setMinimumHeight(42);
    minecraftVersionsBox->setMinimumWidth(0);
    minecraftVersionsBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    versionsLayout->addWidget(minecraftVersionsBox, 0, Qt::AlignLeft);
    QHBoxLayout *versionActions = new QHBoxLayout;
    QPushButton *refreshVersionsButton = new QPushButton("Обновить список", versionsPage);
    QPushButton *loadMetadataButton = new QPushButton("Получить метаданные версии", versionsPage);
    versionActions->addWidget(refreshVersionsButton);
    versionActions->addWidget(loadMetadataButton);
    versionActions->addStretch();
    versionsLayout->addLayout(versionActions);

    QLabel *loaderCaption = new QLabel("Модификация Minecraft", versionsPage);
    loaderCaption->setStyleSheet("font-weight: 600; color: white;");
    versionsLayout->addWidget(loaderCaption);
    QHBoxLayout *loaderLayout = new QHBoxLayout;
    QComboBox *loaderTypeBox = new QComboBox(versionsPage);
    loaderTypeBox->addItem("Vanilla", "vanilla");
    loaderTypeBox->addItem("Forge", "forge");
    loaderTypeBox->addItem("Fabric", "fabric");
    loaderTypeBox->addItem("OptiFine", "optifine");
    loaderTypeBox->setMaximumWidth(180);
    QPushButton *openLoaderPageButton = new QPushButton("Страница загрузчика", versionsPage);
    loaderLayout->addWidget(loaderTypeBox);
    loaderLayout->addWidget(openLoaderPageButton);
    loaderLayout->addStretch();
    versionsLayout->addLayout(loaderLayout);
    QLabel *loaderInfoLabel = new QLabel(
        "Выбери тип загрузчика и базовую версию Minecraft выше. Установка Forge/Fabric/OptiFine "
        "пока открывается на официальной странице разработчика; автоматическая установка и запуск профилей загрузчиков — следующий этап.",
        versionsPage);
    loaderInfoLabel->setWordWrap(true);
    loaderInfoLabel->setStyleSheet("color: rgba(255,255,255,175);");
    versionsLayout->addWidget(loaderInfoLabel);
    connect(openLoaderPageButton, &QPushButton::clicked, this, [=]() {
        const QString loader = loaderTypeBox->currentData().toString();
        const QString baseVersion = minecraftVersionsBox->currentData().toString();
        if (baseVersion.isEmpty()) {
            QMessageBox::information(this, "Kryvoryn", "Сначала выбери базовую версию Minecraft.");
            return;
        }
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("versions/loader", loader);
        settings.setValue("versions/loaderGameVersion", baseVersion);
        QString url;
        if (loader == "forge")
            url = "https://files.minecraftforge.net/net/minecraftforge/forge/";
        else if (loader == "fabric")
            url = "https://fabricmc.net/use/installer/";
        else if (loader == "optifine")
            url = "https://optifine.net/downloads";
        else {
            loaderInfoLabel->setText("Выбрана чистая версия Minecraft " + baseVersion + ".");
            return;
        }
        QDesktopServices::openUrl(QUrl(url));
        loaderInfoLabel->setText("Выбрано: " + loaderTypeBox->currentText() +
            " для Minecraft " + baseVersion + ". Открыта официальная страница загрузчика.");
    });
    QLabel *versionDetailsLabel = new QLabel(
        "Выберите версию и загрузите её метаданные. Игровые файлы пока не устанавливаются.",
        versionsPage);
    versionDetailsLabel->setWordWrap(true);
    versionDetailsLabel->setStyleSheet("color: rgba(255,255,255,220); padding: 8px 0;");
    versionsLayout->addWidget(versionDetailsLabel);
    versionsLayout->addStretch();

    MinecraftVersionManager *versionManager = new MinecraftVersionManager(this);
    MinecraftLauncher *minecraftLauncher = new MinecraftLauncher(this);
    MinecraftInstaller *minecraftInstaller = new MinecraftInstaller(this);
    QProgressBar *operationProgress = new QProgressBar(this);
    operationProgress->setRange(0, 100);
    operationProgress->setValue(0);
    operationProgress->setTextVisible(false);
    operationProgress->setFixedHeight(6);
    operationProgress->setStyleSheet("QProgressBar { background: rgba(255,255,255,35); border: 0; border-radius: 3px; } QProgressBar::chunk { background: #45bfff; border-radius: 3px; }");
    connect(minecraftInstaller, &MinecraftInstaller::progressChanged, this,
            [this, operationProgress](const QString &message, int current, int total) {
        statusLabel->setText(message);
        operationProgress->setVisible(total > 0);
        if (total > 0) {
            operationProgress->setRange(0, total);
            operationProgress->setValue(current);
        }
    });
    const auto populatePlayVersions = [=]() {
        const QString selected = playVersionBox->currentData().toString();
        playVersionBox->clear();
        const QList<MinecraftVersion> available = versionManager->versions();
        for (int i = 0; i < available.size(); ++i) {
            const MinecraftVersion v = available.at(i);
            playVersionBox->addItem(v.id + "  ·  " + v.type, v.id);
        }
        int index = playVersionBox->findData(selected);
        if (index >= 0) playVersionBox->setCurrentIndex(index);
        else if (!versionManager->latestRelease().isEmpty()) {
            index = playVersionBox->findData(versionManager->latestRelease());
            if (index >= 0) playVersionBox->setCurrentIndex(index);
        }
    };
    connect(versionManager, &MinecraftVersionManager::updated, this, populatePlayVersions);

    const auto refreshPlayAction = [=]() {
        const QString id = playVersionBox->currentData().toString();
        QSettings settings("MyLauncher", "MyLauncher");
        const QString gameDir = settings.value("minecraft/directory",
            QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)).filePath(".minecraft")).toString();
        const QString versionDir = QDir(gameDir).filePath("versions/" + id);
        const bool installed = !id.isEmpty() &&
            QFileInfo(QDir(versionDir).filePath(id + ".json")).isFile() &&
            QFileInfo(QDir(versionDir).filePath(id + ".jar")).isFile();
        playButton->setText(installed ? "ИГРАТЬ" : "УСТАНОВИТЬ");
        playButton->setEnabled(installed);
        playInfoLabel->setText(installed
            ? "Версия уже установлена. Нажмите «Играть»."
            : "Версия не установлена. Нажмите «Установить» — лаунчер загрузит игровые файлы.");
    };
    connect(playVersionBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [refreshPlayAction](int) { refreshPlayAction(); });
    connect(playButton, &QPushButton::clicked, this, [=]() {
        QSettings settings("MyLauncher", "MyLauncher");
        const QString playerName = settings.value("accounts/activeName",
            settings.value("accounts/offlineName", "Player")).toString();
        const QString versionId = playVersionBox->currentData().toString();
        if (versionId.isEmpty()) {
            QMessageBox::information(this, "Kryvoryn", "Сначала обновите каталог и выберите версию Minecraft.");
            return;
        }
        const QString gameDirectory = settings.value("minecraft/directory",
            QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)).filePath(".minecraft")).toString();
        const QString javaPath = settings.value("java/defaultExecutable").toString();
        const QString versionDir = QDir(gameDirectory).filePath("versions/" + versionId);
        const bool installed = QFileInfo(QDir(versionDir).filePath(versionId + ".json")).isFile() &&
                               QFileInfo(QDir(versionDir).filePath(versionId + ".jar")).isFile();
        if (!installed) {
            QString installError;
            statusLabel->setText("Установка Minecraft " + versionId + "…");
            if (!minecraftInstaller->installVersion(versionId, gameDirectory, javaPath, &installError)) {
                statusLabel->setText("Ошибка установки Minecraft " + versionId);
                QMessageBox::warning(this, "Не удалось установить Minecraft", installError);
                return;
            }
            statusLabel->setText("Minecraft " + versionId + " установлен. Нажмите «Играть».");
            refreshPlayAction();
            return;
        }
        QString error;
        const QString serverAddress = settings.value("servers/quickJoin").toString();
        if (!minecraftLauncher->launchOffline(versionId, playerName, gameDirectory,
                javaPath, &error, serverAddress)) {
            playInfoLabel->setText(error);
            QMessageBox::warning(this, "Не удалось запустить Minecraft", error);
            return;
        }
        settings.remove("servers/quickJoin");
        playInfoLabel->setText("Minecraft " + versionId + " запущен для " + playerName +
            (serverAddress.isEmpty() ? "." : " на сервере " + serverAddress + "."));
        statusLabel->setText("Запущен Minecraft " + versionId);
    });
    const auto populateMinecraftVersions = [=]() {
        const QString selectedId = minecraftVersionsBox->currentData().toString();
        minecraftVersionsBox->clear();
        const QList<MinecraftVersion> available = versionManager->versions();
        for (int i = 0; i < available.size(); ++i) {
            const MinecraftVersion version = available.at(i);
            QString label = version.id + "  ·  " + version.type;
            if (version.id == versionManager->latestRelease())
                label += "  ·  latest";
            minecraftVersionsBox->addItem(label, version.id);
        }
        const int selectedIndex = minecraftVersionsBox->findData(selectedId);
        if (selectedIndex >= 0)
            minecraftVersionsBox->setCurrentIndex(selectedIndex);
        latestReleaseLabel->setText(versionManager->latestRelease().isEmpty()
            ? "Последний релиз: неизвестен"
            : "Последний релиз: " + versionManager->latestRelease());
        if (available.isEmpty())
            versionDetailsLabel->setText("Каталог пуст. Подключитесь к интернету и обновите список.");
        else
            versionDetailsLabel->setText(QString("Доступно версий: %1. Источник: официальный манифест Mojang.")
                                         .arg(available.size()));
    };
    connect(versionManager, &MinecraftVersionManager::updated,
            this, populateMinecraftVersions);
    connect(versionManager, &MinecraftVersionManager::refreshFinished,
            this, [this, versionDetailsLabel](bool success, const QString &message) {
        versionDetailsLabel->setText(message);
        if (statusLabel)
            statusLabel->setText(success ? "Каталог Minecraft обновлён" : "Не удалось обновить каталог Minecraft");
    });
    connect(versionManager, &MinecraftVersionManager::metadataReady,
            this, [this, versionDetailsLabel, playVersionBox, playButton](const QString &id, bool success, const QString &message) {
        versionDetailsLabel->setText(message);
        if (playVersionBox->currentData().toString() == id) {
            statusLabel->setText(success ? "Метаданные " + id + " готовы к установке." : message);
            playButton->setEnabled(success ||
                (QFileInfo(QDir(QSettings("MyLauncher", "MyLauncher")
                    .value("minecraft/directory").toString()).filePath("versions/" + id + "/" + id + ".jar")).isFile()));
        }
    });
    loadMetadataButton->hide();
    connect(playVersionBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this, versionManager, playInfoLabel, playVersionBox, playButton](int) {
        const QString id = playVersionBox->currentData().toString();
        if (id.isEmpty()) return;
        const QString gameDir = QSettings("MyLauncher", "MyLauncher")
            .value("minecraft/directory", QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)).filePath(".minecraft")).toString();
        const bool installed = QFileInfo(QDir(gameDir).filePath("versions/" + id + "/" + id + ".jar")).isFile();
        if (!installed) playButton->setEnabled(false);
        playInfoLabel->setText("Подготавливаю данные версии " + id + "…");
        versionManager->fetchVersionMetadata(id);
    });
    connect(minecraftVersionsBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [versionManager, versionDetailsLabel, minecraftVersionsBox](int) {
        const QString id = minecraftVersionsBox->currentData().toString();
        if (!id.isEmpty()) {
            versionDetailsLabel->setText("Автоматически проверяю метаданные " + id + "…");
            versionManager->fetchVersionMetadata(id);
        }
    });
    connect(refreshVersionsButton, &QPushButton::clicked,
            versionManager, &MinecraftVersionManager::refresh);
    connect(loadMetadataButton, &QPushButton::clicked, this, [=]() {
        const QString versionId = minecraftVersionsBox->currentData().toString();
        if (versionId.isEmpty()) {
            QMessageBox::information(this, "Kryvoryn", "Сначала загрузите каталог версий.");
            return;
        }
        versionDetailsLabel->setText("Получение метаданных " + versionId + "…");
        versionManager->fetchVersionMetadata(versionId);
    });
    versionManager->loadCache();
    populateMinecraftVersions();
    populatePlayVersions();
    if (versionManager->versions().isEmpty()) {
        // Run after MainWindow finishes building its widgets: refresh() may emit
        // refreshFinished synchronously when TLS is unavailable.
        QTimer::singleShot(0, versionManager, [versionManager]() {
            versionManager->refresh();
        });
    }
    QScrollArea *versionsScroll = new QScrollArea(root);
    versionsScroll->setWidgetResizable(true);
    versionsScroll->setFrameShape(QFrame::NoFrame);
    versionsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    versionsScroll->setStyleSheet("QScrollArea { background: transparent; border: 0; } QScrollArea QWidget#qt_scrollarea_viewport { background: transparent; } QScrollBar:vertical { width: 0px; }");
    versionsScroll->setWidget(versionsPage);
    pages->addWidget(versionsScroll);

    QWidget *settingsPage = new QWidget;
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage);
#ifdef Q_OS_ANDROID
    settingsLayout->setContentsMargins(10, 10, 10, 10);
#else
    settingsLayout->setContentsMargins(28, 28, 28, 28);
#endif
    settingsLayout->setSpacing(6);
    settingsPage->setStyleSheet("background: transparent;");

    QLabel *settingsTitle = new QLabel("Настройки", settingsPage);
    settingsTitle->setStyleSheet("font-size: 30px; font-weight: 700; color: white;");
    settingsLayout->addWidget(settingsTitle);

    QLabel *settingsDescription = new QLabel(
        "Базовые инструменты приложения. Настройки оформления, Java и игровых профилей появятся на следующих этапах.",
        settingsPage);
    settingsDescription->setWordWrap(true);
    settingsDescription->setStyleSheet("font-size: 15px; color: rgba(255,255,255,220);");
    settingsLayout->addWidget(settingsDescription);
    settingsLayout->addSpacing(12);

    QLabel *languageLabel = new QLabel("Язык интерфейса", settingsPage);
    languageLabel->setStyleSheet("font-size: 15px; font-weight: 600; color: white;");
    settingsLayout->addWidget(languageLabel);
    QComboBox *languageBox = new QComboBox(settingsPage);
    languageBox->addItem("Русский", "ru");
    languageBox->addItem("English", "en");
    languageBox->setMaximumWidth(240);
    settingsLayout->addWidget(languageBox, 0, Qt::AlignLeft);

    QLabel *appearanceLabel = new QLabel("Цветовая схема", settingsPage);
    appearanceLabel->setStyleSheet("font-size: 15px; font-weight: 600; color: white;");
    settingsLayout->addWidget(appearanceLabel);

    QComboBox *themeBox = new QComboBox(settingsPage);
    themeBox->addItem("Ocean — синий градиент", "ocean");
    themeBox->addItem("Midnight — тёмный", "midnight");
    themeBox->addItem("Aurora — бирюзовый", "aurora");
    themeBox->addItem("Sunset — фиолетовый", "sunset");
    themeBox->setMaximumWidth(300);
    settingsLayout->addWidget(themeBox, 0, Qt::AlignLeft);

    QLabel *gradientColorsLabel = new QLabel("Пользовательские цвета (HEX)", settingsPage);
    gradientColorsLabel->setStyleSheet("font-size: 15px; font-weight: 600; color: white;");
    settingsLayout->addWidget(gradientColorsLabel);

    QHBoxLayout *hexLayout = new QHBoxLayout;
    QLineEdit *gradientStartEdit = new QLineEdit(settingsPage);
    QLineEdit *gradientEndEdit = new QLineEdit(settingsPage);
    gradientStartEdit->setPlaceholderText("#183B68");
    gradientEndEdit->setPlaceholderText("#D9E3ED");
#ifdef Q_OS_ANDROID
    gradientStartEdit->setMaximumWidth(90);
    gradientEndEdit->setMaximumWidth(90);
#else
    gradientStartEdit->setMaximumWidth(150);
    gradientEndEdit->setMaximumWidth(150);
#endif
    hexLayout->addWidget(new QLabel("Начало:", settingsPage));
    hexLayout->addWidget(gradientStartEdit);
    hexLayout->addWidget(new QLabel("Конец:", settingsPage));
    hexLayout->addWidget(gradientEndEdit);
    hexLayout->addStretch();
    settingsLayout->addLayout(hexLayout);

    QLabel *gradientDirectionLabel = new QLabel("Направление градиента", settingsPage);
    gradientDirectionLabel->setStyleSheet("font-size: 15px; font-weight: 600; color: white;");
    settingsLayout->addWidget(gradientDirectionLabel);
    QComboBox *gradientDirectionBox = new QComboBox(settingsPage);
    gradientDirectionBox->addItem("Сверху вниз", "vertical");
    gradientDirectionBox->addItem("Слева направо", "horizontal");
    gradientDirectionBox->addItem("По диагонали", "diagonal");
    gradientDirectionBox->setMaximumWidth(240);
    settingsLayout->addWidget(gradientDirectionBox, 0, Qt::AlignLeft);

    QLabel *backgroundLabel = new QLabel("Фоновое изображение", settingsPage);
    backgroundLabel->setStyleSheet("font-size: 15px; font-weight: 600; color: white;");
    settingsLayout->addWidget(backgroundLabel);
    QLabel *backgroundPathLabel = new QLabel(settingsPage);
    backgroundPathLabel->setWordWrap(true);
    backgroundPathLabel->setStyleSheet("color: rgba(255,255,255,180);");
    QSettings backgroundSettings("MyLauncher", "MyLauncher");
    const QString savedBackground = backgroundSettings.value("appearance/backgroundImage").toString();
    backgroundPathLabel->setText(savedBackground.isEmpty() ? "Используется цветовой фон" : savedBackground);
    QPushButton *chooseBackgroundButton = new QPushButton("Выбрать фото…", settingsPage);
    QPushButton *resetBackgroundButton = new QPushButton("Убрать фото", settingsPage);
    QHBoxLayout *backgroundButtons = new QHBoxLayout;
    backgroundButtons->addWidget(chooseBackgroundButton);
    backgroundButtons->addWidget(resetBackgroundButton);
    backgroundButtons->addStretch();
    settingsLayout->addWidget(backgroundPathLabel);
    settingsLayout->addLayout(backgroundButtons);

    QLabel *minecraftFolderLabel = new QLabel("Папка Minecraft", settingsPage);
    minecraftFolderLabel->setStyleSheet("font-size: 15px; font-weight: 600; color: white;");
    settingsLayout->addWidget(minecraftFolderLabel);

    QLineEdit *minecraftPathEdit = new QLineEdit(settingsPage);
    const QString defaultMinecraftPath = QDir(QStandardPaths::writableLocation(
        QStandardPaths::GenericDataLocation)).filePath(".minecraft");
    QSettings initialSettings("MyLauncher", "MyLauncher");
    minecraftPathEdit->setText(initialSettings.value(
        "minecraft/directory", defaultMinecraftPath).toString());
    minecraftPathEdit->setMinimumWidth(0);
    minecraftPathEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    settingsLayout->addWidget(minecraftPathEdit);

    QPushButton *chooseMinecraftButton = new QPushButton("Выбрать папку…", settingsPage);
    QPushButton *openMinecraftButton = new QPushButton("Открыть папку Minecraft", settingsPage);
    settingsLayout->addWidget(chooseMinecraftButton, 0, Qt::AlignLeft);
    settingsLayout->addWidget(openMinecraftButton, 0, Qt::AlignLeft);
    const SystemInfo startupInfo = collectSystemInfo();

    QLabel *javaTitle = new QLabel("Java Runtime", settingsPage);
    javaTitle->setStyleSheet("font-size: 15px; font-weight: 600; color: white;");
    settingsLayout->addWidget(javaTitle);
    QLabel *javaDescription = new QLabel(
        "Найденные Java Runtime. Выбранный путь будет использоваться как Java по умолчанию для будущих сборок.",
        settingsPage);
    javaDescription->setWordWrap(true);
    javaDescription->setStyleSheet("color: rgba(255,255,255,190);");
    settingsLayout->addWidget(javaDescription);
    QComboBox *javaBox = new QComboBox(settingsPage);
    javaBox->setMinimumWidth(0);
    javaBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    settingsLayout->addWidget(javaBox, 0, Qt::AlignLeft);
    QHBoxLayout *javaButtons = new QHBoxLayout;
    QPushButton *scanJavaButton = new QPushButton("Найти Java", settingsPage);
    QPushButton *browseJavaButton = new QPushButton("Указать java.exe…", settingsPage);
    javaButtons->addWidget(scanJavaButton);
    javaButtons->addWidget(browseJavaButton);
    javaButtons->addStretch();
    settingsLayout->addLayout(javaButtons);

    QPushButton *installManagedJavaButton =
        new QPushButton("Скачать Java автоматически для версии Minecraft", settingsPage);
    settingsLayout->addWidget(installManagedJavaButton, 0, Qt::AlignLeft);
    QLabel *managedJavaProgressLabel = new QLabel(
        "Java Runtime можно хранить отдельно внутри папки Minecraft; системная Java не изменяется.",
        settingsPage);
    managedJavaProgressLabel->setWordWrap(true);
    managedJavaProgressLabel->setStyleSheet("color: rgba(255,255,255,190);");
    settingsLayout->addWidget(managedJavaProgressLabel);
    QHBoxLayout *compatibilityInputLayout = new QHBoxLayout;
    QLabel *minecraftVersionLabel = new QLabel("Проверить для Minecraft:", settingsPage);
    QLineEdit *minecraftVersionEdit = new QLineEdit("1.20.1", settingsPage);
    minecraftVersionEdit->setMaximumWidth(110);
    compatibilityInputLayout->addWidget(minecraftVersionLabel);
    compatibilityInputLayout->addWidget(minecraftVersionEdit);
    compatibilityInputLayout->addStretch();
    settingsLayout->addLayout(compatibilityInputLayout);
    QLabel *javaCompatibilityLabel = new QLabel(settingsPage);
    javaCompatibilityLabel->setWordWrap(true);
    javaCompatibilityLabel->setStyleSheet("color: rgba(255,255,255,220); padding: 4px 0;");
    settingsLayout->addWidget(javaCompatibilityLabel);

    JavaRuntimeInstaller *runtimeInstaller = new JavaRuntimeInstaller(this);
    connect(installManagedJavaButton, &QPushButton::clicked, this, [=]() {
        const QString version = minecraftVersionEdit->text().trimmed();
        if (version.isEmpty()) {
            QMessageBox::information(this, "Kryvoryn", "Укажите версию Minecraft.");
            return;
        }
        QSettings settings("MyLauncher", "MyLauncher");
        const QString gameDirectory = settings.value(
            "minecraft/directory", minecraftPathEdit->text()).toString();
        if (gameDirectory.trimmed().isEmpty()) {
            QMessageBox::warning(this, "Kryvoryn", "Сначала укажите папку Minecraft.");
            return;
        }
        installManagedJavaButton->setEnabled(false);
        managedJavaProgressLabel->setText("Подготовка загрузки Java Runtime…");
        runtimeInstaller->installForMinecraft(version, gameDirectory);
    });
    connect(runtimeInstaller, &JavaRuntimeInstaller::progressChanged, this,
            [managedJavaProgressLabel](const QString &message, int completed, int total) {
        managedJavaProgressLabel->setText(total > 0
            ? QString("%1 (%2/%3)").arg(message).arg(completed).arg(total)
            : message);
    });

    const auto refreshJavaCompatibility = [=]() {
        const int index = javaBox->currentIndex();
        if (index < 0 || !javaBox->itemData(index).isValid()) {
            javaCompatibilityLabel->setText("Java не найдена. Установите подходящую Java или укажите путь вручную.");
            return;
        }
        JavaRuntime runtime;
        if (!JavaManager::inspect(javaBox->itemData(index).toString(), &runtime)) {
            javaCompatibilityLabel->setText("Не удалось запустить выбранную Java для проверки.");
            return;
        }
        const QString message = JavaManager::compatibilityMessage(
            runtime, minecraftVersionEdit->text(), startupInfo.osVersion, startupInfo.osArchitecture);
        javaCompatibilityLabel->setText(message);
    };
    connect(runtimeInstaller, &JavaRuntimeInstaller::installationFinished, this,
            [=](bool success, const QString &executable, const QString &message) {
        installManagedJavaButton->setEnabled(true);
        managedJavaProgressLabel->setText(message);
        if (!success) {
            QMessageBox::warning(this, "Kryvoryn — Java Runtime", message);
            return;
        }
        JavaRuntime runtime;
        if (!JavaManager::inspect(executable, &runtime)) {
            QMessageBox::warning(this, "Kryvoryn",
                "Runtime скачан, но не удалось проверить java.exe: " + executable);
            return;
        }
        int index = javaBox->findData(runtime.executable);
        if (index < 0) {
            javaBox->addItem(runtime.displayName(), runtime.executable);
            index = javaBox->count() - 1;
        }
        javaBox->setCurrentIndex(index);
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("java/defaultExecutable", runtime.executable);
        refreshJavaCompatibility();
    });
    const auto scanJavaRuntimes = [=]() {
        const QString previouslySelected = QSettings("MyLauncher", "MyLauncher")
            .value("java/defaultExecutable").toString();
        javaBox->clear();
        const QList<JavaRuntime> runtimes = JavaManager::discover();
        for (int i = 0; i < runtimes.size(); ++i) {
            javaBox->addItem(runtimes.at(i).displayName(), runtimes.at(i).executable);
        }
        int selected = javaBox->findData(previouslySelected);
        if (selected < 0 && !runtimes.isEmpty())
            selected = 0;
        if (selected >= 0)
            javaBox->setCurrentIndex(selected);
        if (runtimes.isEmpty())
            javaBox->addItem("Java не найдена", QVariant());
        refreshJavaCompatibility();
    };
    connect(scanJavaButton, &QPushButton::clicked, this, scanJavaRuntimes);
    connect(javaBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [=](int index) {
        if (index >= 0 && javaBox->itemData(index).isValid()) {
            QSettings settings("MyLauncher", "MyLauncher");
            settings.setValue("java/defaultExecutable", javaBox->itemData(index).toString());
        }
        refreshJavaCompatibility();
    });
    connect(minecraftVersionEdit, &QLineEdit::textChanged, this,
            [refreshJavaCompatibility](const QString &) { refreshJavaCompatibility(); });
    connect(browseJavaButton, &QPushButton::clicked, this, [=]() {
        const QString path = QFileDialog::getOpenFileName(
            this, "Выберите java.exe", QString(), "Java executable (java.exe)");
        if (path.isEmpty())
            return;
        JavaRuntime runtime;
        if (!JavaManager::inspect(path, &runtime)) {
            QMessageBox::warning(this, "Kryvoryn",
                "Не удалось получить сведения о Java. Убедитесь, что выбран исполняемый файл java.exe.");
            return;
        }
        const int existing = javaBox->findData(runtime.executable);
        if (existing >= 0)
            javaBox->setCurrentIndex(existing);
        else {
            javaBox->addItem(runtime.displayName(), runtime.executable);
            javaBox->setCurrentIndex(javaBox->count() - 1);
        }
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("java/defaultExecutable", runtime.executable);
        refreshJavaCompatibility();
    });
    scanJavaRuntimes();

    QLabel *systemStatusLabel = new QLabel(settingsPage);
    systemStatusLabel->setWordWrap(true);
    systemStatusLabel->setStyleSheet("color: rgba(255,255,255,220); padding: 8px 0;");
    settingsLayout->addWidget(systemStatusLabel);
    const QString javaStatus = startupInfo.javaPath.isEmpty()
        ? "Java не найдена в PATH" : "Java обнаружена: " + startupInfo.javaVersion;
    systemStatusLabel->setText(
        "Проверка системы: ОС " + startupInfo.operatingSystem + " " +
        startupInfo.osVersion + "; архитектура " + startupInfo.osArchitecture +
        "; память: " + startupInfo.memory + "; " + javaStatus);

    QPushButton *openDataButton = new QPushButton("Открыть папку данных Kryvoryn", settingsPage);
    QPushButton *refreshReportButton = new QPushButton("Обновить system-info.txt", settingsPage);
    QPushButton *showReportButton = new QPushButton("Показать информацию о системе", settingsPage);
    settingsLayout->addWidget(openDataButton, 0, Qt::AlignLeft);
    settingsLayout->addWidget(refreshReportButton, 0, Qt::AlignLeft);
    settingsLayout->addWidget(showReportButton, 0, Qt::AlignLeft);
    settingsLayout->addStretch();
    QScrollArea *settingsScroll = new QScrollArea(root);
    settingsScroll->setWidgetResizable(true);
    settingsScroll->setFrameShape(QFrame::NoFrame);
    settingsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    settingsScroll->setStyleSheet("QScrollArea { background: transparent; border: 0; } QScrollArea QWidget#qt_scrollarea_viewport { background: transparent; } QScrollBar:vertical { width: 0px; }");
    settingsScroll->setWidget(settingsPage);
    pages->addWidget(settingsScroll);

    const int pageForNavigation[] = {0, 1, 2, 3, 4, 5, 6};
    connect(nav, &QListWidget::currentRowChanged, this, [=](int row) {
        if (row >= 0 && row < 7)
            pages->setCurrentIndex(pageForNavigation[row]);
    });

    const auto applyLanguage = [=](const QString &language) {
        const bool en = language == "en";
        setWindowTitle(en ? "MineHub" : "MineHub");
        nav->item(0)->setText(en ? "Play" : "Играть");
        nav->item(1)->setText(en ? "Accounts" : "Аккаунты");
        nav->item(2)->setText(en ? "Servers" : "Серверы");
        nav->item(3)->setText(en ? "Mods & resources" : "Моды и ресурсы");
        nav->item(4)->setText(en ? "My instances" : "Мои сборки");
        nav->item(5)->setText(en ? "Minecraft versions" : "Версии Minecraft");
        nav->item(6)->setText(en ? "Settings" : "Настройки");
        settingsTitle->setText(en ? "Settings" : "Настройки");
        settingsDescription->setText(en
            ? "Application basics. Appearance, Java and game profile options are configured here."
            : "Базовые инструменты приложения. Здесь настраиваются оформление и основные параметры.");
        languageLabel->setText(en ? "Interface language" : "Язык интерфейса");
        appearanceLabel->setText(en ? "Color preset" : "Цветовая схема");
        gradientColorsLabel->setText(en ? "Custom gradient colors (HEX)" : "Пользовательские цвета (HEX)");
        gradientDirectionLabel->setText(en ? "Gradient direction" : "Направление градиента");
        gradientDirectionBox->setItemText(0, en ? "Top to bottom" : "Сверху вниз");
        gradientDirectionBox->setItemText(1, en ? "Left to right" : "Слева направо");
        gradientDirectionBox->setItemText(2, en ? "Diagonal" : "По диагонали");
        backgroundLabel->setText(en ? "Launcher background photo" : "Фоновое изображение");
        chooseBackgroundButton->setText(en ? "Choose photo…" : "Выбрать фото…");
        resetBackgroundButton->setText(en ? "Remove photo" : "Убрать фото");
        minecraftFolderLabel->setText(en ? "Minecraft directory" : "Папка Minecraft");
        chooseMinecraftButton->setText(en ? "Choose folder…" : "Выбрать папку…");
        openMinecraftButton->setText(en ? "Open Minecraft folder" : "Открыть папку Minecraft");
        openDataButton->setText(en ? "Open Kryvoryn data folder" : "Открыть папку данных Kryvoryn");
        refreshReportButton->setText(en ? "Refresh system-info.txt" : "Обновить system-info.txt");
        showReportButton->setText(en ? "Show system information" : "Показать информацию о системе");
        hexLayout->itemAt(0)->widget()->setVisible(true);
        systemStatusLabel->setText(en
            ? "System check: " + startupInfo.operatingSystem + " " + startupInfo.osVersion +
              "; architecture " + startupInfo.osArchitecture + "; memory: " +
              startupInfo.memory + "; " +
              (startupInfo.javaPath.isEmpty() ? "Java not found in PATH" : "Java detected: " + startupInfo.javaVersion)
            : "Проверка системы: ОС " + startupInfo.operatingSystem + " " +
              startupInfo.osVersion + "; архитектура " + startupInfo.osArchitecture +
              "; память: " + startupInfo.memory + "; " +
              (startupInfo.javaPath.isEmpty() ? "Java не найдена в PATH" : "Java обнаружена: " + startupInfo.javaVersion));
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("appearance/language", language);
    };
    int languageIndex = languageBox->findData(
        QSettings("MyLauncher", "MyLauncher").value("appearance/language", "ru").toString());
    languageBox->setCurrentIndex(languageIndex < 0 ? 0 : languageIndex);
    applyLanguage(languageBox->currentData().toString());
    connect(languageBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [languageBox, applyLanguage](int index) {
        applyLanguage(languageBox->itemData(index).toString());
    });

    connect(chooseBackgroundButton, &QPushButton::clicked, this, [this, backgroundPathLabel]() {
        const QString selected = QFileDialog::getOpenFileName(
            this, "Выберите фото для фона", QString(),
            "Изображения (*.png *.jpg *.jpeg *.bmp *.webp)");
        if (selected.isEmpty())
            return;
        const QImageReader reader(selected);
        if (!reader.canRead()) {
            QMessageBox::warning(this, "MineHub", "Не удалось открыть выбранное изображение.");
            return;
        }
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("appearance/backgroundImage", QDir::toNativeSeparators(selected));
        backgroundPathLabel->setText(QDir::toNativeSeparators(selected));
        statusLabel->setText("Фото фона сохранено.");
        Q_UNUSED(reader);
    });
    connect(resetBackgroundButton, &QPushButton::clicked, this, [this, backgroundPathLabel]() {
        QSettings settings("MyLauncher", "MyLauncher");
        settings.remove("appearance/backgroundImage");
        backgroundPathLabel->setText("Используется цветовой фон");
        statusLabel->setText("Фото фона убрано.");
    });

    connect(chooseMinecraftButton, &QPushButton::clicked, this, [this, minecraftPathEdit]() {
        const QString selected = QFileDialog::getExistingDirectory(
            this, "Выберите папку Minecraft", minecraftPathEdit->text());
        if (!selected.isEmpty()) {
            minecraftPathEdit->setText(QDir::cleanPath(selected));
            QSettings settings("MyLauncher", "MyLauncher");
            settings.setValue("minecraft/directory", QDir::cleanPath(selected));
            statusLabel->setText("Папка Minecraft сохранена");
        }
    });

    connect(minecraftPathEdit, &QLineEdit::editingFinished, this, [minecraftPathEdit]() {
        const QString rawPath = minecraftPathEdit->text().trimmed();
        if (!rawPath.isEmpty()) {
            const QString path = QDir::cleanPath(rawPath);
            minecraftPathEdit->setText(path);
            QSettings settings("MyLauncher", "MyLauncher");
            settings.setValue("minecraft/directory", path);
        }
    });

    connect(openMinecraftButton, &QPushButton::clicked, this, [this, minecraftPathEdit]() {
        const QString path = minecraftPathEdit->text().trimmed();
        if (path.isEmpty() || !QDir(path).exists()) {
            QMessageBox::warning(this, "Kryvoryn",
                "Папка не существует. Выберите существующую папку или создайте её в проводнике.");
            return;
        }
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });

    connect(openDataButton, &QPushButton::clicked, this, []() {
        const QString path = appDataDirectory();
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
            QMessageBox::warning(0, "Kryvoryn",
                "Не удалось открыть папку данных:\n" + path);
        }
    });

    connect(refreshReportButton, &QPushButton::clicked, this, [this]() {
        const SystemInfo info = collectSystemInfo();
        const QString path = saveSystemReport(info);
        if (path.isEmpty()) {
            QMessageBox::warning(this, "Kryvoryn",
                "Не удалось записать system-info.txt. Проверьте права доступа к папке данных.");
            return;
        }
        statusLabel->setText("Отчёт системы обновлён");
        QMessageBox::information(this, "Kryvoryn",
            "Отчёт обновлён:\n" + path);
    });

    connect(showReportButton, &QPushButton::clicked, this, []() {
        const SystemInfo info = collectSystemInfo();
        QMessageBox::information(0, "Информация о системе", info.report());
    });

    QWidget *content = new QWidget(root);
    QVBoxLayout *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->addWidget(pages, 1);

    statusLabel = new QLabel("Kryvoryn  |  Готов к работе", content);
    statusLabel->setStyleSheet("color: rgba(255,255,255,175); padding: 6px;");
    contentLayout->addWidget(statusLabel);
    operationProgress->setVisible(false);
    contentLayout->addWidget(operationProgress);

    layout->addWidget(topbar);
    layout->addWidget(content, 1);
    setCentralWidget(root);

    QSettings appearanceSettings("MyLauncher", "MyLauncher");
    const QString savedTheme = appearanceSettings.value("appearance/theme", "ocean").toString();
    int themeIndex = themeBox->findData(savedTheme);
    if (themeIndex < 0)
        themeIndex = 0;
    themeBox->setCurrentIndex(themeIndex);

    const QStringList presetStarts = QStringList()
        << "#183B68" << "#090E1B" << "#063B43" << "#38204F";
    const QStringList presetEnds = QStringList()
        << "#D9E3ED" << "#35445B" << "#B8D8D2" << "#E3C4C8";
    const auto setPresetColors = [themeBox, gradientStartEdit, gradientEndEdit,
                                  presetStarts, presetEnds](int index) {
        if (index >= 0 && index < presetStarts.size()) {
            gradientStartEdit->setText(presetStarts.at(index));
            gradientEndEdit->setText(presetEnds.at(index));
        }
    };
    if (appearanceSettings.contains("appearance/startColor")) {
        gradientStartEdit->setText(appearanceSettings.value("appearance/startColor").toString());
        gradientEndEdit->setText(appearanceSettings.value("appearance/endColor").toString());
    } else {
        setPresetColors(themeIndex);
    }

    int directionIndex = gradientDirectionBox->findData(
        appearanceSettings.value("appearance/direction", "vertical").toString());
    gradientDirectionBox->setCurrentIndex(directionIndex < 0 ? 0 : directionIndex);

    const auto applyCustomTheme = [root, gradientStartEdit, gradientEndEdit,
                                   gradientDirectionBox]() {
        QColor first(gradientStartEdit->text().trimmed());
        QColor last(gradientEndEdit->text().trimmed());
        if (!first.isValid() || !last.isValid()) {
            gradientStartEdit->setStyleSheet(first.isValid() ? "" : "border: 1px solid #ff6464;");
            gradientEndEdit->setStyleSheet(last.isValid() ? "" : "border: 1px solid #ff6464;");
            return;
        }
        gradientStartEdit->setStyleSheet("");
        gradientEndEdit->setStyleSheet("");
        const QString direction = gradientDirectionBox->currentData().toString();
        QString geometry = "x1:0, y1:0, x2:0, y2:1";
        if (direction == "horizontal")
            geometry = "x1:0, y1:0, x2:1, y2:0";
        else if (direction == "diagonal")
            geometry = "x1:0, y1:0, x2:1, y2:1";

        QSettings appearance("MyLauncher", "MyLauncher");
        const QString backgroundImage = appearance.value("appearance/backgroundImage").toString();
        QString rootBackground = QString("QWidget#root { background: qlineargradient(%1, stop:0 %2, stop:1 %3); }")
                .arg(geometry, first.name(), last.name());
        if (!backgroundImage.isEmpty() && QFileInfo(backgroundImage).isFile()) {
            const QString imageUrl = QUrl::fromLocalFile(backgroundImage).toString();
            rootBackground = QString("QWidget#root { border-image: url(%1) 0 0 0 0 stretch stretch; }")
                .arg(imageUrl);
        }
        root->setStyleSheet(
            rootBackground +
            " QFrame#sidebar { background: rgba(8,18,32,205); border-radius: 12px; }"
            " QLabel { color: white; }"
            " QPushButton { background: #285985; color: white;"
            " border: 0; border-radius: 8px; padding: 10px 16px; font-weight: 600; }"
            " QPushButton:hover { background: #3478b5; }"
            " QPushButton:pressed { background: #1d456c; }"
            " QPushButton:disabled { background: #34475b; color: #aab7c4; }"
            " QWidget#root QWidget { color: white; }"
            " QComboBox, QLineEdit { background: rgba(8,18,32,240); color: white;"
            " border: 1px solid rgba(150,190,230,110); border-radius: 8px; padding: 9px 12px;"
            " font-family: 'Segoe UI', 'Arial'; font-size: 11pt; font-weight: 600; }"
            " QComboBox:hover { border: 1px solid #58a6ef; }"
            " QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 30px; border: 0; }"
            " QComboBox QAbstractItemView { background: #14283f; color: white;"
            " selection-background-color: #2876c7; border: 1px solid #426080; outline: 0; padding: 5px;"
            " font-family: 'Segoe UI', 'Arial'; font-size: 11pt; }"
            " QComboBox QAbstractItemView::item { min-height: 30px; padding: 6px 10px; }"
            " QListWidget#themedList { background: rgba(9,20,34,210); color: white; border: 1px solid rgba(255,255,255,45); border-radius: 9px; font-size: 13px; }"
            " QListWidget#themedList::item { padding: 11px 12px; border-bottom: 1px solid rgba(255,255,255,18); }"
            " QListWidget#themedList::item:selected { background: #285985; }"
            " QScrollArea, QScrollArea QWidget#qt_scrollarea_viewport { background: transparent; border: 0; }"
            " QScrollBar:vertical { width: 0px; }"
            " QToolTip { color: white; background: #101d30; border: 1px solid #53677f; }");

        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("appearance/startColor", first.name(QColor::HexRgb));
        settings.setValue("appearance/endColor", last.name(QColor::HexRgb));
        settings.setValue("appearance/direction", direction);
    };

    connect(chooseBackgroundButton, &QPushButton::clicked, this,
            [applyCustomTheme]() { applyCustomTheme(); });
    connect(resetBackgroundButton, &QPushButton::clicked, this,
            [applyCustomTheme]() { applyCustomTheme(); });

    connect(themeBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [themeBox, setPresetColors, applyCustomTheme](int index) {
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("appearance/theme", themeBox->itemData(index).toString());
        setPresetColors(index);
        applyCustomTheme();
    });
    connect(gradientStartEdit, &QLineEdit::editingFinished, this, applyCustomTheme);
    connect(gradientEndEdit, &QLineEdit::editingFinished, this, applyCustomTheme);
    connect(gradientDirectionBox,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [applyCustomTheme](int) { applyCustomTheme(); });
    applyCustomTheme();

        QSettings firstRunSettings("MyLauncher", "MyLauncher");
    if (!firstRunSettings.value("setup/completed", false).toBool()) {
        QDialog setupDialog(this);
        setupDialog.setWindowTitle("Первый запуск MyLauncher");
        setupDialog.setMinimumWidth(480);
        QVBoxLayout *setupLayout = new QVBoxLayout(&setupDialog);
        QLabel *welcome = new QLabel("Добро пожаловать в MyLauncher!", &setupDialog);
        welcome->setStyleSheet("font-size: 22px; font-weight: 700;");
        setupLayout->addWidget(welcome);
        QLabel *setupDescription = new QLabel(
            "Перед началом выберите папку, в которой лаунчер будет хранить файлы Minecraft. "
            "Путь можно будет изменить позднее в настройках.", &setupDialog);
        setupDescription->setWordWrap(true);
        setupLayout->addWidget(setupDescription);
        QLineEdit *setupPath = new QLineEdit(minecraftPathEdit->text(), &setupDialog);
        setupLayout->addWidget(setupPath);
        QPushButton *setupBrowse = new QPushButton("Обзор…", &setupDialog);
        setupLayout->addWidget(setupBrowse, 0, Qt::AlignLeft);
        QLabel *setupSystem = new QLabel(
            "Обнаружено: " + startupInfo.operatingSystem + " " + startupInfo.osVersion +
            ", " + startupInfo.osArchitecture + ", " + startupInfo.processArchitecture,
            &setupDialog);
        setupSystem->setWordWrap(true);
        setupLayout->addWidget(setupSystem);
        QDialogButtonBox *setupButtons = new QDialogButtonBox(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &setupDialog);
        setupButtons->button(QDialogButtonBox::Ok)->setText("Продолжить");
        setupButtons->button(QDialogButtonBox::Cancel)->setText("Позже");
        setupLayout->addWidget(setupButtons);
        connect(setupBrowse, &QPushButton::clicked, &setupDialog, [&setupDialog, setupPath]() {
            const QString selected = QFileDialog::getExistingDirectory(
                &setupDialog, "Выберите папку Minecraft", setupPath->text());
            if (!selected.isEmpty())
                setupPath->setText(QDir::cleanPath(selected));
        });
        connect(setupButtons, &QDialogButtonBox::accepted, &setupDialog, &QDialog::accept);
        connect(setupButtons, &QDialogButtonBox::rejected, &setupDialog, &QDialog::reject);
        if (setupDialog.exec() == QDialog::Accepted) {
            const QString rawSelectedPath = setupPath->text().trimmed();
            if (!rawSelectedPath.isEmpty()) {
                const QString selectedPath = QDir::cleanPath(rawSelectedPath);
                firstRunSettings.setValue("minecraft/directory", selectedPath);
                minecraftPathEdit->setText(selectedPath);
            }
            firstRunSettings.setValue("setup/completed", true);
        }
    }

    const QString reportPath = saveSystemReport(collectSystemInfo());
    if (!reportPath.isEmpty())
        statusLabel->setToolTip("Отчёт системы: " + reportPath);
    else
        statusLabel->setText("Alpha 0.1  |  Не удалось записать system-info.txt");
}

QWidget *MainWindow::makePage(const QString &title, const QString &description)
{
    QWidget *page = new QWidget;
    QVBoxLayout *v = new QVBoxLayout(page);
    v->setContentsMargins(28, 28, 28, 28);
    v->addStretch();

    QLabel *heading = new QLabel(title, page);
    heading->setStyleSheet("font-size: 30px; font-weight: 700; color: white;");
    v->addWidget(heading);

    QLabel *body = new QLabel(description, page);
    body->setWordWrap(true);
    body->setStyleSheet("font-size: 15px; color: rgba(255,255,255,220);");
    v->addWidget(body);

    v->addStretch();
    return page;
}
