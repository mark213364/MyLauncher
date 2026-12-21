#include "minecraftversionmanager.h"
#include "systeminfo.h"

#include <QDir>
#include <QCryptographicHash>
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
#include <QSslSocket>

static const char *ManifestUrl =
    "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json";

MinecraftVersionManager::MinecraftVersionManager(QObject *parent)
    : QObject(parent), network(new QNetworkAccessManager(this)), cacheAvailable(false)
{
}

QList<MinecraftVersion> MinecraftVersionManager::versions() const
{
    return availableVersions;
}

QString MinecraftVersionManager::latestRelease() const
{
    return latestReleaseId;
}

bool MinecraftVersionManager::hasCachedManifest() const
{
    return cacheAvailable;
}

QString MinecraftVersionManager::manifestCachePath() const
{
    return QDir(appDataDirectory()).filePath("minecraft-version-manifest-v2.json");
}

QString MinecraftVersionManager::metadataCachePath(const QString &versionId) const
{
    return QDir(appDataDirectory()).filePath(
        "minecraft-metadata/" + versionId + ".json");
}

bool MinecraftVersionManager::parseManifest(const QByteArray &data)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return false;

    const QJsonObject root = document.object();
    const QJsonObject latest = root.value("latest").toObject();
    const QJsonArray entries = root.value("versions").toArray();
    if (entries.isEmpty())
        return false;

    QList<MinecraftVersion> parsed;
    for (int i = 0; i < entries.size(); ++i) {
        const QJsonObject item = entries.at(i).toObject();
        MinecraftVersion version;
        version.id = item.value("id").toString();
        version.type = item.value("type").toString();
        version.releaseTime = item.value("releaseTime").toString();
        version.metadataUrl = QUrl(item.value("url").toString());
        version.sha1 = item.value("sha1").toString();

        const QString host = version.metadataUrl.host().toLower();
        if (version.id.isEmpty() || !version.metadataUrl.isValid() ||
            version.metadataUrl.scheme() != "https" ||
            (host != "piston-meta.mojang.com" && host != "launchermeta.mojang.com"))
            continue;
        parsed.append(version);
    }

    if (parsed.isEmpty())
        return false;

    availableVersions = parsed;
    latestReleaseId = latest.value("release").toString();
    return true;
}

void MinecraftVersionManager::loadCache()
{
    QFile file(manifestCachePath());
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QByteArray data = file.readAll();
    if (parseManifest(data)) {
        cacheAvailable = true;
        emit updated();
    }
}

void MinecraftVersionManager::refresh()
{
    if (!QSslSocket::supportsSsl()) {
        emit refreshFinished(false,
            QString("TLS не инициализирован: Qt не загрузил OpenSSL. "
                    "Сборка Qt: %1; доступная библиотека: %2. "
                    "Проверьте, что DLL OpenSSL 1.1 совпадают с разрядностью лаунчера и лежат рядом с EXE.")
                .arg(QSslSocket::sslLibraryBuildVersionString(),
                     QSslSocket::sslLibraryVersionString()));
        return;
    }
    QNetworkRequest request = QNetworkRequest(QUrl(QString::fromLatin1(ManifestUrl)));
    request.setRawHeader("User-Agent", "MyLauncher/0.1 (Minecraft version catalog)");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *reply = network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray data = reply->readAll();
        const QNetworkReply::NetworkError networkError = reply->error();
        const QString errorText = reply->errorString();
        reply->deleteLater();

        if (networkError != QNetworkReply::NoError) {
            emit refreshFinished(false, "Не удалось обновить каталог: " + errorText);
            return;
        }
        if (data.size() > 32 * 1024 * 1024) {
            emit refreshFinished(false, "Манифест превышает допустимый размер 32 МБ.");
            return;
        }
        if (!parseManifest(data)) {
            emit refreshFinished(false, "Манифест Mojang повреждён или имеет неизвестный формат.");
            return;
        }

        QSaveFile cache(manifestCachePath());
        if (!cache.open(QIODevice::WriteOnly) || cache.write(data) != data.size() ||
            !cache.commit()) {
            emit refreshFinished(false, "Каталог получен, но не удалось сохранить офлайн-кеш.");
            emit updated();
            return;
        }

        cacheAvailable = true;
        emit updated();
        emit refreshFinished(true, QString("Каталог обновлён. Последний релиз: %1")
                             .arg(latestReleaseId));
    });
}

void MinecraftVersionManager::fetchVersionMetadata(const QString &versionId)
{
    if (!QSslSocket::supportsSsl()) {
        emit metadataReady(versionId, false,
            QString("TLS не инициализирован: Qt не загрузил OpenSSL. "
                    "Сборка Qt: %1; доступная библиотека: %2.")
                .arg(QSslSocket::sslLibraryBuildVersionString(),
                     QSslSocket::sslLibraryVersionString()));
        return;
    }
    const QRegularExpression safeId("^[A-Za-z0-9._-]+$");
    if (!safeId.match(versionId).hasMatch()) {
        emit metadataReady(versionId, false, "Некорректный идентификатор версии.");
        return;
    }

    for (int i = 0; i < availableVersions.size(); ++i) {
        const MinecraftVersion version = availableVersions.at(i);
        if (version.id != versionId)
            continue;

        QFile cached(metadataCachePath(versionId));
        if (cached.open(QIODevice::ReadOnly)) {
            const QByteArray bytes = cached.readAll();
            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
            const QByteArray actualHash = QCryptographicHash::hash(
                bytes, QCryptographicHash::Sha1).toHex();
            const bool hashMatches = version.sha1.isEmpty() ||
                actualHash.compare(version.sha1.toLatin1(), Qt::CaseInsensitive) == 0;
            if (parseError.error == QJsonParseError::NoError && doc.isObject() && hashMatches) {
                emit metadataReady(versionId, true,
                    "Проверенные метаданные версии взяты из кеша (" +
                    QString::number(bytes.size()) + " байт).");
                return;
            }
        }

        QNetworkRequest request(version.metadataUrl);
        request.setRawHeader("User-Agent", "MyLauncher/0.1 (Minecraft version metadata)");
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
        QNetworkReply *reply = network->get(request);
        const QString expectedSha1 = version.sha1;
        connect(reply, &QNetworkReply::finished, this, [this, reply, versionId, expectedSha1]() {
            const QByteArray bytes = reply->readAll();
            const QNetworkReply::NetworkError networkError = reply->error();
            const QString errorText = reply->errorString();
            reply->deleteLater();

            if (networkError != QNetworkReply::NoError) {
                emit metadataReady(versionId, false, "Ошибка загрузки метаданных: " + errorText);
                return;
            }

            if (bytes.size() > 32 * 1024 * 1024) {
                emit metadataReady(versionId, false, "Метаданные превышают допустимый размер 32 МБ.");
                return;
            }
            const QByteArray actualHash = QCryptographicHash::hash(
                bytes, QCryptographicHash::Sha1).toHex();
            if (!expectedSha1.isEmpty() &&
                actualHash.compare(expectedSha1.toLatin1(), Qt::CaseInsensitive) != 0) {
                emit metadataReady(versionId, false, "SHA-1 метаданных не совпадает с манифестом Mojang.");
                return;
            }

            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
            if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
                emit metadataReady(versionId, false, "Получен некорректный JSON метаданных.");
                return;
            }

            QDir().mkpath(QFileInfo(metadataCachePath(versionId)).absolutePath());
            QSaveFile cache(metadataCachePath(versionId));
            if (!cache.open(QIODevice::WriteOnly) || cache.write(bytes) != bytes.size() ||
                !cache.commit()) {
                emit metadataReady(versionId, false, "Не удалось сохранить метаданные версии.");
                return;
            }
            emit metadataReady(versionId, true,
                QString("Метаданные %1 сохранены (%2 байт).")
                    .arg(versionId).arg(bytes.size()));
        });
        return;
    }

    emit metadataReady(versionId, false,
        "Эта версия отсутствует в текущем манифесте. Обновите каталог.");
}
