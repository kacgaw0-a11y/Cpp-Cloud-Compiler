#include "data_store.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QUuid>
#include <QtMath>

bool DataStore::save(const QString &path, const QVector<Product> &products, const QVector<OrderRow> &orders, QString *error) {
    QJsonObject root; root["schemaVersion"] = 3;
    root["savedAtUtc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    QJsonArray ps;
    for (const auto &p : products) {
        QJsonObject o; o["name"] = p.name; o["priceCents"] = QString::number(p.priceCents);
        o["fractional"] = p.fractional; o["fractionDenominator"] = p.fractionDenominator; ps.append(o);
    }
    QJsonArray os;
    for (const auto &r : orders) {
        QJsonObject o; o["orderId"] = r.orderId; o["productIndex"] = r.productIndex;
        o["quantity"] = r.quantity; o["customer"] = r.customer; o["phone"] = r.phone; os.append(o);
    }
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
    if(version<1 || version>3 || !root.value("products").isArray()) return {LoadStatus::Invalid,"Nieobsługiwana wersja lub brak tablicy produktów.",{}};
    QString backup;
    if(version<3) {
        backup=path+".pre-v3.bak";
        if(!QFileInfo::exists(backup) && !QFile::copy(path,backup)) return {LoadStatus::IoError,"Nie udało się utworzyć kopii bezpieczeństwa migracji.",{}};
    }
    for(const auto &v:root.value("products").toArray()) {
        if(!v.isObject()) continue;
        const auto o=v.toObject(); const auto name=o.value("name").toString().trimmed(); if(name.isEmpty()) continue;
        qint64 cents=0; bool ok=false;
        if(version==1) { const double old=o.value("price").toDouble(-1); if(!qIsFinite(old)||old<0) continue; cents=qRound64(old*100.0); }
        else { cents=o.value(version==2 ? "quarterPriceCents" : "priceCents").toString().toLongLong(&ok); if(!ok || cents<0) continue; }
        Product p; p.name=name; p.priceCents=cents;
        if(version==3) { p.fractional=o.value("fractional").toBool(true); p.fractionDenominator=o.value("fractionDenominator").toInt(4); }
        if(p.fractionDenominator<2 || p.fractionDenominator>12) p.fractionDenominator=4;
        products.push_back(p);
    }
    if(version==3) {
        if(!root.value("orders").isArray()) return {LoadStatus::Invalid,"Brak tablicy zamówień.",{}};
        for(const auto &v:root.value("orders").toArray()) {
            if(!v.isObject()) continue; const auto o=v.toObject();
            OrderRow r; r.orderId=o.value("orderId").toString(); r.productIndex=o.value("productIndex").toInt(-1);
            r.quantity=o.value("quantity").toInt(-1); r.customer=o.value("customer").toString(); r.phone=o.value("phone").toString();
            if(r.orderId.isEmpty() || r.productIndex<0 || r.productIndex>=products.size() || r.quantity<=0) continue;
            orders.push_back(r);
        }
        return {LoadStatus::Loaded,{},{}};
    }
    // Migracja v1/v2: stare pozycje pozostają osobnymi zamówieniami; ceny v2 nadal oznaczają cenę za 1/4.
    if(version==2 && !root.value("orders").isArray()) return {LoadStatus::Invalid,"Brak tablicy zamówień.",backup};
    if(version==2) for(const auto &v:root.value("orders").toArray()) {
        if(!v.isObject()) continue; const auto o=v.toObject();
        const int idx=o.value("productIndex").toInt(-1), portions=o.value("quarterUnits").toInt(1), count=o.value("count").toInt(0);
        if(idx<0 || idx>=products.size() || portions<1 || portions>4 || count<=0) continue;
        OrderRow r; r.orderId=QUuid::createUuid().toString(QUuid::WithoutBraces); r.productIndex=idx;
        r.quantity=portions*count; r.customer=o.value("customer").toString(); r.phone=o.value("phone").toString(); orders.push_back(r);
    }
    if(version==1) for(int i=0;i<products.size();++i) { Q_UNUSED(i); }
    QString err; if(!save(path,products,orders,&err)) return {LoadStatus::IoError,"Migracja nie została zapisana: "+err,backup};
    return {LoadStatus::Migrated,"Dane przeniesiono do nowego formatu. Utworzono kopię starego pliku.",backup};
}