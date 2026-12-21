#pragma once

#include <QObject>
#include <QString>

class MinecraftInstaller : public QObject
{
    Q_OBJECT
public:
    explicit MinecraftInstaller(QObject *parent = 0);
    bool installVersion(const QString &versionId, const QString &minecraftDirectory,
                        const QString &javaExecutable, QString *errorMessage = 0);

signals:
    void progressChanged(const QString &message, int current, int total);
};
