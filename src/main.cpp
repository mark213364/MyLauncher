#ifdef Q_OS_ANDROID
#include "androidmainwindow.h"
#else
#include "mainwindow.h"
#endif

#include <QApplication>
#include <QCoreApplication>
#include <QIcon>
#include <QColor>
#include <QPolygon>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QPixmap iconPixmap(256, 256);
    iconPixmap.fill(Qt::transparent);
    QPainter painter(&iconPixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QLinearGradient background(20, 20, 236, 236);
    background.setColorAt(0.0, QColor("#07152d"));
    background.setColorAt(1.0, QColor("#170b36"));
    painter.setBrush(background);
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(QRectF(8, 8, 240, 240), 54, 54);
    QLinearGradient edge(42, 34, 214, 208);
    edge.setColorAt(0.0, QColor("#45f1ff"));
    edge.setColorAt(0.55, QColor("#398dff"));
    edge.setColorAt(1.0, QColor("#b35cff"));
    QPen outline(edge, 15, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(outline);
    painter.setBrush(Qt::NoBrush);
    QPainterPath portal;
    portal.moveTo(128, 30); portal.lineTo(207, 75); portal.lineTo(207, 166);
    portal.lineTo(128, 213); portal.lineTo(49, 166); portal.lineTo(49, 75);
    portal.closeSubpath();
    painter.drawPath(portal);
    QLinearGradient cubeGradient(80, 85, 176, 198);
    cubeGradient.setColorAt(0.0, QColor("#9bffff"));
    cubeGradient.setColorAt(0.5, QColor("#399bff"));
    cubeGradient.setColorAt(1.0, QColor("#a44dff"));
    painter.setPen(QPen(QColor(186, 252, 255, 180), 2));
    painter.setBrush(cubeGradient);
    QPolygon cube;
    cube << QPoint(128, 85) << QPoint(176, 113) << QPoint(176, 169)
         << QPoint(128, 197) << QPoint(80, 169) << QPoint(80, 113);
    painter.drawPolygon(cube);
    painter.end();
    app.setWindowIcon(QIcon(iconPixmap));
    QCoreApplication::setOrganizationName("MyLauncher");
    QCoreApplication::setApplicationName("MyLauncher");

#ifdef Q_OS_ANDROID
    AndroidMainWindow window;
#else
    MainWindow window;
#endif
    window.show();
    return app.exec();
}
