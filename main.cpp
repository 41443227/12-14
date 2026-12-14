#include "ImageProcessor.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    ImageProcessor window;
    window.show();

    return app.exec();
}