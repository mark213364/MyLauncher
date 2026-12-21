#pragma once

#include <QString>

struct SystemInfo {
    QString operatingSystem;
    QString osVersion;
    QString osArchitecture;
    QString processArchitecture;
    QString javaVersion;
    QString javaPath;
    QString memory;

    QString report() const;
};

SystemInfo collectSystemInfo();
QString appDataDirectory();
