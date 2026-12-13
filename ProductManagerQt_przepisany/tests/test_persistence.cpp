#include <QtTest>
#include <QTemporaryDir>
#include <QFile>
#include "data_store.h"
class PersistenceTests : public QObject {
 Q_OBJECT
private slots:
 void roundTrip() {
  QTemporaryDir d; QVector<Product> p{{"Tort",3500,true,3},{"Babeczka",700,false,4}};
  QVector<OrderRow> o; OrderRow r; r.orderId="order-1"; r.productIndex=0; r.quantity=2; r.customer="Jan Kowalski"; r.phone="123"; o.push_back(r);
  QString e; QVERIFY2(DataStore::save(d.filePath("data.json"),p,o,&e),qPrintable(e));
  QVector<Product> p2; QVector<OrderRow> o2; QCOMPARE(DataStore::load(d.filePath("data.json"),p2,o2).status,DataStore::LoadStatus::Loaded);
  QCOMPARE(p2.size(),2); QCOMPARE(p2[0].fractionDenominator,3); QVERIFY(!p2[1].fractional); QCOMPARE(o2.size(),1);
  QCOMPARE(o2[0].orderId,QString("order-1")); QCOMPARE(o2[0].quantity,2); QCOMPARE(o2[0].customer,QString("Jan Kowalski"));
 }
 void missingFile() { QTemporaryDir d; QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(d.filePath("x"),p,o).status,DataStore::LoadStatus::Missing); }
 void migrationMakesBackupAndIsRepeatable() {
  QTemporaryDir d; const auto path=d.filePath("old.json"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly));
  const QByteArray old=R"({"products":[{"name":"A","price":12.5}],"orders":[{"old":true}]})"; f.write(old); f.close();
  QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Migrated);
  QFile b(path+".pre-v3.bak"); QVERIFY(b.open(QIODevice::ReadOnly)); QCOMPARE(b.readAll(),old);
  QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Loaded);
 }
 void migrateV2Orders() {
  QTemporaryDir d; const auto path=d.filePath("v2.json"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly));
  f.write(R"({"schemaVersion":2,"products":[{"name":"Sernik","quarterPriceCents":"2500"}],"orders":[{"productIndex":0,"quarterUnits":2,"count":3,"customer":"Anna","phone":"555"}]})"); f.close();
  QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Migrated);
  QCOMPARE(p[0].fractionDenominator,4); QCOMPARE(o.size(),1); QCOMPARE(o[0].quantity,6); QCOMPARE(o[0].customer,QString("Anna"));
 }
 void corruptFileIsPreserved() { QTemporaryDir d; const auto path=d.filePath("bad.json"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{bad"); f.close(); QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Invalid); QVERIFY(f.open(QIODevice::ReadOnly)); QCOMPARE(f.readAll(),QByteArray("{bad")); }
 void unsupportedSchemaRejected() { QTemporaryDir d; const auto path=d.filePath("future.json"); QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(R"({"schemaVersion":9,"products":[]})"); f.close(); QVector<Product> p; QVector<OrderRow> o; QCOMPARE(DataStore::load(path,p,o).status,DataStore::LoadStatus::Invalid); }
};
QTEST_GUILESS_MAIN(PersistenceTests)
#include "test_persistence.moc"