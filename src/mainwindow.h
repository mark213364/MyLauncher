#pragma once

#include <QMainWindow>

class QLabel;
class QStackedWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = 0);

private:
    QStackedWidget *pages;
    QLabel *statusLabel;

    QWidget *makePage(const QString &title, const QString &description);
};
