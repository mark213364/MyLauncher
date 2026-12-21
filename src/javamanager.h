#pragma once

#include <QString>
#include <QStringList>
#include <QList>

struct JavaRuntime {
    QString executable;
    QString version;
    QString vendor;
    QString architecture;
    QString majorVersion;

    QString displayName() const;
};

class JavaManager
{
public:
    static QList<JavaRuntime> discover();
    static bool inspect(const QString &executable, JavaRuntime *runtime);
    static QString compatibilityMessage(const JavaRuntime &runtime,
                                        const QString &minecraftVersion,
                                        const QString &osVersion,
                                        const QString &osArchitecture);
};
