#include "javaruntimeinstaller.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QSysInfo>
#include <QUrl>

static const char *runtimeIndexUrl =
    "https://launchermeta.mojang.com/v1/products/java-runtime/2ec0cc96c44e5a76b9c8b7c39df7210883d12871/all.json";

JavaRuntimeInstaller::JavaRuntimeInstaller(QObject *parent)
    : QObject(parent), totalFiles(0), completedFiles(0)
{
}

QString JavaRuntimeInstaller::componentForMinecraft(const QString &version)
{
    const QStringList parts = version.split('.');
    if (parts.size() < 2)
        return QString();
    bool okMajor = false, okMinor = false;
    const int major = parts.at(0).toInt(&okMajor);
    const int minor = parts.at(1).toInt(&okMinor);
    int patch = 0;
    if (parts.size() > 2) {
        QString patchText = parts.at(2);
        int end = 0;
        while (end < patchText.size() && patchText.at(end).isDigit())
            ++end;
        patch = patchText.left(end).toInt();
    }
    if (!okMajor || !okMinor)
        return QString();
    // Minecraft 26.x moves to Java 25; 1.21+ and 1.20.5+ use Java 21.
    if (major >= 26)
        return "java-runtime-epsilon";
    if (major != 1)
        return QString();
    if (minor >= 21 || (minor == 20 && patch >= 5))
        return "java-runtime-delta";
    if (minor >= 18)
        return "java-runtime-gamma";
    if (minor == 17)
        return "java-runtime-alpha";
    return "jre-legacy";
}

void JavaRuntimeInstaller::installForMinecraft(const QString &minecraftVersion,
                                               const QString &minecraftDirectory)
{
    if (!queue.isEmpty()) {
        emit installationFinished(false, QString(), "Установка Java уже выполняется.");
        return;
    }
    component = componentForMinecraft(minecraftVersion);
    if (component.isEmpty()) {
        emit installationFinished(false, QString(), "Не удалось определить Java Runtime для этой версии Minecraft.");
        return;
    }
    if (QSysInfo::productType().toLower() != "windows") {
        emit installationFinished(false, QString(), "Пока автоматическая установка Java реализована только для Windows.");
        return;
    }
    const QString nativeArch = QSysInfo::currentCpuArchitecture().toLower();
    const bool native64 = nativeArch.contains("64") || nativeArch.contains("aarch64");
    platform = native64 ? "windows-x64" : "windows-x86";
    runtimeRoot = QDir(minecraftDirectory).filePath(
        QString("runtime/%1/%2").arg(component, platform));
    javaPath = QDir(runtimeRoot).filePath("bin/java.exe");
    totalFiles = completedFiles = 0;
    emit progressChanged("Получение списка Java Runtime от Mojang…", 0, 0);
    requestRuntimeIndex();
}

void JavaRuntimeInstaller::requestRuntimeIndex()
{
    QNetworkRequest request(QUrl(QString::fromLatin1(runtimeIndexUrl)));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray data = reply->readAll();
        const QString error = reply->errorString();
        const bool ok = reply->error() == QNetworkReply::NoError;
        reply->deleteLater();
        if (!ok) {
            finish(false, "Не удалось получить индекс Java Runtime: " + error);
            return;
        }
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            finish(false, "Индекс Java Runtime от Mojang имеет неверный формат.");
            return;
        }
        const QJsonObject platformRuntimes = document.object().value(platform).toObject();
        const QJsonArray releases = platformRuntimes.value(component).toArray();
        if (releases.isEmpty()) {
            finish(false, "Mojang не предоставляет компонент " + component +
                          " для платформы " + platform + ".");
            return;
        }
        requestComponentManifest(releases.first().toObject());
    });
}

void JavaRuntimeInstaller::requestComponentManifest(const QJsonObject &release)
{
    const QJsonObject manifest = release.value("manifest").toObject();
    const QUrl url(manifest.value("url").toString());
    if (url.scheme() != "https" || url.host() != "launchermeta.mojang.com" &&
        url.host() != "piston-meta.mojang.com") {
        finish(false, "Индекс содержит недопустимый адрес манифеста Java.");
        return;
    }
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, manifest]() {
        const QByteArray data = reply->readAll();
        const QString error = reply->errorString();
        const bool ok = reply->error() == QNetworkReply::NoError;
        reply->deleteLater();
        if (!ok) {
            finish(false, "Не удалось получить манифест Java: " + error);
            return;
        }
        const QString expected = manifest.value("sha1").toString().toLower();
        const QString actual = QString::fromLatin1(
            QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex());
        if (!expected.isEmpty() && actual != expected) {
            finish(false, "Контрольная сумма манифеста Java не совпала.");
            return;
        }
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            finish(false, "Манифест Java имеет неверный формат.");
            return;
        }
        const QJsonObject files = document.object().value("files").toObject();
        for (QJsonObject::const_iterator it = files.constBegin(); it != files.constEnd(); ++it) {
            const QJsonObject entry = it.value().toObject();
            const QString type = entry.value("type").toString();
            const QString path = it.key();
            if (type == "directory") {
                const QString destination = safeRuntimePath(path);
                if (destination.isEmpty() || !QDir().mkpath(destination)) {
                    finish(false, "Не удалось создать каталог Java: " + path);
                    return;
                }
            } else if (type == "file") {
                const QJsonObject downloads = entry.value("downloads").toObject();
                const QJsonObject download = downloads.value("raw").toObject();
                const QString url = download.value("url").toString();
                if (url.isEmpty()) {
                    finish(false, "В манифесте Java отсутствует ссылка для файла " + path);
                    return;
                }
                RuntimeFile file;
                file.path = path;
                file.url = url;
                file.sha1 = download.value("sha1").toString().toLower();
                file.type = type;
                file.executable = entry.value("executable").toBool();
                queue.enqueue(file);
            }
            // Windows runtime manifests may contain symbolic links; they are not required
            // for resolving java.exe and are deliberately not created without elevation.
        }
        totalFiles = queue.size();
        if (totalFiles == 0) {
            finish(false, "Манифест Java не содержит файлов для установки.");
            return;
        }
        QDir().mkpath(runtimeRoot);
        downloadNext();
    });
}

QString JavaRuntimeInstaller::safeRuntimePath(const QString &relativePath) const
{
    if (relativePath.isEmpty() || QDir::isAbsolutePath(relativePath) ||
        relativePath.contains("..") || relativePath.contains(':'))
        return QString();
    const QString clean = QDir::cleanPath(relativePath);
    if (clean == "." || clean.startsWith("../"))
        return QString();
    return QDir(runtimeRoot).filePath(clean);
}

bool JavaRuntimeInstaller::writeVerifiedFile(const QString &path,
                                             const QByteArray &data,
                                             const QString &sha1)
{
    if (!sha1.isEmpty()) {
        const QString actual = QString::fromLatin1(
            QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex());
        if (actual != sha1)
            return false;
    }
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath()))
        return false;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
        return false;
    return file.commit();
}

void JavaRuntimeInstaller::downloadNext()
{
    if (queue.isEmpty()) {
        if (!QFileInfo(javaPath).isFile()) {
            finish(false, "Файлы Java скачаны, но bin/java.exe не найден. Возможно, платформа не поддерживается.");
            return;
        }
        finish(true, "Java Runtime " + component + " установлена и проверена.");
        return;
    }
    const RuntimeFile file = queue.dequeue();
    const QString destination = safeRuntimePath(file.path);
    const QUrl url(file.url);
    if (destination.isEmpty() || url.scheme() != "https" ||
        (url.host() != "piston-data.mojang.com" &&
         url.host() != "launchermeta.mojang.com" &&
         url.host() != "piston-meta.mojang.com")) {
        finish(false, "Манифест Java содержит недопустимый путь или адрес загрузки.");
        return;
    }
    if (QFileInfo(destination).isFile() && !file.sha1.isEmpty()) {
        QFile existing(destination);
        if (existing.open(QIODevice::ReadOnly)) {
            const QString hash = QString::fromLatin1(
                QCryptographicHash::hash(existing.readAll(), QCryptographicHash::Sha1).toHex());
            existing.close();
            if (hash == file.sha1) {
                ++completedFiles;
                emit progressChanged("Проверено: " + file.path, completedFiles, totalFiles);
                downloadNext();
                return;
            }
        }
    }
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, destination]() {
        const QByteArray data = reply->readAll();
        const QString error = reply->errorString();
        const bool ok = reply->error() == QNetworkReply::NoError;
        reply->deleteLater();
        if (!ok) {
            finish(false, "Ошибка загрузки Java " + file.path + ": " + error);
            return;
        }
        if (!writeVerifiedFile(destination, data, file.sha1)) {
            finish(false, "Не удалось сохранить файл Java или SHA-1 не совпал: " + file.path);
            return;
        }
        ++completedFiles;
        emit progressChanged("Загружено: " + file.path, completedFiles, totalFiles);
        downloadNext();
    });
}

void JavaRuntimeInstaller::finish(bool success, const QString &message)
{
    queue.clear();
    emit installationFinished(success, success ? javaPath : QString(), message);
}
