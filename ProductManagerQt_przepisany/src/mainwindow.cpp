#include "mainwindow.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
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
#include <QFrame>
#include <QFileDialog>
#include <QTextStream>
#include <QStringConverter>
#include <QAbstractItemView>
#include <QPdfWriter>
#include <QPainter>
#include <QDateTime>
#include <QMap>
#include <QSet>
#include <QUuid>
#include <QFont>
#include <QPageSize>
#include <algorithm>

static QPushButton *button(const QString &text, const QString &objectName = QString()) {
    auto *b = new QPushButton(text);
    if (!objectName.isEmpty()) b->setObjectName(objectName);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Product Manager — Zamówienia i produkcja");
    resize(1280, 820); setMinimumSize(980, 650);
    dataFile = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/data.json";
    QDir().mkpath(QFileInfo(dataFile).absolutePath());
    loadData(); buildUi(); refreshProducts(); refreshOrders(); updateStats();
}
QString MainWindow::money(qint64 cents) const {
    return QString("%1,%2 zł").arg(cents / 100).arg(qAbs(cents % 100), 2, 10, QChar('0'));
}
QWidget *MainWindow::makeStatCard(const QString &title, QLabel **value, const QString &hint) {
    auto *card=new QFrame; card->setObjectName("card"); auto *l=new QVBoxLayout(card);
    l->setContentsMargins(16,12,16,12); auto *h=new QLabel(title.toUpper());
    h->setStyleSheet("color:#71809a;font-size:8pt;font-weight:700;");
    *value=new QLabel("0"); (*value)->setStyleSheet("font-size:19pt;font-weight:700;color:#17233b;");
    auto *s=new QLabel(hint); s->setObjectName("muted"); l->addWidget(h); l->addWidget(*value); l->addWidget(s); return card;
}
void MainWindow::buildUi() {
    auto *central=new QWidget; auto *root=new QVBoxLayout(central); root->setContentsMargins(0,0,0,0); root->setSpacing(0);
    auto *header=new QFrame; header->setObjectName("header"); auto *hl=new QHBoxLayout(header); hl->setContentsMargins(26,17,26,17);
    auto *brand=new QVBoxLayout; auto *small=new QLabel("PRODUCT MANAGER"); small->setObjectName("brandSmall");
    auto *big=new QLabel("Zamówienia i produkcja"); big->setObjectName("brandTitle"); brand->addWidget(small); brand->addWidget(big);
    hl->addLayout(brand); hl->addStretch(); auto *rule=new QLabel("CENY WG JEDNOSTKI PRODUKTU");
    rule->setStyleSheet("background:#26395f;color:#e5ebff;padding:10px 14px;border-radius:8px;font-weight:700;");
    hl->addWidget(rule); root->addWidget(header);
    auto *stats=new QHBoxLayout; stats->setContentsMargins(22,18,22,14); stats->setSpacing(12);
    stats->addWidget(makeStatCard("Produkty",&productsStat,"w katalogu"));
    stats->addWidget(makeStatCard("Zamówienia",&ordersStat,"zamówienia klientów"));
    stats->addWidget(makeStatCard("Wartość zamówień",&valueStat,"bieżące zestawienie")); root->addLayout(stats);
    tabs=new QTabWidget; tabs->setDocumentMode(true); tabs->addTab(buildProductsPage(),"Produkty");
    tabs->addTab(buildOrdersPage(),"Zamówienia"); root->addWidget(tabs,1); setCentralWidget(central);
}
QWidget *MainWindow::buildProductsPage() {
    auto *page=new QWidget; auto *l=new QVBoxLayout(page); l->setContentsMargins(24,16,24,22);
    auto *t=new QLabel("Katalog produktów"); t->setObjectName("pageTitle");
    auto *s=new QLabel("Dla każdego produktu wybierz rozliczanie ułamkowe albo na sztuki i ustaw cenę jednostki."); s->setObjectName("muted");
    l->addWidget(t); l->addWidget(s); l->addSpacing(12);
    productsTable=new QTableWidget(0,4); productsTable->setHorizontalHeaderLabels({"NAZWA PRODUKTU","SPOSÓB ROZLICZENIA","JEDNOSTKA","CENA JEDNOSTKI"});
    productsTable->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
    for(int c=1;c<4;++c) productsTable->horizontalHeader()->setSectionResizeMode(c,QHeaderView::ResizeToContents);
    productsTable->verticalHeader()->setVisible(false); productsTable->setAlternatingRowColors(true);
    productsTable->setSelectionBehavior(QAbstractItemView::SelectRows); productsTable->setEditTriggers(QAbstractItemView::NoEditTriggers); l->addWidget(productsTable,1);
    auto *a=new QHBoxLayout; auto *add=button("+  Dodaj produkt","primary"); auto *del=button("Usuń zaznaczony","danger");
    a->addWidget(add); a->addWidget(del); a->addStretch(); l->addLayout(a);
    connect(add,&QPushButton::clicked,this,&MainWindow::addProduct); connect(del,&QPushButton::clicked,this,&MainWindow::deleteProduct); return page;
}
QWidget *MainWindow::buildOrdersPage() {
    auto *page=new QWidget; auto *l=new QVBoxLayout(page); l->setContentsMargins(24,16,24,22);
    auto *t=new QLabel("Zamówienia klientów"); t->setObjectName("pageTitle");
    auto *s=new QLabel("Każde zamówienie zawiera dane jednego klienta i dowolną liczbę produktów."); s->setObjectName("muted");
    l->addWidget(t); l->addWidget(s); l->addSpacing(12);
    ordersTable=new QTableWidget(0,5); ordersTable->setHorizontalHeaderLabels({"ZAMÓWIENIE DLA","TELEFON","LICZBA POZYCJI","KWOTA","ID ZAMÓWIENIA"});
    ordersTable->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
    for(int c=1;c<5;++c) ordersTable->horizontalHeader()->setSectionResizeMode(c,QHeaderView::ResizeToContents);
    ordersTable->verticalHeader()->setVisible(false); ordersTable->setAlternatingRowColors(true);
    ordersTable->setSelectionBehavior(QAbstractItemView::SelectRows); ordersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    ordersTable->setEditTriggers(QAbstractItemView::NoEditTriggers); l->addWidget(ordersTable,1);
    auto *a=new QHBoxLayout; auto *add=button("+  Nowe zamówienie","primary"); auto *del=button("Usuń zamówienie","danger");
    auto *pdf=button("Podlicz / PDF"); auto *production=button("Zestawienie produkcji  →","primary");
    a->addWidget(add); a->addWidget(del); a->addStretch(); a->addWidget(pdf); a->addWidget(production); l->addLayout(a);
    connect(add,&QPushButton::clicked,this,&MainWindow::addOrder); connect(del,&QPushButton::clicked,this,&MainWindow::deleteOrder);
    connect(pdf,&QPushButton::clicked,this,[this]{int r=ordersTable->currentRow(); if(r<0){QMessageBox::information(this,"Wybierz zamówienie","Zaznacz zamówienie na liście.");return;} exportOrderPdf(ordersTable->item(r,4)->text());});
    connect(production,&QPushButton::clicked,this,&MainWindow::calculateProduction); return page;
}
void MainWindow::addProduct() {
    QDialog d(this); d.setWindowTitle("Konfiguracja produktu"); d.setMinimumWidth(440); auto *f=new QFormLayout(&d);
    auto *name=new QLineEdit; name->setPlaceholderText("np. Sernik"); auto *mode=new QComboBox;
    mode->addItem("Ułamki produktu",true); mode->addItem("Sztuki",false);
    auto *denom=new QComboBox; for(int n=2;n<=12;++n) denom->addItem(QString("1/%1 produktu").arg(n),n);
    auto *price=new QDoubleSpinBox; price->setRange(0.01,100000000); price->setDecimals(2); price->setValue(35); price->setSuffix(" zł");
    auto *unitHint=new QLabel("Cena dotyczy jednej wybranej jednostki."); unitHint->setObjectName("muted");
    auto update=[=]{denom->setEnabled(mode->currentData().toBool()); unitHint->setText(mode->currentData().toBool()?QString("Cena za 1/%1 produktu.").arg(denom->currentData().toInt()):"Cena za jedną sztukę produktu.");};
    QObject::connect(mode,qOverload<int>(&QComboBox::currentIndexChanged),&d,[=]{update();});
    QObject::connect(denom,qOverload<int>(&QComboBox::currentIndexChanged),&d,[=]{update();});
    f->addRow("Nazwa:",name); f->addRow("Sposób rozliczenia:",mode); f->addRow("Wielkość ułamka:",denom); f->addRow("Cena jednostki:",price); f->addRow("",unitHint); update();
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel); f->addRow(buttons);
    connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept); connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    if(d.exec()!=QDialog::Accepted)return; const QString n=name->text().trimmed();
    if(n.isEmpty()){QMessageBox::warning(this,"Brak nazwy","Podaj nazwę produktu.");return;}
    for(const auto &p:products)if(p.name.compare(n,Qt::CaseInsensitive)==0){QMessageBox::warning(this,"Duplikat","Produkt o tej nazwie już istnieje.");return;}
    Product p; p.name=n; p.priceCents=qRound64(price->value()*100); p.fractional=mode->currentData().toBool(); p.fractionDenominator=denom->currentData().toInt();
    products.push_back(p); saveData(); refreshProducts(); refreshOrders();
}
void MainWindow::deleteProduct() {
    int row=productsTable->currentRow(); if(row<0||row>=products.size()){QMessageBox::information(this,"Wybierz produkt","Zaznacz produkt.");return;}
    if(QMessageBox::question(this,"Usuń produkt","Usunąć produkt oraz pozycje zamówień, które go dotyczą?")!=QMessageBox::Yes)return;
    products.removeAt(row);
    for(int i=orders.size()-1;i>=0;--i){if(orders[i].productIndex==row)orders.removeAt(i);else if(orders[i].productIndex>row)--orders[i].productIndex;}
    saveData();refreshProducts();refreshOrders();
}
void MainWindow::addOrder() {
    if(products.isEmpty()){QMessageBox::information(this,"Brak produktów","Najpierw dodaj produkty w katalogu.");return;}
    QDialog d(this); d.setWindowTitle("Nowe zamówienie"); d.resize(900,650);
    auto *root=new QVBoxLayout(&d); auto *title=new QLabel("Dane zamawiającego"); title->setObjectName("pageTitle"); root->addWidget(title);
    auto *form=new QFormLayout; auto *customer=new QLineEdit; customer->setPlaceholderText("Imię i nazwisko");
    auto *phone=new QLineEdit; phone->setPlaceholderText("Numer telefonu"); form->addRow("Imię i nazwisko:",customer);form->addRow("Telefon:",phone);root->addLayout(form);
    auto *hint=new QLabel("Wymagane jest podanie imienia i nazwiska lub numeru telefonu. Zaznacz produkty i wpisz ich ilości.");
    hint->setObjectName("muted"); root->addWidget(hint);
    auto *table=new QTableWidget(products.size(),5); table->setHorizontalHeaderLabels({"WYBIERZ","PRODUKT","ROZLICZENIE","CENA JEDNOSTKI","ILOŚĆ"});
    table->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch); for(int c:{0,2,3,4})table->horizontalHeader()->setSectionResizeMode(c,QHeaderView::ResizeToContents);
    table->verticalHeader()->setVisible(false);table->setAlternatingRowColors(true);table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    QVector<QCheckBox*> checks; QVector<QSpinBox*> quantities;
    for(int i=0;i<products.size();++i){
        const auto &p=products[i]; auto *check=new QCheckBox; checks.push_back(check);table->setCellWidget(i,0,check);
        table->setItem(i,1,new QTableWidgetItem(p.name));
        table->setItem(i,2,new QTableWidgetItem(p.fractional?QString("1/%1").arg(p.fractionDenominator):"Sztuki"));
        table->setItem(i,3,new QTableWidgetItem(money(p.priceCents)));
        auto *qty=new QSpinBox;qty->setRange(0,100000);qty->setValue(0);qty->setEnabled(false);quantities.push_back(qty);table->setCellWidget(i,4,qty);
        connect(check,&QCheckBox::toggled,qty,&QSpinBox::setEnabled);
        connect(qty,qOverload<int>(&QSpinBox::valueChanged),&d,[check](int v){if(v>0)check->setChecked(true);});
    }
    root->addWidget(table,1);
    auto *summary=new QLabel("Wybrane: 0 pozycji   |   Wartość: 0,00 zł");summary->setObjectName("muted");root->addWidget(summary);
    auto updateSummary=[=]{int rows=0;qint64 cents=0;for(int i=0;i<products.size();++i)if(checks[i]->isChecked()&&quantities[i]->value()>0){++rows;cents+=products[i].priceCents*quantities[i]->value();}summary->setText(QString("Wybrane: %1 pozycji   |   Wartość: %2").arg(rows).arg(money(cents)));};
    for(int i=0;i<products.size();++i){connect(checks[i],&QCheckBox::toggled,&d,updateSummary);connect(quantities[i],qOverload<int>(&QSpinBox::valueChanged),&d,updateSummary);}
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);root->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::accepted,&d,[&,this]{
        if(customer->text().trimmed().isEmpty()&&phone->text().trimmed().isEmpty()){
            QMessageBox::warning(&d,"Brak danych klienta","Wpisz imię i nazwisko lub numer telefonu.");return;
        }
        bool hasItem=false;
        for(int i=0;i<products.size();++i) if(checks[i]->isChecked()&&quantities[i]->value()>0){hasItem=true;break;}
        if(!hasItem){QMessageBox::warning(&d,"Puste zamówienie","Zaznacz co najmniej jeden produkt i podaj ilość.");return;}
        d.accept();
    });
    connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    if(d.exec()!=QDialog::Accepted)return;
    if(customer->text().trimmed().isEmpty()&&phone->text().trimmed().isEmpty()){QMessageBox::warning(this,"Brak danych klienta","Wpisz imię i nazwisko lub numer telefonu.");return;}
    QVector<OrderRow> newRows;const QString id=QUuid::createUuid().toString(QUuid::WithoutBraces);
    for(int i=0;i<products.size();++i)if(checks[i]->isChecked()&&quantities[i]->value()>0){
        OrderRow r;r.orderId=id;r.productIndex=i;r.quantity=quantities[i]->value();r.customer=customer->text().trimmed();r.phone=phone->text().trimmed();newRows.push_back(r);
    }
    if(newRows.isEmpty()){QMessageBox::warning(this,"Puste zamówienie","Zaznacz co najmniej jeden produkt i podaj ilość.");return;}
    orders+=newRows;saveData();refreshOrders();ordersTable->selectRow(ordersTable->rowCount()-1);
}
QString MainWindow::orderCustomer(const QString &id) const {
    for(const auto &o:orders)if(o.orderId==id)return o.customer.isEmpty()?"—":o.customer;return "—";
}
qint64 MainWindow::orderValueCents(const OrderRow &o) const {
    if(o.productIndex<0||o.productIndex>=products.size())return 0;return products[o.productIndex].priceCents*qint64(o.quantity);
}
void MainWindow::deleteOrder() {
    int row=ordersTable->currentRow();if(row<0){QMessageBox::information(this,"Wybierz zamówienie","Zaznacz zamówienie do usunięcia.");return;}
    const QString id=ordersTable->item(row,4)->text();
    if(QMessageBox::question(this,"Usuń zamówienie","Usunąć całe zamówienie klienta wraz ze wszystkimi pozycjami?")!=QMessageBox::Yes)return;
    for(int i=orders.size()-1;i>=0;--i)if(orders[i].orderId==id)orders.removeAt(i);
    saveData();refreshOrders();
}
void MainWindow::refreshProducts() {
    productsTable->setRowCount(products.size());
    for(int i=0;i<products.size();++i){const auto &p=products[i];
        productsTable->setItem(i,0,new QTableWidgetItem(p.name));
        productsTable->setItem(i,1,new QTableWidgetItem(p.fractional?"Ułamki":"Sztuki"));
        productsTable->setItem(i,2,new QTableWidgetItem(p.fractional?QString("1/%1").arg(p.fractionDenominator):"1 szt."));
        productsTable->setItem(i,3,new QTableWidgetItem(money(p.priceCents)));
    }updateStats();
}
void MainWindow::refreshOrders() {
    QMap<QString,int> positions;QVector<QString> ids;
    for(const auto &o:orders)if(!positions.contains(o.orderId)){positions[o.orderId]=ids.size();ids.push_back(o.orderId);}
    ordersTable->setRowCount(ids.size());
    for(int i=0;i<ids.size();++i){const QString id=ids[i];QString customer="—",phone="—";int count=0;qint64 total=0;
        for(const auto &o:orders)if(o.orderId==id){if(!o.customer.isEmpty())customer=o.customer;if(!o.phone.isEmpty())phone=o.phone;++count;total+=orderValueCents(o);}
        if(customer=="—"&&phone!="—")customer=phone;
        QStringList v={customer,phone,QString::number(count),money(total),id};
        for(int c=0;c<v.size();++c){auto *item=new QTableWidgetItem(v[c]);if(c>0)item->setTextAlignment(Qt::AlignCenter);ordersTable->setItem(i,c,item);}
        ordersTable->setColumnHidden(4,true);
    }updateStats();
}
void MainWindow::updateStats() {
    if(!productsStat)return;QSet<QString> ids;qint64 total=0;
    for(const auto &o:orders){ids.insert(o.orderId);total+=orderValueCents(o);}
    productsStat->setText(QString::number(products.size()));ordersStat->setText(QString::number(ids.size()));valueStat->setText(money(total));
}
void MainWindow::exportOrderPdf(const QString &id) {
    QVector<OrderRow> rows;for(const auto &o:orders)if(o.orderId==id)rows.push_back(o);
    if(rows.isEmpty())return;
    const QString customer=rows.first().customer,phone=rows.first().phone;
    const QString suggested=QString("zamowienie_%1.pdf").arg(id.left(8));
    QString path=QFileDialog::getSaveFileName(this,"Zapisz zamówienie jako PDF",suggested,"Dokument PDF (*.pdf)");
    if(path.isEmpty())return;if(!path.endsWith(".pdf",Qt::CaseInsensitive))path+=".pdf";
    QPdfWriter pdf(path);pdf.setPageSize(QPageSize(QPageSize::A4));pdf.setResolution(96);pdf.setTitle("Zamówienie klienta");
    QPainter painter(&pdf);if(!painter.isActive()){QMessageBox::critical(this,"Błąd PDF","Nie udało się utworzyć dokumentu PDF.");return;}
    const int left=90,right=pdf.width()-90;int y=130;
    QFont font("Segoe UI",18,QFont::Bold);painter.setFont(font);painter.drawText(left,y,"ZAMÓWIENIE");y+=65;
    font.setPointSize(11);font.setBold(true);painter.setFont(font);painter.drawText(left,y,"Zamówienie dla:");
    font.setBold(false);painter.setFont(font);painter.drawText(left+190,y,customer.isEmpty()?"—":customer);y+=34;
    painter.setFont(font);painter.drawText(left,y,"Numer telefonu:");painter.drawText(left+190,y,phone.isEmpty()?"—":phone);y+=55;
    painter.drawLine(left,y,right,y);y+=38;
    font.setBold(true);painter.setFont(font);painter.drawText(left,y,"ZAMÓWIONO");painter.drawText(right-250,y,"WARTOŚĆ");y+=35;
    font.setBold(false);painter.setFont(font);qint64 total=0;
    for(const auto &o:rows){const auto &p=products[o.productIndex];const QString unit=p.fractional?QString("%1 × 1/%2").arg(o.quantity).arg(p.fractionDenominator):QString("%1 szt.").arg(o.quantity);
        const qint64 value=orderValueCents(o);total+=value;
        painter.drawText(left,y,p.name+"  —  "+unit);painter.drawText(right-250,y,money(value));y+=32;
        if(y>pdf.height()-180){pdf.newPage();y=130;}
    }
    y+=20;painter.drawLine(left,y,right,y);y+=55;font.setPointSize(15);font.setBold(true);painter.setFont(font);
    painter.drawText(left,y,"ŁĄCZNA KWOTA ZAMÓWIENIA");painter.drawText(right-300,y,money(total));
    painter.end();QMessageBox::information(this,"PDF gotowy","Dokument zamówienia został zapisany.");
}
void MainWindow::calculateProduction() {
    if(orders.isEmpty()){QMessageBox::information(this,"Brak zamówień","Nie ma jeszcze zamówień do podliczenia.");return;}
    QVector<int> fractionalTotals(products.size(),0),pieceTotals(products.size(),0);qint64 total=0;int totalFractions=0,totalPieces=0;
    for(const auto &o:orders){if(o.productIndex<0||o.productIndex>=products.size())continue;const auto &p=products[o.productIndex];
        if(p.fractional){fractionalTotals[o.productIndex]+=o.quantity;totalFractions+=o.quantity;}
        else{pieceTotals[o.productIndex]+=o.quantity;totalPieces+=o.quantity;}total+=orderValueCents(o);
    }
    QDialog d(this);d.setWindowTitle("Podliczenie zamówień i produkcji");d.resize(850,600);auto *l=new QVBoxLayout(&d);
    auto *title=new QLabel("Zestawienie produkcji");title->setObjectName("pageTitle");
    auto *sub=new QLabel("Podsumowanie ułamków, sztuk oraz wartości wszystkich zapisanych zamówień.");sub->setObjectName("muted");l->addWidget(title);l->addWidget(sub);
    auto *table=new QTableWidget(0,5);table->setHorizontalHeaderLabels({"PRODUKT","TYP","LICZBA JEDNOSTEK","CENA JEDNOSTKI","WARTOŚĆ"});
    table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);for(int c=1;c<5;++c)table->horizontalHeader()->setSectionResizeMode(c,QHeaderView::ResizeToContents);
    table->verticalHeader()->setVisible(false);table->setEditTriggers(QAbstractItemView::NoEditTriggers);table->setAlternatingRowColors(true);
    for(int i=0;i<products.size();++i){const auto &p=products[i];int q=p.fractional?fractionalTotals[i]:pieceTotals[i];if(!q)continue;int r=table->rowCount();table->insertRow(r);
        QString unit=p.fractional?QString("%1 × 1/%2").arg(q).arg(p.fractionDenominator):QString("%1 szt.").arg(q);
        QString type=p.fractional?"Ułamki":"Sztuki";
        QStringList v={p.name,type,unit,money(p.priceCents),money(p.priceCents*q)};
        for(int c=0;c<v.size();++c)table->setItem(r,c,new QTableWidgetItem(v[c]));
    }l->addWidget(table,1);
    auto *summary=new QLabel(QString("Łącznie: %1 jednostek ułamkowych   |   %2 sztuk   |   Wartość: %3").arg(totalFractions).arg(totalPieces).arg(money(total)));
    summary->setStyleSheet("background:white;border:1px solid #e1e8f2;border-radius:8px;padding:14px;font-weight:700;");l->addWidget(summary);
    auto *actions=new QHBoxLayout;auto *csv=button("Eksportuj CSV");auto *close=button("Zamknij","primary");actions->addWidget(csv);actions->addStretch();actions->addWidget(close);l->addLayout(actions);
    connect(close,&QPushButton::clicked,&d,&QDialog::accept);
    connect(csv,&QPushButton::clicked,this,[this,fractionalTotals,pieceTotals]{QVector<int> totals;for(int i=0;i<products.size();++i)totals.push_back(products[i].fractional?fractionalTotals[i]:pieceTotals[i]);exportProductionCsv(totals);});
    d.exec();
}
void MainWindow::exportProductionCsv(const QVector<int> &totals) {
    QString path=QFileDialog::getSaveFileName(this,"Zapisz zestawienie","zestawienie_produkcji.csv","Pliki CSV (*.csv)");if(path.isEmpty())return;
    QFile file(path);if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){QMessageBox::critical(this,"Błąd zapisu","Nie udało się zapisać pliku.");return;}
    QTextStream s(&file);s.setEncoding(QStringConverter::Utf8);s<<"Produkt;Typ;Liczba jednostek;Cena jednostki;Wartość\n";
    for(int i=0;i<products.size();++i){if(totals.value(i)<=0)continue;const auto &p=products[i];QString name=p.name;name.replace("\"","\"\"");
        s<<'"'<<name<<"\";"<<(p.fractional?"Ułamki":"Sztuki")<<";"<<totals[i]<<";"<<money(p.priceCents)<<";"<<money(p.priceCents*totals[i])<<"\n";}
    QMessageBox::information(this,"Eksport zakończony","Zestawienie zapisano do pliku CSV.");
}
void MainWindow::saveData() {
    if(dataLoadFailed)return;QString error;
    if(!DataStore::save(dataFile,products,orders,&error))QMessageBox::critical(this,"Błąd zapisu",QString("Nie udało się bezpiecznie zapisać danych.\n\n%1").arg(error));
}
void MainWindow::loadData() {
    const auto r=DataStore::load(dataFile,products,orders);
    switch(r.status){
    case DataStore::LoadStatus::Missing:case DataStore::LoadStatus::Loaded:break;
    case DataStore::LoadStatus::Migrated:QMessageBox::information(this,"Migracja danych",r.message+(r.backupPath.isEmpty()?QString():QString("\n\nKopia: %1").arg(r.backupPath)));break;
    case DataStore::LoadStatus::Invalid:case DataStore::LoadStatus::IoError:dataLoadFailed=true;QMessageBox::critical(this,"Problem z danymi",r.message+"\n\nPlik źródłowy pozostawiono bez zmian.");break;
    }
}
