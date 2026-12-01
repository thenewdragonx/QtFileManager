#include <QApplication>
#include <QIcon>
#include "mainwindow.h"
int main(int argc,char **argv){ QApplication app(argc,argv); app.setOrganizationName("QtFileManager"); app.setApplicationName("QtFileManager"); app.setApplicationVersion(QStringLiteral(QFM_VERSION)); QIcon::setThemeName("oxygen"); app.setWindowIcon(QIcon(":/qfm/icon.png")); MainWindow w; w.setWindowTitle(QStringLiteral("QtFileManager ") + app.applicationVersion()); w.show(); return app.exec(); }
