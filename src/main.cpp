#include "MainWindow.h"
#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("WiFiBoost");
    QApplication::setApplicationVersion("0.1.0");
    QApplication::setOrganizationName("WiFiBoost");

    QFont font("Segoe UI", 10);
    app.setFont(font);

    MainWindow window;
    window.show();
    return app.exec();
}