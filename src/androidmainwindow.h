#pragma once

#include <QMainWindow>

class QLabel;
class QComboBox;
class QLineEdit;
class QProgressBar;
class QStackedWidget;
class MinecraftVersionManager;
class MinecraftInstaller;

class AndroidMainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit AndroidMainWindow(QWidget *parent = 0);

private:
    void setStatus(const QString &message);
    void refreshVersions();

    QStackedWidget *pages;
    QComboBox *versionBox;
    QLineEdit *playerNameEdit;
    QLabel *statusLabel;
    QLabel *storagePathLabel;
    QProgressBar *progressBar;
    MinecraftVersionManager *versionManager;
    MinecraftInstaller *installer;
    QString minecraftDirectory;
};
