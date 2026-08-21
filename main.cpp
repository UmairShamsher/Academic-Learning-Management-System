#define QT_NO_DEPRECATED_WARNINGS
#include <QApplication>
#include "mainwindow.h"
#include "database.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("IST LMS");
    app.setOrganizationName("Institute of Space Technology");

    // Initialize database — creates lms.db and all tables
    if (!Database::init()) {
        qDebug() << "[MAIN] Database failed!";
        return -1;
    }

    MainWindow w;
    w.show();
    return app.exec();
}
