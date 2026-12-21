#pragma once

#include <QObject>
#include <QByteArray>
#include <QList>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

struct MinecraftVersion {
    QString id;
    QString type;
    QString releaseTime;
    QUrl metadataUrl;
    QString sha1;
};

class MinecraftVersionManager : public QObject
{
    Q_OBJECT
public:
    explicit MinecraftVersionManager(QObject *parent = 0);

    QList<MinecraftVersion> versions() const;
    QString latestRelease() const;
    bool hasCachedManifest() const;

    void loadCache();
    void refresh();
    void fetchVersionMetadata(const QString &versionId);

signals:
    void updated();
    void refreshFinished(bool success, const QString &message);
    void metadataReady(const QString &versionId, bool success, const QString &message);

private:
    bool parseManifest(const QByteArray &data);
    QString manifestCachePath() const;
    QString metadataCachePath(const QString &versionId) const;

    QNetworkAccessManager *network;
    QList<MinecraftVersion> availableVersions;
    QString latestReleaseId;
    bool cacheAvailable;
};
