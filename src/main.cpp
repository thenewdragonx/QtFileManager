#include <QApplication>
#include <QIcon>
#include "mainwindow.h"
int main(int argc,char **argv){ QApplication app(argc,argv); app.setOrganizationName("QtFileManager"); app.setApplicationName("QtFileManager"); app.setApplicationVersion("0.3.2"); QIcon::setThemeName("oxygen"); MainWindow w; w.show(); return app.exec(); }
