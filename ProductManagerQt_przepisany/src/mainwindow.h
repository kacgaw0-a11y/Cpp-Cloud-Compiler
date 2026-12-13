#pragma once
#include <QMainWindow>
#include <QVector>
#include <QString>
#include <QTableWidget>
#include <QLabel>
#include <QTabWidget>

struct Product {
    QString name;
    qint64 quarterPriceCents = 0; // zawsze cena za 1/4 produktu
};

struct OrderRow {
    int productIndex = -1;
    int quarterUnits = 0; // 1 = 1/4, 2 = 1/2, 4 = całość
    int count = 0;        // liczba takich porcji
    QString customer;
    QString phone;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
private:
    QVector<Product> products;
    QVector<OrderRow> orders;
    QString dataFile;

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
