#include "minecraftlauncher.h"
#include "minecraftinstaller.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QProcess>
#include <QRegularExpression>
#include <QUuid>

static QString replaceTokens(QString value, const QMap<QString, QString> &tokens)
{
    for (QMap<QString, QString>::const_iterator it = tokens.constBegin();
         it != tokens.constEnd(); ++it)
        value.replace("${" + it.key() + "}", it.value());
    return value;
}

static QStringList argumentArray(const QJsonValue &value,
                                 const QMap<QString, QString> &tokens)
{
    QStringList result;
    if (value.isString()) {
        result << replaceTokens(value.toString(), tokens);
    } else if (value.isArray()) {
        const QJsonArray array = value.toArray();
        for (int i = 0; i < array.size(); ++i) {
            if (array.at(i).isString())
                result << replaceTokens(array.at(i).toString(), tokens);
            else if (array.at(i).isObject()) {
                const QJsonObject rule = array.at(i).toObject();
                const QJsonArray rules = rule.value("rules").toArray();
                bool allowed = rules.isEmpty();
                for (int j = 0; j < rules.size(); ++j) {
                    const QJsonObject item = rules.at(j).toObject();
                    if (item.value("action").toString() == "allow" &&
                        (item.value("os").toObject().value("name").toString().isEmpty() ||
                         item.value("os").toObject().value("name").toString() == "windows"))
                        allowed = true;
                    if (item.value("action").toString() == "disallow" &&
                        item.value("os").toObject().value("name").toString() == "windows")
                        allowed = false;
                }
                if (allowed)
                    result.append(argumentArray(rule.value("value"), tokens));
            }
        }
    }
    return result;
}

MinecraftLauncher::MinecraftLauncher(QObject *parent) : QObject(parent)
{
}

bool MinecraftLauncher::launchOffline(const QString &versionId, const QString &playerName,
                                      const QString &minecraftDirectory,
                                      const QString &javaExecutable, QString *errorMessage,
                                      const QString &serverAddress)
{
    const QRegularExpression safeId("^[A-Za-z0-9._-]+$");
    const QRegularExpression safeName("^[A-Za-z0-9_]{3,16}$");
    if (!safeId.match(versionId).hasMatch()) {
        if (errorMessage) *errorMessage = "Некорректный идентификатор версии Minecraft.";
        return false;
    }
    if (!safeName.match(playerName).hasMatch()) {
        if (errorMessage) *errorMessage = "Ник офлайн-аккаунта должен содержать 3–16 латинских букв, цифр или подчёркиваний.";
        return false;
    }
    if (javaExecutable.isEmpty() || !QFileInfo(javaExecutable).isFile()) {
        if (errorMessage) *errorMessage = "Не найдена Java. Укажите java.exe в настройках.";
        return false;
    }

    const QString versionDirectory = QDir(minecraftDirectory).filePath("versions/" + versionId);
    const QString jsonPath = QDir(versionDirectory).filePath(versionId + ".json");
    const QString jarPath = QDir(versionDirectory).filePath(versionId + ".jar");
    if (!QFileInfo(jsonPath).isFile() || !QFileInfo(jarPath).isFile()) {
        MinecraftInstaller installer;
        QString installError;
        if (!installer.installVersion(versionId, minecraftDirectory, javaExecutable, &installError)) {
            if (errorMessage) *errorMessage = installError;
            return false;
        }
    }

    QFile jsonFile(jsonPath);
    if (!jsonFile.open(QIODevice::ReadOnly)) {
        if (errorMessage) *errorMessage = "Нет метаданных версии. Сначала установите Minecraft " + versionId + ".";
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(jsonFile.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (errorMessage) *errorMessage = "Файл метаданных Minecraft повреждён.";
        return false;
    }
    const QJsonObject root = document.object();
    const QString mainClass = root.value("mainClass").toString();
    if (mainClass.isEmpty() || !QFileInfo(jarPath).isFile()) {
        if (errorMessage) *errorMessage = "Не хватает главного класса или client.jar. Эта версия ещё не установлена полностью.";
        return false;
    }

    QStringList classPath;
    classPath << jarPath;
    const QJsonArray libraries = root.value("libraries").toArray();
    const QString librariesDirectory = QDir(minecraftDirectory).filePath("libraries");
    for (int i = 0; i < libraries.size(); ++i) {
        const QJsonObject library = libraries.at(i).toObject();
        const QJsonObject downloads = library.value("downloads").toObject();
        const QJsonObject artifact = downloads.value("artifact").toObject();
        const QString relativePath = artifact.value("path").toString();
        if (relativePath.isEmpty())
            continue;
        const QString path = QDir(librariesDirectory).filePath(relativePath);
        if (!QFileInfo(path).isFile()) {
            if (errorMessage) *errorMessage = "Не найдена библиотека Minecraft: " + relativePath +
                ". Версия ещё не установлена полностью.";
            return false;
        }
        classPath << path;
    }

#ifdef Q_OS_WIN
    const QString separator = ";";
#else
    const QString separator = ":";
#endif
    const QString uuid = QUuid::createUuid().toString().remove('{').remove('}').remove('-');
    const QString assetsDirectory = QDir(minecraftDirectory).filePath("assets");
    const QString nativesDirectory = QDir(versionDirectory).filePath("natives");
    QDir().mkpath(nativesDirectory);
    bool needsNatives = false;
    for (int i = 0; i < libraries.size(); ++i) {
        const QJsonObject library = libraries.at(i).toObject();
        if (library.value("natives").toObject().contains("windows")) {
            needsNatives = true;
            break;
        }
    }
    if (needsNatives && QDir(nativesDirectory).entryList(QStringList() << "*.dll",
            QDir::Files | QDir::NoDotAndDotDot).isEmpty()) {
        MinecraftInstaller installer;
        QString nativeError;
        if (!installer.installVersion(versionId, minecraftDirectory, javaExecutable, &nativeError)) {
            if (errorMessage) *errorMessage = "Не удалось подготовить нативные библиотеки: " + nativeError;
            return false;
        }
        if (QDir(nativesDirectory).entryList(QStringList() << "*.dll",
                QDir::Files | QDir::NoDotAndDotDot).isEmpty()) {
            if (errorMessage) *errorMessage = "Установщик не извлёк нативные DLL для этой версии.";
            return false;
        }
    }

    QMap<QString, QString> tokens;
    tokens.insert("auth_player_name", playerName);
    tokens.insert("version_name", versionId);
    tokens.insert("game_directory", minecraftDirectory);
    tokens.insert("assets_root", assetsDirectory);
    tokens.insert("assets_index_name", root.value("assets").toString());
    tokens.insert("auth_uuid", uuid);
    tokens.insert("auth_access_token", "0");
    tokens.insert("user_type", "legacy");
    tokens.insert("version_type", root.value("type").toString("release"));
    tokens.insert("natives_directory", nativesDirectory);
    tokens.insert("launcher_name", "MyLauncher");
    tokens.insert("launcher_version", "0.1.0");
    tokens.insert("classpath", classPath.join(separator));
    tokens.insert("classpath_separator", separator);
    tokens.insert("library_directory", librariesDirectory);
    tokens.insert("clientid", "");
    tokens.insert("auth_xuid", "");

    QStringList arguments;
    const QJsonObject argObject = root.value("arguments").toObject();
    const QJsonArray jvmArguments = argObject.value("jvm").toArray();
    if (!jvmArguments.isEmpty()) {
        arguments.append(argumentArray(argObject.value("jvm"), tokens));
    } else {
        arguments << "-Djava.library.path=" + nativesDirectory
                  << "-cp" << classPath.join(separator);
    }

    arguments << mainClass;
    arguments.append(argumentArray(argObject.value("game"), tokens));
    if (argObject.value("game").isUndefined()) {
        const QString legacy = root.value("minecraftArguments").toString();
        const QStringList parts = legacy.split(QRegularExpression("\\s+"), QString::SkipEmptyParts);
        for (int i = 0; i < parts.size(); ++i)
            arguments << replaceTokens(parts.at(i), tokens);
    }
    if (!serverAddress.trimmed().isEmpty()) {
        const QString host = serverAddress.section(':', 0, 0).trimmed();
        const QString portText = serverAddress.contains(':') ? serverAddress.section(':', 1, 1).trimmed() : QString("25565");
        bool portOk = false;
        const int port = portText.toInt(&portOk);
        if (!QRegularExpression("^[A-Za-z0-9.-]+$").match(host).hasMatch() || !portOk || port < 1 || port > 65535) {
            if (errorMessage) *errorMessage = "Некорректный адрес сервера для быстрого подключения.";
            return false;
        }
        arguments << "--server" << host << "--port" << QString::number(port);
    }

    QProcess process;
    process.setProgram(javaExecutable);
    process.setArguments(arguments);
    process.setWorkingDirectory(minecraftDirectory);
    if (!process.startDetached()) {
        if (errorMessage) *errorMessage = "Windows не смог запустить Java. Проверьте путь к java.exe и совместимость версии.";
        return false;
    }
    emit launchStarted(versionId, playerName);
    return true;
}
