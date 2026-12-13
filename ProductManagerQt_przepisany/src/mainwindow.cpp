#include "mainwindow.h"

#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFrame>
#include <QGroupBox>
#include <QSaveFile>
#include <QFileDialog>
#include <QTextStream>
#include <QStringConverter>
#include <QtMath>
#include <QSet>
#include <QMap>
#include <QAbstractItemView>
#include <QSignalBlocker>
#include <algorithm>

static QPushButton *button(const QString &text, const QString &objectName = QString()) {
    auto *b = new QPushButton(text);
    if (!objectName.isEmpty()) b->setObjectName(objectName);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Product Manager — Zamówienia i produkcja");
    resize(1280, 820);
    setMinimumSize(980, 650);
    dataFile = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/data.json";
    QDir().mkpath(QFileInfo(dataFile).absolutePath());
    loadData();
    buildUi();
    refreshProducts();
    refreshOrders();
    updateStats();
}

QString MainWindow::money(qint64 cents) const {
    const qint64 whole = cents / 100;
    const qint64 fraction = qAbs(cents % 100);
    return QString("%1,%2 zł").arg(whole).arg(fraction, 2, 10, QChar('0'));
}

QWidget *MainWindow::makeStatCard(const QString &title, QLabel **value, const QString &hint) {
    auto *card = new QFrame;
    card->setObjectName("card");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 12);
    auto *heading = new QLabel(title.toUpper());
    heading->setStyleSheet("color:#71809a;font-size:8pt;font-weight:700;");
    *value = new QLabel("0");
    (*value)->setStyleSheet("font-size:19pt;font-weight:700;color:#17233b;");
    auto *sub = new QLabel(hint);
    sub->setObjectName("muted");
    layout->addWidget(heading);
    layout->addWidget(*value);
    layout->addWidget(sub);
    return card;
}

void MainWindow::buildUi() {
    auto *central = new QWidget;
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *header = new QFrame;
    header->setObjectName("header");
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(26, 17, 26, 17);
    auto *brand = new QVBoxLayout;
    auto *small = new QLabel("PRODUCT MANAGER");
    small->setObjectName("brandSmall");
    auto *big = new QLabel("Zamówienia i produkcja");
    big->setObjectName("brandTitle");
    brand->addWidget(small);
    brand->addWidget(big);
    headerLayout->addLayout(brand);
    headerLayout->addStretch();
    auto *rule = new QLabel("CENA ZAWSZE ZA ¼ PRODUKTU");
    rule->setStyleSheet("background:#26395f;color:#e5ebff;padding:10px 14px;border-radius:8px;font-weight:700;");
    headerLayout->addWidget(rule);
    root->addWidget(header);

    auto *stats = new QHBoxLayout;
    stats->setContentsMargins(22, 18, 22, 14);
    stats->setSpacing(12);
    stats->addWidget(makeStatCard("Produkty", &productsStat, "w katalogu"));
    stats->addWidget(makeStatCard("Pozycje arkusza", &ordersStat, "zamówienia klientów"));
    stats->addWidget(makeStatCard("Wartość zamówień", &valueStat, "bieżące zestawienie"));
    root->addLayout(stats);

    tabs = new QTabWidget;
    tabs->setDocumentMode(true);
    tabs->addTab(buildProductsPage(), "Produkty");
    tabs->addTab(buildOrdersPage(), "Arkusz zamówień");
    root->addWidget(tabs, 1);
    setCentralWidget(central);
}

QWidget *MainWindow::buildProductsPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 22);
    auto *title = new QLabel("Katalog produktów");
    title->setObjectName("pageTitle");
    auto *subtitle = new QLabel("Dodaj produkty i ustaw cenę za najmniejszą jednostkę — ¼ produktu.");
    subtitle->setObjectName("muted");
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(12);

    productsTable = new QTableWidget(0, 2);
    productsTable->setHorizontalHeaderLabels({"NAZWA PRODUKTU", "CENA ZA ¼"});
    productsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    productsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    productsTable->verticalHeader()->setVisible(false);
    productsTable->setAlternatingRowColors(true);
    productsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    productsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(productsTable, 1);

    auto *actions = new QHBoxLayout;
    auto *add = button("+  Dodaj produkt", "primary");
    auto *remove = button("Usuń zaznaczony", "danger");
    actions->addWidget(add);
    actions->addWidget(remove);
    actions->addStretch();
    layout->addLayout(actions);
    connect(add, &QPushButton::clicked, this, &MainWindow::addProduct);
    connect(remove, &QPushButton::clicked, this, &MainWindow::deleteProduct);
    return page;
}

QWidget *MainWindow::buildOrdersPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 16, 24, 22);
    auto *title = new QLabel("Arkusz zamówień");
    title->setObjectName("pageTitle");
    auto *subtitle = new QLabel("Każdy produkt z katalogu pojawia się tutaj automatycznie. Dodaj porcję i dane klienta.");
    subtitle->setObjectName("muted");
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(12);

    ordersTable = new QTableWidget(0, 7);
    ordersTable->setHorizontalHeaderLabels({"PRODUKT", "PORCJA", "LICZBA", "IMIĘ I NAZWISKO", "TELEFON", "WARTOŚĆ", "STATUS"});
    ordersTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < 7; ++c) ordersTable->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    ordersTable->verticalHeader()->setVisible(false);
    ordersTable->setAlternatingRowColors(true);
    ordersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    ordersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    ordersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ordersTable->setWordWrap(false);
    layout->addWidget(ordersTable, 1);

    auto *actions = new QHBoxLayout;
    auto *add = button("+  Dodaj zamówienie");
    auto *edit = button("Edytuj pozycję");
    auto *remove = button("Usuń pozycję", "danger");
    auto *calculate = button("Podlicz produkcję  →", "primary");
    actions->addWidget(add);
    actions->addWidget(edit);
    actions->addWidget(remove);
    actions->addStretch();
    actions->addWidget(calculate);
    layout->addLayout(actions);

    connect(add, &QPushButton::clicked, this, &MainWindow::addOrder);
    connect(edit, &QPushButton::clicked, this, [this] { editOrder(ordersTable->currentRow()); });
    connect(remove, &QPushButton::clicked, this, &MainWindow::deleteOrder);
    connect(calculate, &QPushButton::clicked, this, &MainWindow::calculateProduction);
    connect(ordersTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { editOrder(row); });
    return page;
}

void MainWindow::addProduct() {
    QDialog dialog(this);
    dialog.setWindowTitle("Dodaj produkt");
    dialog.setMinimumWidth(420);
    auto *form = new QFormLayout(&dialog);
    auto *name = new QLineEdit;
    name->setPlaceholderText("np. Produkt firmowy");
    auto *price = new QDoubleSpinBox;
    price->setRange(0.01, 100000000.0);
    price->setDecimals(2);
    price->setValue(35.00);
    price->setSuffix(" zł");
    price->setToolTip("To jest cena za 1/4 produktu.");
    auto *priceHint = new QLabel("Wpisana kwota dotyczy dokładnie ¼ produktu.");
    priceHint->setObjectName("muted");
    form->addRow("Nazwa produktu:", name);
    form->addRow("Cena za ¼:", price);
    form->addRow("", priceHint);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    const QString productName = name->text().trimmed();
    if (productName.isEmpty()) {
        QMessageBox::warning(this, "Brak nazwy", "Podaj nazwę produktu.");
        return;
    }
    for (const auto &p : products) {
        if (p.name.compare(productName, Qt::CaseInsensitive) == 0) {
            QMessageBox::warning(this, "Produkt już istnieje", "Produkt o tej nazwie jest już w katalogu.");
            return;
        }
    }
    const qint64 cents = qRound64(price->value() * 100.0);
    products.push_back({productName, cents});
    appendBlankOrder(products.size() - 1); // produkt od razu trafia do arkusza
    saveData();
    refreshProducts();
    refreshOrders();
}

void MainWindow::appendBlankOrder(int productIndex) {
    orders.push_back({productIndex, 1, 0, QString(), QString()});
}

void MainWindow::deleteProduct() {
    const int row = productsTable->currentRow();
    if (row < 0 || row >= products.size()) {
        QMessageBox::information(this, "Wybierz produkt", "Zaznacz produkt, który chcesz usunąć.");
        return;
    }
    const QString name = products[row].name;
    if (QMessageBox::question(this, "Usuń produkt",
        QString("Usunąć produkt „%1” wraz z jego pozycjami w arkuszu?").arg(name)) != QMessageBox::Yes) return;
    products.removeAt(row);
    for (int i = orders.size() - 1; i >= 0; --i) {
        if (orders[i].productIndex == row) orders.removeAt(i);
        else if (orders[i].productIndex > row) --orders[i].productIndex;
    }
    saveData();
    refreshProducts();
    refreshOrders();
}

void MainWindow::addOrder() {
    if (products.isEmpty()) {
        QMessageBox::information(this, "Brak produktów", "Najpierw dodaj produkt w zakładce Produkty.");
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Nowe zamówienie");
    auto *form = new QFormLayout(&dialog);
    auto *product = new QComboBox;
    for (int i = 0; i < products.size(); ++i) product->addItem(products[i].name, i);
    auto *fraction = new QComboBox;
    fraction->addItem("1/4 produktu", 1);
    fraction->addItem("1/2 produktu", 2);
    fraction->addItem("3/4 produktu", 3);
    fraction->addItem("Cały produkt", 4);
    auto *count = new QSpinBox;
    count->setRange(1, 1000000);
    count->setValue(1);
    auto *customer = new QLineEdit;
    customer->setPlaceholderText("Imię i nazwisko");
    auto *phone = new QLineEdit;
    phone->setPlaceholderText("Numer telefonu");
    auto *hint = new QLabel("Wymagane jest imię i nazwisko LUB numer telefonu.");
    hint->setObjectName("muted");
    form->addRow("Produkt:", product);
    form->addRow("Porcja:", fraction);
    form->addRow("Liczba porcji:", count);
    form->addRow("Imię i nazwisko:", customer);
    form->addRow("Numer telefonu:", phone);
    form->addRow("", hint);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    if (customer->text().trimmed().isEmpty() && phone->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Brak danych klienta", "Podaj imię i nazwisko albo numer telefonu.");
        return;
    }
    orders.push_back({product->currentData().toInt(), fraction->currentData().toInt(),
                      count->value(), customer->text().trimmed(), phone->text().trimmed()});
    saveData();
    refreshOrders();
}

void MainWindow::editOrder(int row) {
    if (row < 0 || row >= orders.size()) return;
    OrderRow &order = orders[row];
    QDialog dialog(this);
    dialog.setWindowTitle("Edytuj pozycję zamówienia");
    dialog.setMinimumWidth(440);
    auto *form = new QFormLayout(&dialog);
    auto *product = new QComboBox;
    for (int i = 0; i < products.size(); ++i) product->addItem(products[i].name, i);
    product->setCurrentIndex(qBound(0, order.productIndex, products.size() - 1));
    auto *fraction = new QComboBox;
    fraction->addItem("1/4 produktu", 1);
    fraction->addItem("1/2 produktu", 2);
    fraction->addItem("3/4 produktu", 3);
    fraction->addItem("Cały produkt", 4);
    fraction->setCurrentIndex(qMax(0, fraction->findData(order.quarterUnits)));
    auto *count = new QSpinBox;
    count->setRange(0, 1000000);
    count->setValue(order.count);
    auto *customer = new QLineEdit(order.customer);
    customer->setPlaceholderText("Imię i nazwisko");
    auto *phone = new QLineEdit(order.phone);
    phone->setPlaceholderText("Numer telefonu");
    auto *hint = new QLabel("Wpisz co najmniej jedną formę identyfikacji klienta. Liczba 0 oznacza pusty wiersz katalogowy.");
    hint->setWordWrap(true);
    hint->setObjectName("muted");
    form->addRow("Produkt:", product);
    form->addRow("Porcja:", fraction);
    form->addRow("Liczba porcji:", count);
    form->addRow("Imię i nazwisko:", customer);
    form->addRow("Numer telefonu:", phone);
    form->addRow("", hint);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    if (count->value() > 0 && customer->text().trimmed().isEmpty() && phone->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Brak danych klienta", "Dla zamówienia z ilością większą od zera podaj imię i nazwisko albo numer telefonu.");
        return;
    }
    order.productIndex = product->currentData().toInt();
    order.quarterUnits = fraction->currentData().toInt();
    order.count = count->value();
    order.customer = customer->text().trimmed();
    order.phone = phone->text().trimmed();
    saveData();
    refreshOrders();
}

void MainWindow::deleteOrder() {
    const int row = ordersTable->currentRow();
    if (row < 0 || row >= orders.size()) {
        QMessageBox::information(this, "Wybierz pozycję", "Zaznacz pozycję, którą chcesz usunąć.");
        return;
    }
    orders.removeAt(row);
    saveData();
    refreshOrders();
}

qint64 MainWindow::orderValueCents(const OrderRow &order) const {
    if (order.productIndex < 0 || order.productIndex >= products.size()) return 0;
    return products[order.productIndex].quarterPriceCents *
           qint64(order.quarterUnits) * qint64(order.count);
}

void MainWindow::refreshProducts() {
    productsTable->setRowCount(products.size());
    for (int i = 0; i < products.size(); ++i) {
        auto *name = new QTableWidgetItem(products[i].name);
        auto *price = new QTableWidgetItem(money(products[i].quarterPriceCents));
        price->setTextAlignment(Qt::AlignCenter);
        productsTable->setItem(i, 0, name);
        productsTable->setItem(i, 1, price);
    }
    updateStats();
}

void MainWindow::refreshOrders() {
    ordersTable->setRowCount(orders.size());
    const QStringList portions = {"", "1/4", "1/2", "3/4", "1"};
    for (int i = 0; i < orders.size(); ++i) {
        const auto &o = orders[i];
        if (o.productIndex < 0 || o.productIndex >= products.size()) continue;
        const QString product = products[o.productIndex].name;
        const QString portion = portions.value(o.quarterUnits);
        const qint64 value = orderValueCents(o);
        const QString status = o.count == 0 ? "Do uzupełnienia" :
            ((o.customer.isEmpty() && o.phone.isEmpty()) ? "Brak danych klienta" : "Gotowe");
        QString countText = o.count == 0 ? "—" : QString::number(o.count);
        QString valueText = o.count == 0 ? "—" : money(value);
        QStringList values = {product, portion, countText,
                              o.customer.isEmpty() ? "—" : o.customer,
                              o.phone.isEmpty() ? "—" : o.phone,
                              valueText, status};
        for (int c = 0; c < values.size(); ++c) {
            auto *item = new QTableWidgetItem(values[c]);
            if (c != 0 && c != 3 && c != 4) item->setTextAlignment(Qt::AlignCenter);
            ordersTable->setItem(i, c, item);
        }
    }
    updateStats();
}

void MainWindow::updateStats() {
    if (!productsStat) return;
    qint64 total = 0;
    int active = 0;
    for (const auto &o : orders) {
        if (o.count > 0) {
            total += orderValueCents(o);
            ++active;
        }
    }
    productsStat->setText(QString::number(products.size()));
    ordersStat->setText(QString::number(active));
    valueStat->setText(money(total));
}

void MainWindow::calculateProduction() {
    QVector<int> totals(products.size(), 0);
    qint64 totalValue = 0;
    bool hasOrders = false;
    for (const auto &o : orders) {
        if (o.count <= 0) continue;
        hasOrders = true;
        if (o.customer.trimmed().isEmpty() && o.phone.trimmed().isEmpty()) {
            const QString p = (o.productIndex >= 0 && o.productIndex < products.size())
                ? products[o.productIndex].name : "Produkt";
            QMessageBox::warning(this, "Brak danych klienta",
                QString("Pozycja „%1” ma zamówioną ilość, ale nie ma imienia i nazwiska ani numeru telefonu. Uzupełnij dane przed podliczeniem.").arg(p));
            return;
        }
        if (o.productIndex >= 0 && o.productIndex < totals.size()) {
            totals[o.productIndex] += o.quarterUnits * o.count;
            totalValue += orderValueCents(o);
        }
    }
    if (!hasOrders) {
        QMessageBox::information(this, "Brak zamówień", "W arkuszu nie ma jeszcze zamówień z ilością większą od zera.");
        return;
    }

    QDialog result(this);
    result.setWindowTitle("Podliczenie produkcji");
    result.resize(780, 560);
    auto *layout = new QVBoxLayout(&result);
    auto *heading = new QLabel("Ile należy przygotować?");
    heading->setObjectName("pageTitle");
    auto *sub = new QLabel("Zsumowane ilości dla każdego produktu. Jedna ćwiartka to najmniejsza jednostka produkcyjna.");
    sub->setObjectName("muted");
    layout->addWidget(heading);
    layout->addWidget(sub);

    auto *table = new QTableWidget(0, 4);
    table->setHorizontalHeaderLabels({"PRODUKT", "ŁĄCZNIE ĆWIARTEK", "DO WYPRODUKOWANIA", "WARTOŚĆ"});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < 4; ++c) table->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    for (int i = 0; i < products.size(); ++i) {
        if (totals[i] == 0) continue;
        const int q = totals[i];
        const QString amount = QString("%1 całych + %2/4").arg(q / 4).arg(q % 4);
        const QString value = money(products[i].quarterPriceCents * q);
        const int r = table->rowCount();
        table->insertRow(r);
        table->setItem(r, 0, new QTableWidgetItem(products[i].name));
        table->setItem(r, 1, new QTableWidgetItem(QString::number(q)));
        table->setItem(r, 2, new QTableWidgetItem(amount));
        table->setItem(r, 3, new QTableWidgetItem(value));
        for (int c = 1; c < 4; ++c) table->item(r, c)->setTextAlignment(Qt::AlignCenter);
    }
    layout->addWidget(table, 1);

    auto *summary = new QFrame;
    summary->setObjectName("card");
    auto *sumLayout = new QHBoxLayout(summary);
    auto *sumLabel = new QLabel("ŁĄCZNA WARTOŚĆ ZAMÓWIEŃ");
    sumLabel->setStyleSheet("color:#71809a;font-weight:700;");
    auto *sumValue = new QLabel(money(totalValue));
    sumValue->setStyleSheet("color:#138a62;font-size:18pt;font-weight:700;");
    sumLayout->addWidget(sumLabel);
    sumLayout->addStretch();
    sumLayout->addWidget(sumValue);
    layout->addWidget(summary);

    auto *buttons = new QHBoxLayout;
    auto *exportButton = button("Eksportuj CSV");
    auto *closeButton = button("Zamknij", "primary");
    buttons->addWidget(exportButton);
    buttons->addStretch();
    buttons->addWidget(closeButton);
    layout->addLayout(buttons);
    connect(closeButton, &QPushButton::clicked, &result, &QDialog::accept);
    connect(exportButton, &QPushButton::clicked, this, [this, totals] { exportProductionCsv(totals); });
    result.exec();
}

void MainWindow::exportProductionCsv(const QVector<int> &quarterTotals) {
    const QString path = QFileDialog::getSaveFileName(this, "Zapisz zestawienie produkcji",
        "zestawienie_produkcji.csv", "Pliki CSV (*.csv)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Błąd zapisu", "Nie udało się zapisać pliku.");
        return;
    }
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << "Produkt;Liczba ćwiartek;Ekwiwalent produktu;Wartość\n";
    for (int i = 0; i < products.size(); ++i) {
        if (quarterTotals.value(i) <= 0) continue;
        const int q = quarterTotals[i];
        QString escapedName = products[i].name;
        escapedName.replace(QStringLiteral("\""), QStringLiteral("\"\""));
        stream << '"' << escapedName << "\";"
               << q << ";" << q / 4 << " + " << q % 4 << "/4;"
               << money(products[i].quarterPriceCents * q) << "\n";
    }
    QMessageBox::information(this, "Eksport zakończony", "Zestawienie produkcji zostało zapisane.");
}

void MainWindow::saveData() {
    QJsonObject root;
    root["schemaVersion"] = 2;
    QJsonArray productArray;
    for (const auto &p : products) {
        QJsonObject o;
        o["name"] = p.name;
        o["quarterPriceCents"] = QString::number(p.quarterPriceCents);
        productArray.append(o);
    }
    QJsonArray orderArray;
    for (const auto &r : orders) {
        QJsonObject o;
        o["productIndex"] = r.productIndex;
        o["quarterUnits"] = r.quarterUnits;
        o["count"] = r.count;
        o["customer"] = r.customer;
        o["phone"] = r.phone;
        orderArray.append(o);
    }
    root["products"] = productArray;
    root["orders"] = orderArray;
    QSaveFile file(dataFile);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        file.commit();
    }
}

void MainWindow::loadData() {
    QFile file(dataFile);
    if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) return;
    const QJsonObject root = doc.object();
    const int version = root.value("schemaVersion").toInt(1);
    const QJsonArray productArray = root.value("products").toArray();
    for (const auto &value : productArray) {
        const QJsonObject o = value.toObject();
        Product p;
        p.name = o.value("name").toString();
        if (version >= 2) {
            p.quarterPriceCents = o.value("quarterPriceCents").toString().toLongLong();
        } else {
            // Stary format ma inne znaczenie ceny i typów; przenosimy katalog,
            // ale nie interpretujemy starej ceny jako ceny za ćwiartkę.
            p.quarterPriceCents = qRound64(o.value("price").toDouble() * 100.0);
        }
        if (!p.name.isEmpty()) products.push_back(p);
    }
    if (version >= 2) {
        const QJsonArray orderArray = root.value("orders").toArray();
        for (const auto &value : orderArray) {
            const QJsonObject o = value.toObject();
            OrderRow r;
            r.productIndex = o.value("productIndex").toInt(-1);
            r.quarterUnits = o.value("quarterUnits").toInt(1);
            r.count = o.value("count").toInt(0);
            r.customer = o.value("customer").toString();
            r.phone = o.value("phone").toString();
            if (r.productIndex >= 0 && r.productIndex < products.size() &&
                r.quarterUnits >= 1 && r.quarterUnits <= 4 && r.count >= 0) {
                orders.push_back(r);
            }
        }
    } else {
        // Stare wiersze nie są importowane: poprzedni model nie przechowywał
        // klienta i miał inną semantykę cen/ilości.
        for (int i = 0; i < products.size(); ++i) appendBlankOrder(i);
        saveData();
    }
}
