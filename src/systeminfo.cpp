#include "systeminfo.h"

#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include <QSysInfo>
#include <QStringList>

#ifdef Q_OS_WIN
#  define NOMINMAX
#  include <windows.h>
#  include <winternl.h>
#endif

static QString processArchitecture()
{
#if defined(_M_X64) || defined(__x86_64__)
    return "x64";
#elif defined(_M_IX86) || defined(__i386__)
    return "x86";
#elif defined(_M_ARM64) || defined(__aarch64__)
    return "ARM64";
#elif defined(_M_ARM) || defined(__arm__)
    return "ARM";
#else
    return QSysInfo::currentCpuArchitecture();
#endif
}

#ifdef Q_OS_WIN
static QString windowsVersion()
{
    // RtlGetVersion reports the actual Windows version without manifest version-lie behavior.
    typedef LONG (WINAPI *RtlGetVersionPtr)(PRTL_OSVERSIONINFOW);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (ntdll) {
        RtlGetVersionPtr fn = reinterpret_cast<RtlGetVersionPtr>(
            GetProcAddress(ntdll, "RtlGetVersion"));
        if (fn) {
            RTL_OSVERSIONINFOW v;
            ZeroMemory(&v, sizeof(v));
            v.dwOSVersionInfoSize = sizeof(v);
            if (fn(&v) == 0) {
                return QString("%1.%2 build %3")
                    .arg(v.dwMajorVersion).arg(v.dwMinorVersion).arg(v.dwBuildNumber);
            }
        }
    }
    return QSysInfo::productVersion();
}
#endif

QString appDataDirectory()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (path.isEmpty())
        path = QCoreApplication::applicationDirPath() + "/MyLauncher-data";
    QDir().mkpath(path);
    return QDir::cleanPath(path);
}

SystemInfo collectSystemInfo()
{
    SystemInfo info;

#ifdef Q_OS_WIN
    info.operatingSystem = "Windows";
    info.osVersion = windowsVersion();

    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    switch (si.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_AMD64: info.osArchitecture = "x64"; break;
    case PROCESSOR_ARCHITECTURE_INTEL: info.osArchitecture = "x86"; break;
#ifdef PROCESSOR_ARCHITECTURE_ARM64
    case PROCESSOR_ARCHITECTURE_ARM64: info.osArchitecture = "ARM64"; break;
#endif
    default: info.osArchitecture = "Unknown"; break;
    }

    MEMORYSTATUSEX mem;
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        info.memory = QString("%1 MB total, %2 MB available")
            .arg(static_cast<qulonglong>(mem.ullTotalPhys / (1024 * 1024)))
            .arg(static_cast<qulonglong>(mem.ullAvailPhys / (1024 * 1024)));
    } else {
        info.memory = "Unavailable";
    }
#else
    info.operatingSystem = QSysInfo::productType();
    info.osVersion = QSysInfo::prettyProductName();
    info.osArchitecture = QSysInfo::currentCpuArchitecture();
    info.memory = "Not available in this build";
#endif

    info.processArchitecture = processArchitecture();

    QProcess java;
    java.start("java", QStringList() << "-version");
    if (java.waitForStarted(1500) && java.waitForFinished(3000)) {
        const QString output = QString::fromLocal8Bit(
            java.readAllStandardError() + java.readAllStandardOutput()).trimmed();
        info.javaVersion = output.isEmpty()
            ? "Detected; version output unavailable" : output.split('\n').value(0);
        info.javaPath = QStandardPaths::findExecutable("java");
    } else {
        java.kill();
        info.javaVersion = "Not found in PATH";
        info.javaPath.clear();
    }

    return info;
}

QString SystemInfo::report() const
{
    return QString(
        "MyLauncher system report\n"
        "========================\n"
        "OS: %1\n"
        "OS version: %2\n"
        "OS architecture: %3\n"
        "Launcher process architecture: %4\n"
        "Memory: %5\n"
        "Java: %6\n"
        "Java executable: %7\n"
    ).arg(operatingSystem, osVersion, osArchitecture, processArchitecture,
          memory, javaVersion, javaPath);
}
