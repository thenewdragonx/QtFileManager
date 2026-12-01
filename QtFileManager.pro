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
 QFM_RC_LINES = $$cat($$PWD/resources/windows.rc.in, lines)
 QFM_RC_LINES ~= s/@QFM_RC_VERSION@/$$QFM_RC_VERSION/g
 QFM_RC_LINES ~= s/@QFM_FULL_VERSION@/$$QFM_FULL_VERSION/g
 RC_FILE = $$OUT_PWD/windows.rc
 !write_file($$RC_FILE, QFM_RC_LINES): error(Cannot generate Windows resources)
 INCLUDEPATH += $$PWD/resources
 QMAKE_RC_INCLUDEPATH += $$PWD/resources
 win32-msvc* {
  QMAKE_CXXFLAGS += /GS /guard:cf
  QMAKE_LFLAGS += /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /MANIFESTINPUT:$$PWD/resources/app.manifest
 } else {
  QMAKE_CXXFLAGS += -fstack-protector-strong
  QMAKE_LFLAGS += -Wl,--dynamicbase,--nxcompat,--high-entropy-va
 }
}
