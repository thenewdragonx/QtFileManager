#pragma once
#include <QIODevice>
#include <QByteArray>
#include <QString>
#include <QList>
struct NtfsBoot {
    quint16 sector = 0;
    quint32 cluster = 0;
    quint64 sectors = 0, mft = 0, mirror = 0;
    quint32 record = 0;
    // Только чтение: никакой модификации носителя.
    static bool read(QIODevice &device, NtfsBoot &out, QString &error);
};
// Независимый читатель записей NTFS.
struct NtfsRecord {
 QByteArray bytes;
 static bool read(QIODevice &d,const NtfsBoot &b,quint64 index,NtfsRecord &out,QString &error);
 bool residentData(QByteArray &data,QString &error) const;
};

struct NtfsRun { quint64 clusters; qint64 lcn; };
// lcn == -1 обозначает разреженный участок.
bool ntfsRuns(const QByteArray &encoded, quint64 volumeClusters, QList<NtfsRun> &out);
bool ntfsReadRuns(QIODevice &device, const QList<NtfsRun> &runs, quint32 cluster, quint64 offset, qsizetype length, QByteArray &out);
struct NtfsEntry { quint64 index, parent; QString name; bool directory; };
// Просмотр базовых записей MFT (не индекс каталогов).
bool ntfsList(QIODevice &d,const NtfsBoot &b,QList<NtfsEntry> &entries,QString &error);
bool ntfsExtract(QIODevice &d,const NtfsBoot &b,quint64 index,QIODevice &target,QString &error);
