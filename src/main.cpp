#include "mainwindow.h"

#include <QApplication>
#include <QCoreApplication>\n#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);\n    app.setWindowIcon(QIcon(":/branding/icon.svg"));
    QCoreApplication::setOrganizationName("MyLauncher");
    QCoreApplication::setApplicationName("MyLauncher");

    MainWindow window;
    window.show();

    return app.exec();
}
