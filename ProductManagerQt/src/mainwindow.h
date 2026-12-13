#pragma once
#include <QMainWindow>
#include <QVector>
#include <QJsonArray>
#include <QTableWidget>
#include <QLabel>

struct Product {
    QString name;
    double price = 0;
    bool fractional = false;
};
struct SheetRow {
    int productIndex = -1;
    int quantity = 0; // sztuki albo ćwiartki produktu
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
private:
    QVector<Product> products;
    QVector<SheetRow> rows;
    QWidget *central = nullptr;
    QWidget *menuPage = nullptr;
    QWidget *productsPage = nullptr;
    QWidget *sheetPage = nullptr;
    QTableWidget *productsTable = nullptr;
    QTableWidget *sheetTable = nullptr;
    QLabel *summaryLabel = nullptr;
    QString dataFile;

    void buildUi();
    QWidget *makeMenuPage();
    QWidget *makeProductsPage();
    QWidget *makeSheetPage();
    void showPage(QWidget *page);
    void refreshProducts();
    void refreshSheet();
    void updateSummary();
    void addProduct();
    void addSheetRow();
    void editQuantity(int row);
    void saveData();
    void loadData();
    QString money(double value) const;
};
