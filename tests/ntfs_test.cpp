#include <QtTest>
#include <QBuffer>
#include <QtEndian>
#include "ntfs.h"
#include "ntfs_qt.h"
#include <QTemporaryDir>
#define QFM_FIXTURE_ONLY
#include "image_test.cpp"
class Test:public QObject{
 Q_OBJECT
private slots:
 void boot(){QByteArray a(8192,0);a.replace(3,8,"NTFS    ");qToLittleEndian<quint16>(512,a.data()+11);a[13]=1;qToLittleEndian<quint64>(16,a.data()+40);qToLittleEndian<quint64>(4,a.data()+48);qToLittleEndian<quint64>(8,a.data()+56);a[64]=char(-10);a[510]=char(0x55);a[511]=char(0xaa);QBuffer f(&a);QVERIFY(f.open(QIODevice::ReadOnly));NtfsBoot b;QString e;QVERIFY(NtfsBoot::read(f,b,e));QCOMPARE(b.record,1024u);a[13]=3;QVERIFY(!NtfsBoot::read(f,b,e));a[13]=1;a.resize(512);QVERIFY(!NtfsBoot::read(f,b,e));}
 void runs(){QList<NtfsRun> r; QVERIFY(ntfsRuns(QByteArray::fromHex("11020201011101ff00"),16,r)); QCOMPARE(r.size(),3); QCOMPARE(r[2].lcn,qint64(1)); QByteArray a(16,'x'),out; QBuffer b(&a); b.open(QIODevice::ReadOnly); QVERIFY(ntfsReadRuns(b,r,1,0,4,out)); QCOMPARE(out,QByteArray::fromHex("78780078")); QVERIFY(!ntfsRuns(QByteArray::fromHex("1102"),16,r));}
 void runBounds(){QList<NtfsRun> r; QVERIFY(!ntfsRuns(QByteArray::fromHex("11021000"),16,r)); QVERIFY(!ntfsRuns(QByteArray::fromHex("1101ff00"),16,r)); QVERIFY(!ntfsRuns(QByteArray::fromHex("11000100"),16,r));}
 void adapter(){QTemporaryDir dir; QVERIFY(dir.isValid()); auto b=image(); auto path=dir.filePath("image.ntfs"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); QCOMPARE(f.write(reinterpret_cast<const char*>(b.data()),b.size()),qint64(b.size())); f.close(); NtfsQtVolume v; QVERIFY(v.open(path)); auto dest=dir.filePath("out"); QSaveFile out(dest); QVERIFY(out.open(QIODevice::WriteOnly)); QVERIFY(v.extract(1,"ads",out)); QVERIFY(out.commit()); QFile result(dest); QVERIFY(result.open(QIODevice::ReadOnly)); QCOMPARE(result.readAll(),QByteArray::fromHex("040506")); QVERIFY(!v.open(dir.filePath("missing"))); QSaveFile bad(dir.filePath("bad")); QVERIFY(bad.open(QIODevice::WriteOnly)); QVERIFY(!v.extract(1,"ads",bad));}
 void invalid(){QByteArray a(512,0);QBuffer f(&a);f.open(QIODevice::ReadOnly);NtfsBoot b;QString e;QVERIFY(!NtfsBoot::read(f,b,e));}
};
QTEST_GUILESS_MAIN(Test)
#include "ntfs_test.moc"
