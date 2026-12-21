#include "mainwindow.h"
#include "systeminfo.h"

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
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QUrl>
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
    setWindowTitle("MyLauncher — Alpha 0.1");
    resize(1000, 650);
    setMinimumSize(760, 500);

    QWidget *root = new QWidget(this);
    root->setObjectName("root");
    QHBoxLayout *layout = new QHBoxLayout(root);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(16);

    QFrame *sidebar = new QFrame(root);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(205);
    QVBoxLayout *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(14, 18, 14, 14);

    QLabel *brand = new QLabel("MyLauncher", sidebar);
    brand->setStyleSheet("font-size: 22px; font-weight: 700; color: white;");
    side->addWidget(brand);

    QLabel *subtitle = new QLabel("Minecraft launcher", sidebar);
    subtitle->setStyleSheet("color: rgba(255,255,255,170);");
    side->addWidget(subtitle);
    side->addSpacing(22);

    QListWidget *nav = new QListWidget(sidebar);
    nav->addItems(QStringList()
        << "Главная" << "Мои сборки" << "Моды и ресурсы"
        << "Аккаунты" << "Серверы" << "Настройки");
    nav->setCurrentRow(0);
    nav->setFrameShape(QFrame::NoFrame);
    nav->setStyleSheet(
        "QListWidget { background: transparent; color: white; border: 0; font-size: 14px; }"
        "QListWidget::item { padding: 12px 10px; border-radius: 7px; }"
        "QListWidget::item:selected { background: rgba(255,255,255,45); }"
        "QListWidget::item:hover { background: rgba(255,255,255,22); }");
    side->addWidget(nav, 1);

    pages = new QStackedWidget(root);
    pages->addWidget(makePage("Добро пожаловать",
        "Это начальный каркас MyLauncher. Игровые функции будут добавляться поэтапно."));
    pages->addWidget(makePage("Мои сборки",
        "Здесь появятся независимые профили Minecraft."));
    pages->addWidget(makePage("Моды и ресурсы",
        "Здесь появятся менеджеры модов, ресурс-паков, шейдеров и datapacks."));
    pages->addWidget(makePage("Аккаунты",
        "Здесь появится поддерживаемая авторизация игровых аккаунтов."));
    pages->addWidget(makePage("Серверы",
        "Здесь появится необязательный каталог серверов."));

    QWidget *settingsPage = new QWidget;
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage);
    settingsLayout->setContentsMargins(28, 28, 28, 28);
    settingsLayout->setSpacing(12);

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
    gradientStartEdit->setMaximumWidth(150);
    gradientEndEdit->setMaximumWidth(150);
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

    QLabel *minecraftFolderLabel = new QLabel("Папка Minecraft", settingsPage);
    minecraftFolderLabel->setStyleSheet("font-size: 15px; font-weight: 600; color: white;");
    settingsLayout->addWidget(minecraftFolderLabel);

    QLineEdit *minecraftPathEdit = new QLineEdit(settingsPage);
    const QString defaultMinecraftPath = QDir(QStandardPaths::writableLocation(
        QStandardPaths::GenericDataLocation)).filePath(".minecraft");
    QSettings initialSettings("MyLauncher", "MyLauncher");
    minecraftPathEdit->setText(initialSettings.value(
        "minecraft/directory", defaultMinecraftPath).toString());
    minecraftPathEdit->setMinimumWidth(360);
    settingsLayout->addWidget(minecraftPathEdit);

    QPushButton *chooseMinecraftButton = new QPushButton("Выбрать папку…", settingsPage);
    QPushButton *openMinecraftButton = new QPushButton("Открыть папку Minecraft", settingsPage);
    settingsLayout->addWidget(chooseMinecraftButton, 0, Qt::AlignLeft);
    settingsLayout->addWidget(openMinecraftButton, 0, Qt::AlignLeft);

    QLabel *systemStatusLabel = new QLabel(settingsPage);
    systemStatusLabel->setWordWrap(true);
    systemStatusLabel->setStyleSheet("color: rgba(255,255,255,220); padding: 8px 0;");
    settingsLayout->addWidget(systemStatusLabel);
    const SystemInfo startupInfo = collectSystemInfo();
    const QString javaStatus = startupInfo.javaPath.isEmpty()
        ? "Java не найдена в PATH" : "Java обнаружена: " + startupInfo.javaVersion;
    systemStatusLabel->setText(
        "Проверка системы: ОС " + startupInfo.operatingSystem + " " +
        startupInfo.osVersion + "; архитектура " + startupInfo.osArchitecture +
        "; память: " + startupInfo.memory + "; " + javaStatus);

    QPushButton *openDataButton = new QPushButton("Открыть папку данных MyLauncher", settingsPage);
    QPushButton *refreshReportButton = new QPushButton("Обновить system-info.txt", settingsPage);
    QPushButton *showReportButton = new QPushButton("Показать информацию о системе", settingsPage);
    settingsLayout->addWidget(openDataButton, 0, Qt::AlignLeft);
    settingsLayout->addWidget(refreshReportButton, 0, Qt::AlignLeft);
    settingsLayout->addWidget(showReportButton, 0, Qt::AlignLeft);
    settingsLayout->addStretch();
    pages->addWidget(settingsPage);

    connect(nav, SIGNAL(currentRowChanged(int)),
            pages, SLOT(setCurrentIndex(int)));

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
            QMessageBox::warning(this, "MyLauncher",
                "Папка не существует. Выберите существующую папку или создайте её в проводнике.");
            return;
        }
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });

    connect(openDataButton, &QPushButton::clicked, this, []() {
        const QString path = appDataDirectory();
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
            QMessageBox::warning(0, "MyLauncher",
                "Не удалось открыть папку данных:\n" + path);
        }
    });

    connect(refreshReportButton, &QPushButton::clicked, this, [this]() {
        const SystemInfo info = collectSystemInfo();
        const QString path = saveSystemReport(info);
        if (path.isEmpty()) {
            QMessageBox::warning(this, "MyLauncher",
                "Не удалось записать system-info.txt. Проверьте права доступа к папке данных.");
            return;
        }
        statusLabel->setText("Отчёт системы обновлён");
        QMessageBox::information(this, "MyLauncher",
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

    statusLabel = new QLabel(
        "Alpha 0.1  |  Сбор информации о системе включён", content);
    statusLabel->setStyleSheet("color: rgba(255,255,255,175); padding: 6px;");
    contentLayout->addWidget(statusLabel);

    layout->addWidget(sidebar);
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

        root->setStyleSheet(
            QString("QWidget#root { background: qlineargradient(%1, stop:0 %2, stop:1 %3); }")
                .arg(geometry, first.name(), last.name()) +
            " QFrame#sidebar { background: rgba(8,18,32,175); border-radius: 12px; }"
            " QLabel { color: white; }"
            " QPushButton { background: rgba(255,255,255,35); color: white;"
            " border: 1px solid rgba(255,255,255,55); border-radius: 8px; padding: 10px 16px; }"
            " QPushButton:hover { background: rgba(255,255,255,55); }");

        QSettings settings("MyLauncher", "MyLauncher");
        settings.setValue("appearance/startColor", first.name(QColor::HexRgb));
        settings.setValue("appearance/endColor", last.name(QColor::HexRgb));
        settings.setValue("appearance/direction", direction);
    };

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
