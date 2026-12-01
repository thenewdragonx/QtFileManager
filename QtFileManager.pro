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
