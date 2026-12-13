#include <QtTest>
#include <QTemporaryDir>
#include <QFile>
#include "data_store.h"
class PersistenceTests : public QObject {
 Q_OBJECT
private slots:
 void roundTrip() {
  QTemporaryDir d; QVector<Product> p{{"Chleb",3500}}; QVector<OrderRow> o{{0,4,2,"Jan","123"}}; QString e;
  QVERIFY2(DataStore::save(d.filePath("data.json"),p,o,&e),qPrintable(e));
  QVector<Product> p2; QVector<OrderRow> o2; QCOMPARE(DataStore::load(d.filePath("data.json"),p2,o2).status,DataStore::LoadStatus::Loaded);
  QCOMPARE(p2[0].quarterPriceCents,qint64(3500)); QCOMPARE(o2[0].count,2); QCOMPARE(o2[0].customer,QString("Jan"));
 }
 void missingFile() { QTemporaryDir d; QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(d.filePath("x"),p,o).status,DataStore::LoadStatus::Missing); }
 void migrationMakesBackupAndIsRepeatable() {
  QTemporaryDir d; const auto path=d.filePath("old.json"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); const QByteArray old=R"({"products":[{"name":"A","price":12.5}],"orders":[{"old":true}]})"; f.write(old); f.close();
  QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Migrated);
  QFile b(path+".pre-v2.bak"); QVERIFY(b.open(QIODevice::ReadOnly)); QCOMPARE(b.readAll(),old); QCOMPARE(o.size(),1); QCOMPARE(o[0].count,0);
  QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Loaded);
 }
 void corruptFileIsPreserved() { QTemporaryDir d; const auto path=d.filePath("bad.json"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{bad"); f.close(); QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Invalid); QVERIFY(f.open(QIODevice::ReadOnly)); QCOMPARE(f.readAll(),QByteArray("{bad")); }
 void unsupportedSchemaRejected() { QTemporaryDir d; const auto path=d.filePath("future.json"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(R"({"schemaVersion":9,"products":[]})"); f.close(); QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Invalid); }
 void invalidRowsSkipped() { QTemporaryDir d; const auto path=d.filePath("v2.json"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(R"({"schemaVersion":2,"products":[{"name":"A","quarterPriceCents":"100"}],"orders":[{"productIndex":8,"quarterUnits":1,"count":1},{"productIndex":0,"quarterUnits":9,"count":1},{"productIndex":0,"quarterUnits":2,"count":3}]})"); f.close(); QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Loaded); QCOMPARE(o.size(),1); QCOMPARE(o[0].count,3); }
};
QTEST_GUILESS_MAIN(PersistenceTests)
#include "test_persistence.moc"
