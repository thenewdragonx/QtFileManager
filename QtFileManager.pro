exists("$$PWD/VERSION")|exists("$$PWD/version"): warning(Obsolete VERSION ignored)
CONFIG += no_include_pwd
INCLUDEPATH += $$PWD/src
QT += widgets concurrent
CONFIG += c++20
lessThan(QT_MAJOR_VERSION, 6): error(Qt 6.11 required)
lessThan(QT_MINOR_VERSION, 11): error(Qt 6.11 required)
SOURCES += src/main.cpp src/mainwindow.cpp src/ntfs.cpp
HEADERS += src/mainwindow.h src/ntfs.h
FORMS += src/mainwindow.ui
SOURCES += src/ntfs_core.cpp src/ntfs_index.cpp
HEADERS += src/ntfs_core.h src/ntfs_index.h
SOURCES += src/ntfs_record.cpp
HEADERS += src/ntfs_record.h
SOURCES += src/ntfs_volume.cpp
HEADERS += src/ntfs_volume.h

HEADERS += src/ntfs_qt.h
QFM_FULL_VERSION = $$cat($$PWD/QFM_VERSION.txt, lines)
VERSION = $$section(QFM_FULL_VERSION, ., 0, 2)
QFM_RC_PARTS = $$split(QFM_FULL_VERSION, .)
QFM_RC_PARTS = $$member(QFM_RC_PARTS, 0, 3)
QFM_RC_VERSION = $$join(QFM_RC_PARTS, ",")
DEFINES += QFM_VERSION=\\\"$$QFM_FULL_VERSION\\\"
RESOURCES += resources/app.qrc
win32 {
 !exists("$$PWD/resources/icon.ico"): error(Missing icon.ico)
 !exists("$$PWD/resources/app.manifest"): error(Missing app.manifest)
 !exists("$$PWD/resources/windows.rc.in"): error(Missing windows.rc.in)
 !mkpath("$$OUT_PWD/qfm-resources"): error(Cannot create resource directory)
 QFM_ICON_SRC = $$shell_quote($$shell_path($$PWD/resources/icon.ico))
 QFM_ICON_DST = $$shell_quote($$shell_path($$OUT_PWD/qfm-resources/icon.ico))
 QFM_MANIFEST_SRC = $$shell_quote($$shell_path($$PWD/resources/app.manifest))
 QFM_MANIFEST_DST = $$shell_quote($$shell_path($$OUT_PWD/qfm-resources/app.manifest))
 !system($$QMAKE_COPY $$QFM_ICON_SRC $$QFM_ICON_DST): error(Cannot copy icon)
 !system($$QMAKE_COPY $$QFM_MANIFEST_SRC $$QFM_MANIFEST_DST): error(Cannot copy manifest)
 QFM_RC_LINES = $$cat($$PWD/resources/windows.rc.in, lines)
 QFM_RC_LINES ~= s/@QFM_RC_VERSION@/$$QFM_RC_VERSION/g
 QFM_RC_LINES ~= s/@QFM_FULL_VERSION@/$$QFM_FULL_VERSION/g
 RC_FILE = $$OUT_PWD/windows.rc
 !write_file($$RC_FILE, QFM_RC_LINES): error(Cannot generate Windows resources)
 INCLUDEPATH += $$PWD/resources
 QMAKE_RC_INCLUDEPATH += $$quote($$OUT_PWD)
 win32-msvc* {
  QMAKE_CXXFLAGS += /GS /guard:cf
  QMAKE_LFLAGS += /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /MANIFESTINPUT:qfm-resources/app.manifest
 } else {
  QMAKE_CXXFLAGS += -fstack-protector-strong
  QMAKE_LFLAGS += -Wl,--dynamicbase,--nxcompat,--high-entropy-va
 }
}
