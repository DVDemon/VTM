#include "mainwindow.h"
#include "vmttheme.h"
#include <QApplication>
#include <QIcon>
#include "configuration.h"

int main(int argc, char *argv[])
{
    // Resources are compiled into the static vtm_core library; reference the
    // generated initializer explicitly so the linker does not drop it.
    Q_INIT_RESOURCE(resources);

    QApplication a(argc, argv);
    QApplication::setStyle("Fusion");
    VmtTheme::ensureFontsLoaded();

    QApplication::setApplicationName("Virtual Turing Machine");
    QApplication::setOrganizationDomain("mai.ru");

    Configuration::GetInstance().Init(&a);
    if (Configuration::GetInstance().IsDarkTheme()) {
        VmtTheme::setDarkMode(true, &a);
    } else {
        VmtTheme::applyApplication(&a);
    }

    a.setWindowIcon(QIcon(":/images/app.icns"));
    MainWindow w;
    w.show();

    return a.exec();
}
