#include "data_store.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QtMath>

bool DataStore::save(const QString &path, const QVector<Product> &products, const QVector<OrderRow> &orders, QString *error) {
    QJsonObject root;
    root["schemaVersion"] = 2;
    root["savedAtUtc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    QJsonArray ps;
    for (const auto &p : products) { QJsonObject o; o["name"] = p.name; o["quarterPriceCents"] = QString::number(p.quarterPriceCents); ps.append(o); }
    QJsonArray os;
    for (const auto &r : orders) { QJsonObject o; o["productIndex"] = r.productIndex; o["quarterUnits"] = r.quarterUnits; o["count"] = r.count; o["customer"] = r.customer; o["phone"] = r.phone; os.append(o); }
    root["products"] = ps; root["orders"] = os;
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) { if(error) *error="Nie można utworzyć katalogu danych."; return false; }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) { if(error) *error=file.errorString(); return false; }
    const auto bytes=QJsonDocument(root).toJson(QJsonDocument::Indented);
    if(file.write(bytes)!=bytes.size()) { if(error) *error=file.errorString(); file.cancelWriting(); return false; }
    if(!file.commit()) { if(error) *error=file.errorString(); return false; }
    return true;
}

DataStore::LoadResult DataStore::load(const QString &path, QVector<Product> &products, QVector<OrderRow> &orders) {
    products.clear(); orders.clear();
    if(!QFileInfo::exists(path)) return {LoadStatus::Missing,{},{}};
    QFile f(path); if(!f.open(QIODevice::ReadOnly)) return {LoadStatus::IoError,f.errorString(),{}};
    const QByteArray raw=f.readAll(); QJsonParseError pe; const auto doc=QJsonDocument::fromJson(raw,&pe);
    if(pe.error!=QJsonParseError::NoError || !doc.isObject()) return {LoadStatus::Invalid,QString("Nieprawidłowy JSON: %1").arg(pe.errorString()),{}};
    const auto root=doc.object(); const int version=root.value("schemaVersion").toInt(1);
    if(version<1 || version>2 || !root.value("products").isArray()) return {LoadStatus::Invalid,"Nieobsługiwana wersja lub brak tablicy produktów.",{}};
    QString backup;
    if(version==1) {
        backup=path+".pre-v2.bak";
        if(!QFileInfo::exists(backup) && !QFile::copy(path,backup)) return {LoadStatus::IoError,"Nie udało się utworzyć kopii bezpieczeństwa migracji.",{}};
    }
    for(const auto &v:root.value("products").toArray()) {
        if(!v.isObject()) continue; const auto o=v.toObject(); const auto name=o.value("name").toString().trimmed(); if(name.isEmpty()) continue;
        qint64 cents=0;
        if(version==2) { bool ok=false; cents=o.value("quarterPriceCents").toString().toLongLong(&ok); if(!ok || cents<0) continue; }
        else { const double old=o.value("price").toDouble(-1); if(!qIsFinite(old)||old<0) continue; cents=qRound64(old*100.0); }
        products.push_back({name,cents});
    }
    if(version==2) {
        if(!root.value("orders").isArray()) return {LoadStatus::Invalid,"Brak tablicy zamówień.",{}};
        for(const auto &v:root.value("orders").toArray()) { if(!v.isObject()) continue; const auto o=v.toObject(); OrderRow r{o.value("productIndex").toInt(-1),o.value("quarterUnits").toInt(1),o.value("count").toInt(-1),o.value("customer").toString(),o.value("phone").toString()};
            if(r.productIndex>=0&&r.productIndex<products.size()&&r.quarterUnits>=1&&r.quarterUnits<=4&&r.count>=0) orders.push_back(r); }
        return {LoadStatus::Loaded,{},{}};
    }
    // Nieznana semantyka starej ceny: zachowujemy wartość bez przeliczania, a oryginał pozostaje w kopii.
    // Niekompatybilne stare zamówienia nie są importowane automatycznie.
    for(int i=0;i<products.size();++i) orders.push_back({i,1,0,{},{}});
    QString err; if(!save(path,products,orders,&err)) return {LoadStatus::IoError,"Migracja nie została zapisana: "+err,backup};
    return {LoadStatus::Migrated,"Migracja zakończona. Oryginał zachowano w kopii; zweryfikuj znaczenie starych cen.",backup};
}
