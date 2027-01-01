#include <QApplication>

#include "../ui/MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    fourier::ui::MainWindow window;
    window.resize(1100, 800);
    window.show();

    return QApplication::exec();
}
