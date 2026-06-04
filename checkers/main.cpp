 #include <QApplication>
#include <QFont>
#include "mainwindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Шашки");
    app.setOrganizationName("КГТУ им. И. Раззакова");

    // Nice default font
    QFont font("Segoe UI", 10);
    font.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(font);

    MainWindow window;
    window.show();

    return app.exec();
}
