#include "demo/mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Qt Reliable Serial Queue"));
    QApplication::setOrganizationName(QStringLiteral("Open Source Demo"));

    MainWindow window;
    window.show();
    return app.exec();
}
