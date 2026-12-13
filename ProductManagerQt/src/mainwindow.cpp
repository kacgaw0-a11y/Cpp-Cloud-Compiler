#include "mainwindow.h"
#include "piedialog.h"
#include <QApplication>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QHeaderView>
#include <QInputDialog>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFrame>
#include <QFileInfo>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Product Manager");
    resize(1050, 700);
    dataFile = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/data.json";
    QDir().mkpath(QFileInfo(dataFile).absolutePath());
    loadData();
    buildUi();
    refreshProducts();
    refreshSheet();
}

QString MainWindow::money(double v) const {
    return QString::number(v, 'f', 2) + " zł";
}

void MainWindow::buildUi() {
    central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0,0,0,0);
    auto *header = new QFrame(central);
    header->setObjectName("header");
    auto *hl = new QHBoxLayout(header);
    auto *brand = new QLabel("PRODUCT MANAGER", header);
    brand->setObjectName("brand");
    hl->addWidget(brand);
    hl->addStretch();
    auto *menu = new QPushButton("Menu główne", header);
    connect(menu, &QPushButton::clicked, this, [this]{ showPage(menuPage); });
    hl->addWidget(menu);
    root->addWidget(header);
    auto *stack = new QStackedWidget(central);
    menuPage = makeMenuPage();
    productsPage = makeProductsPage();
    sheetPage = makeSheetPage();
    stack->addWidget(menuPage); stack->addWidget(productsPage); stack->addWidget(sheetPage);
    root->addWidget(stack, 1);
    // Stacked widget is retrieved through the central layout when navigating.
    central->setProperty("stack", QVariant::fromValue<void*>(stack));
    setCentralWidget(central);
    showPage(menuPage);
}

void MainWindow::showPage(QWidget *page) {
    auto *stack = qobject_cast<QStackedWidget*>(static_cast<QObject*>(central->property("stack").value<void*>()));
    if (stack) stack->setCurrentWidget(page);
}

QWidget *MainWindow::makeMenuPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);
    auto *title = new QLabel("Witaj w Product Manager", page);
    title->setObjectName("welcome");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);
    auto addMenuButton = [layout](const QString &text, const QString &name) {
        auto *b = new QPushButton(text);
        b->setObjectName(name);
        b->setMinimumSize(280, 58);
        layout->addWidget(b);
        return b;
    };
    auto *sheets = addMenuButton("Arkusze", "primaryButton");
    auto *products = addMenuButton("Produkty", "primaryButton");
    auto *quit = addMenuButton("Wyjdź z programu", "dangerButton");
    connect(sheets, &QPushButton::clicked, this, [this]{ showPage(sheetPage); });
    connect(products, &QPushButton::clicked, this, [this]{ showPage(productsPage); });
    connect(quit, &QPushButton::clicked, qApp, &QApplication::quit);
    return page;
}

QWidget *MainWindow::makeProductsPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *title = new QLabel("Produkty"); title->setObjectName("pageTitle");
    layout->addWidget(title);
    productsTable = new QTableWidget(0,3,page);
    productsTable->setHorizontalHeaderLabels({"Nazwa produktu","Cena","Rodzaj"});
    productsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    productsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    productsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(productsTable,1);
    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("＋ Dodaj produkt");
    auto *remove = new QPushButton("Usuń zaznaczony");
    auto *back = new QPushButton("Powrót");
    buttons->addWidget(add); buttons->addWidget(remove); buttons->addStretch(); buttons->addWidget(back);
    layout->addLayout(buttons);
    connect(add,&QPushButton::clicked,this,&MainWindow::addProduct);
    connect(remove,&QPushButton::clicked,this,[this]{
        int r=productsTable->currentRow(); if(r<0) return;
        if(QMessageBox::question(this,"Usuń produkt","Usunąć wybrany produkt?")==QMessageBox::Yes){
            products.removeAt(r);
            for(int i=rows.size()-1;i>=0;--i){ if(rows[i].productIndex==r) rows.removeAt(i); else if(rows[i].productIndex>r) rows[i].productIndex--; }
            saveData(); refreshProducts(); refreshSheet();
        }
    });
    connect(back,&QPushButton::clicked,this,[this]{showPage(menuPage);});
    return page;
}

QWidget *MainWindow::makeSheetPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *title = new QLabel("Arkusze"); title->setObjectName("pageTitle");
    layout->addWidget(title);
    sheetTable = new QTableWidget(0,5,page);
    sheetTable->setHorizontalHeaderLabels({"Produkt","Cena","Ilość","Rodzaj","Wartość"});
    sheetTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    sheetTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    sheetTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(sheetTable,1);
    summaryLabel = new QLabel; summaryLabel->setObjectName("summary");
    summaryLabel->setWordWrap(true);
    layout->addWidget(summaryLabel);
    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("＋ Dodaj pozycję");
    auto *change = new QPushButton("Zmień ilość");
    auto *remove = new QPushButton("Usuń pozycję");
    auto *back = new QPushButton("Powrót");
    buttons->addWidget(add); buttons->addWidget(change); buttons->addWidget(remove);
    buttons->addStretch(); buttons->addWidget(back);
    layout->addLayout(buttons);
    connect(add,&QPushButton::clicked,this,&MainWindow::addSheetRow);
    connect(change,&QPushButton::clicked,this,[this]{editQuantity(sheetTable->currentRow());});
    connect(remove,&QPushButton::clicked,this,[this]{
        int r=sheetTable->currentRow(); if(r>=0){rows.removeAt(r);saveData();refreshSheet();}
    });
    connect(back,&QPushButton::clicked,this,[this]{showPage(menuPage);});
    connect(sheetTable,&QTableWidget::cellDoubleClicked,this,[this](int r,int){editQuantity(r);});
    return page;
}

void MainWindow::addProduct() {
    QDialog d(this); d.setWindowTitle("Nowy produkt");
    auto *form=new QFormLayout(&d);
    auto *name=new QLineEdit(&d);
    auto *price=new QDoubleSpinBox(&d); price->setRange(0,100000000); price->setDecimals(2); price->setSuffix(" zł");
    auto *type=new QComboBox(&d); type->addItem("Na sztuki",false); type->addItem("Na części (ćwiartki)",true);
    form->addRow("Nazwa:",name); form->addRow("Cena:",price); form->addRow("Rodzaj:",type);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    form->addRow(buttons);
    connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept);
    connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    if(d.exec()!=QDialog::Accepted) return;
    if(name->text().trimmed().isEmpty()){QMessageBox::warning(this,"Brak nazwy","Wpisz nazwę produktu.");return;}
    products.push_back({name->text().trimmed(),price->value(),type->currentData().toBool()});
    saveData(); refreshProducts();
}

void MainWindow::addSheetRow() {
    if(products.isEmpty()){QMessageBox::information(this,"Brak produktów","Najpierw dodaj produkt w sekcji Produkty.");return;}
    QStringList names; for(const auto &p:products) names<<p.name;
    bool ok=false;
    QString chosen=QInputDialog::getItem(this,"Dodaj do arkusza","Wybierz produkt:",names,0,false,&ok);
    if(!ok) return;
    int index=names.indexOf(chosen);
    int quantity=1;
    if(!products[index].fractional){
        quantity=QInputDialog::getInt(this,"Ilość sztuk","Podaj liczbę sztuk:",1,1,100000,1,&ok);
        if(!ok) return;
    } else {
        PieDialog dialog(0,this);
        if(dialog.exec()!=QDialog::Accepted) return;
        quantity=dialog.selectedQuarters();
        if(quantity==0){QMessageBox::information(this,"Nie wybrano części","Wybierz przynajmniej jedną ćwiartkę.");return;}
    }
    rows.push_back({index,quantity}); saveData(); refreshSheet();
}

void MainWindow::editQuantity(int r) {
    if(r<0 || r>=rows.size()) return;
    const auto &p=products[rows[r].productIndex];
    bool ok=false; int q=rows[r].quantity;
    if(p.fractional){
        PieDialog dialog(q,this);
        if(dialog.exec()!=QDialog::Accepted) return;
        q=dialog.selectedQuarters();
        if(q==0){QMessageBox::warning(this,"Nie wybrano części","Wybierz co najmniej 1/4 produktu.");return;}
    } else {
        q=QInputDialog::getInt(this,"Zmień ilość","Liczba sztuk:",q,1,100000,1,&ok);
        if(!ok) return;
    }
    rows[r].quantity=q; saveData(); refreshSheet();
}

void MainWindow::refreshProducts() {
    productsTable->setRowCount(products.size());
    for(int i=0;i<products.size();++i){
        productsTable->setItem(i,0,new QTableWidgetItem(products[i].name));
        productsTable->setItem(i,1,new QTableWidgetItem(money(products[i].price)));
        productsTable->setItem(i,2,new QTableWidgetItem(products[i].fractional?"Na części":"Na sztuki"));
    }
}

void MainWindow::refreshSheet() {
    sheetTable->setRowCount(rows.size());
    for(int i=0;i<rows.size();++i){
        const auto &row=rows[i]; const auto &p=products[row.productIndex];
        QString qty;
        if(p.fractional) qty=QString::number(row.quantity/4)+" całość + "+QString::number(row.quantity%4)+"/4";
        else qty=QString::number(row.quantity);
        double value=p.price*(p.fractional?row.quantity/4.0:row.quantity);
        sheetTable->setItem(i,0,new QTableWidgetItem(p.name));
        sheetTable->setItem(i,1,new QTableWidgetItem(money(p.price)));
        sheetTable->setItem(i,2,new QTableWidgetItem(qty+"  ✎"));
        sheetTable->setItem(i,3,new QTableWidgetItem(p.fractional?"Na części":"Na sztuki"));
        sheetTable->setItem(i,4,new QTableWidgetItem(money(value)));
    }
    updateSummary();
}

void MainWindow::updateSummary() {
    double total=0; int pieces=0, quarterUnits=0;
    for(const auto &row:rows){
        if(row.productIndex<0 || row.productIndex>=products.size()) continue;
        const auto &p=products[row.productIndex];
        if(p.fractional){quarterUnits+=row.quantity; total+=p.price*row.quantity/4.0;}
        else {pieces+=row.quantity; total+=p.price*row.quantity;}
    }
    summaryLabel->setText(QString("PODSUMOWANIE\nŁączna wartość: %1     |     Produkty na sztuki: %2 szt.     |     Produkty na części: %3/4 produktu (%4 całych i %5 ćwiartek)")
        .arg(money(total)).arg(pieces).arg(quarterUnits).arg(quarterUnits/4).arg(quarterUnits%4));
}

void MainWindow::saveData() {
    QJsonObject root; QJsonArray ps, rs;
    for(const auto &p:products){QJsonObject o;o["name"]=p.name;o["price"]=p.price;o["fractional"]=p.fractional;ps.append(o);}
    for(const auto &r:rows){QJsonObject o;o["productIndex"]=r.productIndex;o["quantity"]=r.quantity;rs.append(o);}
    root["products"]=ps;root["rows"]=rs;
    QFile f(dataFile); if(f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(root).toJson());
}

void MainWindow::loadData() {
    QFile f(dataFile); if(!f.open(QIODevice::ReadOnly)) return;
    auto doc=QJsonDocument::fromJson(f.readAll()); if(!doc.isObject()) return;
    auto root=doc.object();
    for(const auto v:root["products"].toArray()){auto o=v.toObject();products.push_back({o["name"].toString(),o["price"].toDouble(),o["fractional"].toBool()});}
    for(const auto v:root["rows"].toArray()){auto o=v.toObject();int idx=o["productIndex"].toInt();if(idx>=0&&idx<products.size())rows.push_back({idx,o["quantity"].toInt()});}
}
