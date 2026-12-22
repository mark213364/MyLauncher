#include "androidmainwindow.h"
#include "minecraftversionmanager.h"
#include "minecraftinstaller.h"

#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSizePolicy>
#include <QStringList>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QTimer>
#include <QMessageBox>

static QWidget *makeMobilePage(QWidget *content)
{
    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(content);
    return scroll;
}

static QLabel *makeHeading(const QString &text, QWidget *parent)
{
    QLabel *label = new QLabel(text, parent);
    label->setWordWrap(true);
    label->setStyleSheet("font-size: 25px; font-weight: 800; color: #f4f8ff;");
    return label;
}

AndroidMainWindow::AndroidMainWindow(QWidget *parent)
    : QMainWindow(parent), pages(0), versionBox(0), playerNameEdit(0),
      statusLabel(0), storagePathLabel(0), progressBar(0),
      versionManager(0), installer(0)
{
    setWindowTitle("Kryvoryn");
    resize(420, 820);
    setMinimumSize(300, 420);

    const QStringList appDataLocations = QStandardPaths::standardLocations(QStandardPaths::AppDataLocation);
    const QString externalAppData = appDataLocations.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        : appDataLocations.last();
    minecraftDirectory = QDir(externalAppData).filePath(".minecraft");
    if (!QDir().mkpath(minecraftDirectory)) {
        const QString privateAppData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        minecraftDirectory = QDir(privateAppData).filePath(".minecraft");
        QDir().mkpath(minecraftDirectory);
    }
    QSettings("MyLauncher", "MyLauncher").setValue("minecraft/directory", minecraftDirectory);

    QWidget *root = new QWidget(this);
    root->setObjectName("mobileRoot");
    QVBoxLayout *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(12, 12, 12, 10);
    rootLayout->setSpacing(10);

    QHBoxLayout *brandRow = new QHBoxLayout;
    QLabel *brand = new QLabel("KRYVORYN", root);
    brand->setStyleSheet("font-size: 19px; font-weight: 900; letter-spacing: 2px; color: #ffffff;");
    QLabel *edition = new QLabel("MINECRAFT", root);
    edition->setStyleSheet("font-size: 10px; font-weight: 700; color: #69c9ff;");
    brandRow->addWidget(brand);
    brandRow->addStretch();
    brandRow->addWidget(edition);
    rootLayout->addLayout(brandRow);

    pages = new QStackedWidget(root);
    rootLayout->addWidget(pages, 1);

    QWidget *home = new QWidget;
    QVBoxLayout *homeLayout = new QVBoxLayout(home);
    homeLayout->setContentsMargins(8, 12, 8, 12);
    homeLayout->setSpacing(14);
    QLabel *welcome = makeHeading("Твоя игра. Твои правила.", home);
    homeLayout->addWidget(welcome);
    QLabel *intro = new QLabel("Выбери версию Minecraft и подготовь игровые файлы.", home);
    intro->setWordWrap(true);
    intro->setStyleSheet("font-size: 14px; color: #aabbd0;");
    homeLayout->addWidget(intro);

    QFrame *playCard = new QFrame(home);
    playCard->setObjectName("mobileCard");
    QVBoxLayout *playLayout = new QVBoxLayout(playCard);
    playLayout->setContentsMargins(16, 18, 16, 18);
    playLayout->setSpacing(12);
    QLabel *versionCaption = new QLabel("ВЕРСИЯ ИГРЫ", playCard);
    versionCaption->setStyleSheet("font-size: 11px; font-weight: 800; color: #78cfff;");
    playLayout->addWidget(versionCaption);
    versionBox = new QComboBox(playCard);
    versionBox->setMinimumHeight(48);
    versionBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    playLayout->addWidget(versionBox);

    QLabel *nameCaption = new QLabel("ИМЯ ИГРОКА", playCard);
    nameCaption->setStyleSheet("font-size: 11px; font-weight: 800; color: #78cfff;");
    playLayout->addWidget(nameCaption);
    playerNameEdit = new QLineEdit(playCard);
    playerNameEdit->setMinimumHeight(48);
    playerNameEdit->setPlaceholderText("Например, Steve");
    playerNameEdit->setText(QSettings("MyLauncher", "MyLauncher")
        .value("accounts/activeName", "Player").toString());
    playLayout->addWidget(playerNameEdit);

    QPushButton *installButton = new QPushButton("УСТАНОВИТЬ ВЕРСИЮ", playCard);
    installButton->setMinimumHeight(54);
    installButton->setObjectName("primaryButton");
    playLayout->addWidget(installButton);
    QLabel *launchNote = new QLabel(
        "Установка игровых файлов доступна. Запуск Java Edition непосредственно на Android "
        "потребует отдельного Android-совместимого Java runtime и механизма запуска.",
        playCard);
    launchNote->setWordWrap(true);
    launchNote->setStyleSheet("font-size: 12px; color: #aabbd0;");
    playLayout->addWidget(launchNote);
    homeLayout->addWidget(playCard);
    homeLayout->addStretch();
    pages->addWidget(makeMobilePage(home));

    QWidget *accountPage = new QWidget;
    QVBoxLayout *accountLayout = new QVBoxLayout(accountPage);
    accountLayout->setContentsMargins(8, 12, 8, 12);
    accountLayout->setSpacing(14);
    accountLayout->addWidget(makeHeading("Профиль", accountPage));
    QLabel *accountHint = new QLabel("Локальное имя игрока для офлайн-профиля.", accountPage);
    accountHint->setWordWrap(true);
    accountHint->setStyleSheet("color: #aabbd0;");
    accountLayout->addWidget(accountHint);
    QLineEdit *accountEdit = new QLineEdit(accountPage);
    accountEdit->setMinimumHeight(48);
    accountEdit->setPlaceholderText("3–16 символов: A–Z, 0–9, _");
    accountEdit->setText(playerNameEdit->text());
    accountLayout->addWidget(accountEdit);
    QPushButton *saveAccount = new QPushButton("СОХРАНИТЬ ПРОФИЛЬ", accountPage);
    saveAccount->setMinimumHeight(50);
    accountLayout->addWidget(saveAccount);
    accountLayout->addStretch();
    pages->addWidget(makeMobilePage(accountPage));

    QWidget *versionsPage = new QWidget;
    QVBoxLayout *versionsLayout = new QVBoxLayout(versionsPage);
    versionsLayout->setContentsMargins(8, 12, 8, 12);
    versionsLayout->setSpacing(12);
    versionsLayout->addWidget(makeHeading("Версии Minecraft", versionsPage));
    QLabel *versionsInfo = new QLabel("Каталог загружается из официального манифеста Mojang.", versionsPage);
    versionsInfo->setWordWrap(true);
    versionsInfo->setStyleSheet("color: #aabbd0;");
    versionsLayout->addWidget(versionsInfo);
    QPushButton *refreshButton = new QPushButton("ОБНОВИТЬ КАТАЛОГ", versionsPage);
    refreshButton->setMinimumHeight(48);
    versionsLayout->addWidget(refreshButton);
    versionsLayout->addStretch();
    pages->addWidget(makeMobilePage(versionsPage));

    QWidget *settingsPage = new QWidget;
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage);
    settingsLayout->setContentsMargins(8, 12, 8, 12);
    settingsLayout->setSpacing(12);
    settingsLayout->addWidget(makeHeading("Хранилище", settingsPage));
    QLabel *storageHint = new QLabel(
        "Папка создаётся автоматически в выделенном хранилище приложения. "
        "Android не будет спрашивать разрешение на выбор каталога.", settingsPage);
    storageHint->setWordWrap(true);
    storageHint->setStyleSheet("color: #aabbd0;");
    settingsLayout->addWidget(storageHint);
    storagePathLabel = new QLabel(minecraftDirectory, settingsPage);
    storagePathLabel->setWordWrap(true);
    storagePathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    storagePathLabel->setStyleSheet("color: #78cfff; background: #101c2c; padding: 12px; border-radius: 10px;");
    settingsLayout->addWidget(storagePathLabel);
    settingsLayout->addStretch();
    pages->addWidget(makeMobilePage(settingsPage));

    QHBoxLayout *navigation = new QHBoxLayout;
    navigation->setSpacing(6);
    const QStringList names = QStringList() << "Игра" << "Профиль" << "Версии" << "Папка";
    for (int i = 0; i < names.size(); ++i) {
        QPushButton *button = new QPushButton(names.at(i), root);
        button->setMinimumHeight(48);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setProperty("pageIndex", i);
        navigation->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, i]() {
            pages->setCurrentIndex(i);
        });
    }
    rootLayout->addLayout(navigation);

    statusLabel = new QLabel("Готово к работе", root);
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet("font-size: 12px; color: #aabbd0; padding: 2px;");
    rootLayout->addWidget(statusLabel);
    progressBar = new QProgressBar(root);
    progressBar->setRange(0, 100);
    progressBar->setTextVisible(false);
    progressBar->setFixedHeight(6);
    progressBar->hide();
    rootLayout->addWidget(progressBar);

    setCentralWidget(root);
    setStyleSheet(
        "QWidget#mobileRoot { background: #071321; color: #f4f8ff; }"
        "QFrame#mobileCard { background: #102238; border: 1px solid #234260; border-radius: 18px; }"
        "QLabel { color: #f4f8ff; }"
        "QLineEdit, QComboBox { background: #0a1929; color: white; border: 1px solid #294965; border-radius: 11px; padding: 10px 12px; font-size: 15px; }"
        "QPushButton { background: #18334e; color: white; border: 1px solid #2d4d69; border-radius: 12px; padding: 9px 5px; font-weight: 700; }"
        "QPushButton:pressed { background: #285985; }"
        "QPushButton#primaryButton { background: #1689d5; border: 0; font-size: 15px; }"
        "QProgressBar { background: #1a2c3e; border: 0; border-radius: 3px; }"
        "QProgressBar::chunk { background: #35c3f5; border-radius: 3px; }");

    versionManager = new MinecraftVersionManager(this);
    installer = new MinecraftInstaller(this);
    connect(versionManager, &MinecraftVersionManager::updated, this, [this]() {
        refreshVersions();
        setStatus("Каталог версий обновлён");
    });
    connect(versionManager, &MinecraftVersionManager::refreshFinished, this,
            [this](bool success, const QString &message) {
        setStatus(success ? "Каталог Minecraft готов" : message);
    });
    connect(installer, &MinecraftInstaller::progressChanged, this,
            [this](const QString &message, int current, int total) {
        setStatus(message);
        progressBar->setVisible(total > 0);
        if (total > 0) {
            progressBar->setRange(0, total);
            progressBar->setValue(current);
        }
    });
    connect(refreshButton, &QPushButton::clicked, versionManager, &MinecraftVersionManager::refresh);
    connect(saveAccount, &QPushButton::clicked, this, [this, accountEdit]() {
        const QString name = accountEdit->text().trimmed();
        if (name.length() < 3 || name.length() > 16) {
            setStatus("Имя должно содержать от 3 до 16 символов.");
            return;
        }
        for (int i = 0; i < name.size(); ++i) {
            const QChar c = name.at(i);
            if (!(c.isLetterOrNumber() && c.unicode() < 128) && c != QLatin1Char('_')) {
                setStatus("Допустимы только латинские буквы, цифры и _.");
                return;
            }
        }
        playerNameEdit->setText(name);
        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("accounts/activeName", name);
        settings.setValue("accounts/offlineName", name);
        setStatus("Профиль сохранён: " + name);
    });
    connect(installButton, &QPushButton::clicked, this, [this, installButton]() {
        const QString versionId = versionBox->currentData().toString();
        if (versionId.isEmpty()) {
            setStatus("Сначала дождитесь загрузки каталога версий.");
            return;
        }
        QSettings settings("MyLauncher", "MyLauncher");
        const QString player = playerNameEdit->text().trimmed();
        if (player.isEmpty()) {
            setStatus("Укажите имя игрока в профиле.");
            return;
        }
        settings.setValue("accounts/activeName", player);
        installButton->setEnabled(false);
        progressBar->show();
        QString error;
        const bool ok = installer->installVersion(versionId, minecraftDirectory,
            QString(), &error);
        installButton->setEnabled(true);
        progressBar->hide();
        setStatus(ok ? "Файлы Minecraft " + versionId + " установлены."
                     : "Не удалось установить: " + error);
    });

    versionManager->loadCache();
    refreshVersions();
    if (versionManager->versions().isEmpty()) {
        QTimer::singleShot(0, versionManager, [this]() { versionManager->refresh(); });
    }
}

void AndroidMainWindow::setStatus(const QString &message)
{
    statusLabel->setText(message);
}

void AndroidMainWindow::refreshVersions()
{
    const QString selected = versionBox->currentData().toString();
    versionBox->clear();
    const QList<MinecraftVersion> available = versionManager->versions();
    for (int i = 0; i < available.size(); ++i) {
        const MinecraftVersion version = available.at(i);
        versionBox->addItem(version.id + " · " + version.type, version.id);
    }
    int index = versionBox->findData(selected);
    if (index < 0 && !versionManager->latestRelease().isEmpty())
        index = versionBox->findData(versionManager->latestRelease());
    if (index < 0 && versionBox->count() > 0)
        index = 0;
    if (index >= 0)
        versionBox->setCurrentIndex(index);
}
