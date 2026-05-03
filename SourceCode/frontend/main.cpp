#include <QApplication>
#include "src/MainWindow.h"
#include "src/Style.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Campus Connect");
    app.setStyleSheet(appStyleSheet());

    MainWindow window;
    window.resize(1180, 720);
    window.show();

    return app.exec();
}
