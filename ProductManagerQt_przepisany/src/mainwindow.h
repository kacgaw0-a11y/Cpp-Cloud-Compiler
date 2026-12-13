#pragma once
#include "data_store.h"
#include <QMainWindow>
#include <QVector>
#include <QString>
#include <QTableWidget>
#include <QLabel>
#include <QTabWidget>

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
private:
    QVector<Product> products;
    QVector<OrderRow> orders;
    QString dataFile;
    bool dataLoadFailed = false;

    QTabWidget *tabs = nullptr;
    QTableWidget *productsTable = nullptr;
    QTableWidget *ordersTable = nullptr;
    QLabel *productsStat = nullptr;
    QLabel *ordersStat = nullptr;
    QLabel *valueStat = nullptr;

    void buildUi();
    QWidget *buildProductsPage();
    QWidget *buildOrdersPage();
    QWidget *makeStatCard(const QString &title, QLabel **value, const QString &hint);
    void refreshProducts();
    void refreshOrders();
    void updateStats();
    void addProduct();
    void deleteProduct();
    void addOrder();
    void editOrder(int row);
    void deleteOrder();
    void calculateProduction();
    void exportProductionCsv(const QVector<int> &quarterTotals);
    void saveData();
    void loadData();
    QString money(qint64 cents) const;
    qint64 orderValueCents(const OrderRow &order) const;
    void appendBlankOrder(int productIndex);
};
