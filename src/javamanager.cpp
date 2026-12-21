#include "javamanager.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSet>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QStringList>

QString JavaRuntime::displayName() const
{
    return QString("Java %1 (%2, %3) — %4")
        .arg(majorVersion, architecture, vendor.isEmpty() ? "unknown vendor" : vendor,
             QFileInfo(executable).absolutePath());
}

static QString normalizedExecutable(const QString &path)
{
    QFileInfo info(path);
    if (info.isDir())
        return QDir(info.absoluteFilePath()).filePath("bin/java.exe");
    return info.absoluteFilePath();
}

bool JavaManager::inspect(const QString &path, JavaRuntime *runtime)
{
    if (!runtime)
        return false;

    const QString executable = normalizedExecutable(path);
    if (!QFileInfo(executable).isFile())
        return false;

    QProcess process;
    process.setProgram(executable);
    process.setArguments(QStringList() << "-XshowSettings:properties" << "-version");
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start();
    if (!process.waitForStarted(2000) || !process.waitForFinished(5000)) {
        process.kill();
        process.waitForFinished(500);
        return false;
    }

    const QString output = QString::fromLocal8Bit(process.readAll()).trimmed();
    if (output.isEmpty())
        return false;

    QRegularExpression versionPattern(
        "java\\.version\\s*=\\s*([^\\s]+)|version\\s+\\x22([^\\x22]+)\\x22",
        QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch versionMatch = versionPattern.match(output);
    QString version = versionMatch.hasMatch()
        ? (versionMatch.captured(1).isEmpty() ? versionMatch.captured(2) : versionMatch.captured(1))
        : QString();

    QRegularExpression majorPattern("(?:^1\\.)?([0-9]+)");
    QRegularExpressionMatch majorMatch = majorPattern.match(version);
    if (!majorMatch.hasMatch()) {
        QRegularExpression legacyPattern("1\\.([0-9]+)");
        QRegularExpressionMatch legacyMatch = legacyPattern.match(output);
        if (legacyMatch.hasMatch())
            version = "1." + legacyMatch.captured(1);
        majorMatch = majorPattern.match(version);
    }
    if (!majorMatch.hasMatch())
        return false;

    QString major = majorMatch.captured(1);
    if (version.startsWith("1."))
        major = version.section('.', 1, 1);

    QRegularExpression propertyPattern("java\\.([a-zA-Z0-9_.]+)\\s*=\\s*([^\\r\\n]+)");
    QString vendor;
    QString architecture;
    QRegularExpressionMatchIterator it = propertyPattern.globalMatch(output);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        const QString key = match.captured(1);
        const QString value = match.captured(2).trimmed();
        if (key == "vendor")
            vendor = value;
        else if (key == "vendor.version" && vendor.isEmpty())
            vendor = value;
        else if (key == "os.arch")
            architecture = value;
    }

    if (architecture.isEmpty()) {
        QRegularExpression archPattern("os\\.arch\\s*=\\s*([^\\s]+)");
        QRegularExpressionMatch archMatch = archPattern.match(output);
        if (archMatch.hasMatch())
            architecture = archMatch.captured(1);
    }

    runtime->executable = QDir::toNativeSeparators(executable);
    runtime->version = version;
    runtime->majorVersion = major;
    runtime->vendor = vendor;
    runtime->architecture = architecture.isEmpty() ? "unknown" : architecture;
    return true;
}

QList<JavaRuntime> JavaManager::discover()
{
    QStringList candidates;
    QSet<QString> seen;

    const QString pathValue = QProcessEnvironment::systemEnvironment().value("PATH");
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QStringList pathEntries = pathValue.split(QDir::listSeparator(), Qt::SkipEmptyParts);
#else
    const QStringList pathEntries = pathValue.split(QDir::listSeparator(), QString::SkipEmptyParts);
#endif
    for (int i = 0; i < pathEntries.size(); ++i)
        candidates << QDir(pathEntries.at(i)).filePath("java.exe");

    const QString javaHome = QProcessEnvironment::systemEnvironment().value("JAVA_HOME");
    if (!javaHome.isEmpty())
        candidates << QDir(javaHome).filePath("bin/java.exe");

    const QStringList roots = QStringList()
        << qEnvironmentVariable("ProgramFiles")
        << qEnvironmentVariable("ProgramFiles(x86)")
        << qEnvironmentVariable("ProgramW6432")
        << qEnvironmentVariable("LOCALAPPDATA") + "/Programs";
    for (int i = 0; i < roots.size(); ++i) {
        if (roots.at(i).isEmpty() || !QDir(roots.at(i)).exists())
            continue;
        QDir root(roots.at(i));
        const QStringList dirs = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (int j = 0; j < dirs.size(); ++j) {
            const QString child = root.filePath(dirs.at(j));
            candidates << QDir(child).filePath("bin/java.exe");
            candidates << QDir(child).filePath("jre/bin/java.exe");
            QDir nested(child);
            const QStringList nestedDirs = nested.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
            for (int k = 0; k < nestedDirs.size(); ++k)
                candidates << QDir(nested.filePath(nestedDirs.at(k))).filePath("bin/java.exe");
        }
    }

    QList<JavaRuntime> runtimes;
    for (int i = 0; i < candidates.size(); ++i) {
        const QString candidate = QDir::cleanPath(QFileInfo(candidates.at(i)).absoluteFilePath());
        const QString key = candidate.toLower();
        if (seen.contains(key))
            continue;
        seen.insert(key);

        JavaRuntime runtime;
        if (inspect(candidate, &runtime))
            runtimes.append(runtime);
    }
    return runtimes;
}

QString JavaManager::compatibilityMessage(const JavaRuntime &runtime,
                                          const QString &minecraftVersion,
                                          const QString &osVersion,
                                          const QString &osArchitecture)
{
    QRegularExpression mcPattern("^(?:release/)?([0-9]+)\\.([0-9]+)(?:\\.([0-9]+))?");
    const QRegularExpressionMatch match = mcPattern.match(minecraftVersion.trimmed());
    if (!match.hasMatch())
        return "Не удалось определить версию Minecraft — проверьте Java вручную.";

    const int major = match.captured(1).toInt();
    const int minor = match.captured(2).toInt();
    const int patch = match.captured(3).isEmpty() ? 0 : match.captured(3).toInt();
    int requiredJava = 8;
    if (major == 1 && minor == 17)
        requiredJava = 16;
    else if (major > 1 || (major == 1 && (minor > 20 || (minor == 20 && patch >= 5))))
        requiredJava = 21;
    else if (major == 1 && minor >= 18)
        requiredJava = 17;

    const int javaMajor = runtime.majorVersion.toInt();
    QStringList issues;
    if (javaMajor < requiredJava)
        issues << QString("Minecraft %1 требует Java %2 или новее (обнаружена Java %3).")
                      .arg(minecraftVersion).arg(requiredJava).arg(javaMajor);
    if (javaMajor > requiredJava && requiredJava == 8 && javaMajor >= 17)
        issues << "Для старых версий Minecraft предпочтительнее Java 8; новая Java может быть несовместима с модами.";
    const QString arch = runtime.architecture.toLower();
    const bool java64 = arch.contains("64") || arch == "aarch64";
    if (requiredJava >= 21 && (!java64 || osArchitecture.compare("x64", Qt::CaseInsensitive) != 0))
        issues << "Minecraft 1.20.5+ требует 64-битную Java и 64-битную ОС.";
    if (requiredJava >= 21 && osVersion.contains("6.1"))
        issues << "Windows 7 не поддерживается Java 21; эта версия Minecraft на данной ОС не запустится штатно.";
    if (issues.isEmpty())
        return "Java подходит по базовым требованиям версии Minecraft. Совместимость модов и драйверов проверяется отдельно.";
    return issues.join("\n");
}
