#pragma once
#include <QString>
#include <QVector>

struct Product { QString name; qint64 quarterPriceCents = 0; };
struct OrderRow {
    int productIndex = -1;
    int quarterUnits = 0;
    int count = 0;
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
