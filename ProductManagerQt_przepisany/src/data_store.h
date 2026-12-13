#pragma once
#include <QString>
#include <QVector>

struct Product {
    QString name;
    qint64 priceCents = 0; // cena za skonfigurowaną jednostkę
    bool fractional = true;
    int fractionDenominator = 4;
};
struct OrderRow {
    QString orderId;
    int productIndex = -1;
    int quantity = 0; // liczba ułamków albo sztuk
    QString customer;
    QString phone;
};
class DataStore {
public:
    enum class LoadStatus { Missing, Loaded, Migrated, Invalid, IoError };
    struct LoadResult { LoadStatus status; QString message; QString backupPath; };
    static bool save(const QString &, const QVector<Product> &, const QVector<OrderRow> &, QString *error = nullptr);
    static LoadResult load(const QString &, QVector<Product> &, QVector<OrderRow> &);
};