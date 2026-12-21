#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QQueue>
#include <QString>
#include <QStringList>
#include <QJsonObject>

class JavaRuntimeInstaller : public QObject
{
    Q_OBJECT
public:
    explicit JavaRuntimeInstaller(QObject *parent = 0);
    void installForMinecraft(const QString &minecraftVersion,
                             const QString &minecraftDirectory);

    static QString componentForMinecraft(const QString &minecraftVersion);

signals:
    void progressChanged(const QString &message, int completed, int total);
    void installationFinished(bool success, const QString &javaExecutable,
                              const QString &message);

private:
    struct RuntimeFile {
        QString path;
        QString url;
        QString sha1;
        QString type;
        bool executable;
    };

    QNetworkAccessManager network;
    QQueue<RuntimeFile> queue;
    QString runtimeRoot;
    QString javaPath;
    QString component;
    QString platform;
    int totalFiles;
    int completedFiles;

    void requestRuntimeIndex();
    void requestComponentManifest(const QJsonObject &release);
    void downloadNext();
    void finish(bool success, const QString &message);
    bool writeVerifiedFile(const QString &path, const QByteArray &data,
                           const QString &sha1);
    QString safeRuntimePath(const QString &relativePath) const;
};
