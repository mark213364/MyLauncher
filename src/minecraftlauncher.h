#pragma once

#include <QObject>
#include <QString>

class MinecraftLauncher : public QObject
{
    Q_OBJECT
public:
    explicit MinecraftLauncher(QObject *parent = 0);
    bool launchOffline(const QString &versionId, const QString &playerName,
                       const QString &minecraftDirectory, const QString &javaExecutable,
                       QString *errorMessage = 0,
                       const QString &serverAddress = QString());
signals:
    void launchStarted(const QString &versionId, const QString &playerName);
};
