#include "minecraftinstaller.h"
#include "systeminfo.h"

#include <QCryptographicHash>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUrl>

MinecraftInstaller::MinecraftInstaller(QObject *parent) : QObject(parent) {}

static QString cleanRelative(const QString &value)
{
    const QString path = QDir::cleanPath(value);
    if (path.isEmpty() || path == "." || path.startsWith("..") ||
        QDir::isAbsolutePath(path) || path.contains(':')) return QString();
    return path;
}

static bool windowsLibrary(const QJsonObject &library)
{
    const QJsonArray rules = library.value("rules").toArray();
    if (rules.isEmpty()) return true;
    bool allow = false;
    for (int i = 0; i < rules.size(); ++i) {
        const QJsonObject rule = rules.at(i).toObject();
        const QString os = rule.value("os").toObject().value("name").toString();
        if (!os.isEmpty() && os != "windows") continue;
        if (rule.value("action").toString() == "allow") allow = true;
        if (rule.value("action").toString() == "disallow") allow = false;
    }
    return allow;
}

bool MinecraftInstaller::installVersion(const QString &versionId,
    const QString &minecraftDirectory, const QString &javaExecutable, QString *errorMessage)
{
#ifndef Q_OS_WIN
    Q_UNUSED(versionId); Q_UNUSED(minecraftDirectory); Q_UNUSED(javaExecutable);
    if (errorMessage) *errorMessage = "Установка игровых файлов пока доступна только в Windows-сборке.";
    return false;
#else
    Q_UNUSED(javaExecutable);
    if (!QRegularExpression("^[A-Za-z0-9._-]+$").match(versionId).hasMatch()) {
        if (errorMessage) *errorMessage = "Некорректный идентификатор версии.";
        return false;
    }
    const QString metadataPath = QDir(appDataDirectory()).filePath(
        "minecraft-metadata/" + versionId + ".json");
    QFile metadata(metadataPath);
    if (!metadata.open(QIODevice::ReadOnly)) {
        if (errorMessage) *errorMessage = "Сначала получите метаданные версии в разделе «Версии Minecraft».";
        return false;
    }
    const QByteArray metadataBytes = metadata.readAll();
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(metadataBytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorMessage) *errorMessage = "Кеш метаданных повреждён.";
        return false;
    }
    const QJsonObject root = doc.object();
    const QString versionDir = QDir(minecraftDirectory).filePath("versions/" + versionId);
    const QString librariesDir = QDir(minecraftDirectory).filePath("libraries");
    if (!QDir().mkpath(versionDir) || !QDir().mkpath(librariesDir)) {
        if (errorMessage) *errorMessage = "Не удалось создать папки Minecraft.";
        return false;
    }

    QNetworkAccessManager manager;
    int current = 0;
    const auto getFile = [&](const QUrl &url, const QString &target, const QString &sha1) -> bool {
        if (!url.isValid() || url.scheme() != "https") {
            if (errorMessage) *errorMessage = "Отклонён небезопасный URL загрузки.";
            return false;
        }
        QFile cached(target);
        if (!sha1.isEmpty() && cached.open(QIODevice::ReadOnly)) {
            const QByteArray actual = QCryptographicHash::hash(cached.readAll(),
                QCryptographicHash::Sha1).toHex();
            cached.close();
            if (actual.compare(sha1.toLatin1(), Qt::CaseInsensitive) == 0) {
                ++current;
                emit progressChanged("Проверен " + QFileInfo(target).fileName(), current, 0);
                return true;
            }
        }
        QNetworkRequest request(url);
        request.setRawHeader("User-Agent", "MyLauncher/0.1");
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                             QNetworkRequest::NoLessSafeRedirectPolicy);
        QNetworkReply *reply = manager.get(request);
        QEventLoop loop;
        connect(reply, SIGNAL(finished()), &loop, SLOT(quit()));
        loop.exec();
        const QByteArray bytes = reply->readAll();
        const QString networkError = reply->errorString();
        const QNetworkReply::NetworkError code = reply->error();
        reply->deleteLater();
        if (code != QNetworkReply::NoError || bytes.isEmpty()) {
            if (errorMessage) *errorMessage = "Ошибка загрузки " + url.toString() + ": " + networkError;
            return false;
        }
        if (!sha1.isEmpty()) {
            const QByteArray actual = QCryptographicHash::hash(bytes,
                QCryptographicHash::Sha1).toHex();
            if (actual.compare(sha1.toLatin1(), Qt::CaseInsensitive) != 0) {
                if (errorMessage) *errorMessage = "Контрольная сумма SHA-1 не совпала: " + target;
                return false;
            }
        }
        QDir().mkpath(QFileInfo(target).absolutePath());
        QSaveFile output(target);
        if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() ||
            !output.commit()) {
            if (errorMessage) *errorMessage = "Не удалось сохранить файл: " + target;
            return false;
        }
        ++current;
        emit progressChanged("Загружен " + QFileInfo(target).fileName(), current, 0);
        return true;
    };

    const QJsonObject client = root.value("downloads").toObject().value("client").toObject();
    const QString clientJar = QDir(versionDir).filePath(versionId + ".jar");
    if (!getFile(QUrl(client.value("url").toString()), clientJar, client.value("sha1").toString()))
        return false;

    const QJsonArray libraries = root.value("libraries").toArray();
    for (int i = 0; i < libraries.size(); ++i) {
        const QJsonObject library = libraries.at(i).toObject();
        if (!windowsLibrary(library)) continue;
        const QJsonObject artifact = library.value("downloads").toObject()
            .value("artifact").toObject();
        const QString relative = cleanRelative(artifact.value("path").toString());
        if (relative.isEmpty()) continue;
        const QString target = QDir(librariesDir).filePath(relative);
        if (!getFile(QUrl(artifact.value("url").toString()), target,
                     artifact.value("sha1").toString())) return false;
    }

    const QJsonObject assetIndex = root.value("assetIndex").toObject();
    const QString assetIndexId = assetIndex.value("id").toString();
    if (!assetIndexId.isEmpty()) {
        const QString indexPath = QDir(minecraftDirectory).filePath(
            "assets/indexes/" + assetIndexId + ".json");
        if (!getFile(QUrl(assetIndex.value("url").toString()), indexPath,
                     assetIndex.value("sha1").toString())) return false;
        QFile indexFile(indexPath);
        if (!indexFile.open(QIODevice::ReadOnly)) {
            if (errorMessage) *errorMessage = "Не удалось открыть индекс ресурсов.";
            return false;
        }
        const QJsonDocument indexDoc = QJsonDocument::fromJson(indexFile.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !indexDoc.isObject()) {
            if (errorMessage) *errorMessage = "Индекс ресурсов повреждён.";
            return false;
        }
        const QJsonObject objects = indexDoc.object().value("objects").toObject();
        int n = 0;
        for (QJsonObject::const_iterator it = objects.constBegin(); it != objects.constEnd(); ++it) {
            const QString hash = it.value().toObject().value("hash").toString();
            if (!QRegularExpression("^[a-fA-F0-9]{40}$").match(hash).hasMatch()) {
                if (errorMessage) *errorMessage = "Некорректный SHA-1 ресурса.";
                return false;
            }
            const QString target = QDir(minecraftDirectory).filePath(
                "assets/objects/" + hash.left(2) + "/" + hash);
            const QUrl url("https://resources.download.minecraft.net/" +
                           hash.left(2) + "/" + hash);
            if (!getFile(url, target, hash)) return false;
            ++n;
        }
    }

    // Persist the validated manifest used by the launcher.
    QSaveFile versionJson(QDir(versionDir).filePath(versionId + ".json"));
    if (!versionJson.open(QIODevice::WriteOnly) ||
        versionJson.write(metadataBytes) != metadataBytes.size() || !versionJson.commit()) {
        if (errorMessage) *errorMessage = "Не удалось сохранить JSON версии.";
        return false;
    }

    emit progressChanged("Основные файлы версии " + versionId + " загружены.", current, current);
    return true;
#endif
}
