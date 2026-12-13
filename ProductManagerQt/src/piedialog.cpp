#include "piedialog.h"
#include <QPainter>
#include <QMouseEvent>
#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include <QtMath>
#include <QLineF>

PieWidget::PieWidget(int initialQuarters, QWidget *parent) : QWidget(parent) {
    for (int i = 0; i < qBound(0, initialQuarters, 4); ++i) selected[i] = true;
    setMinimumSize(250, 250);
    setCursor(Qt::PointingHandCursor);
}

void PieWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const int side = qMin(width(), height()) - 24;
    QRectF r((width()-side)/2.0, (height()-side)/2.0, side, side);
    const int colors[4] = {0, 1, 2, 3};
    Q_UNUSED(colors);
    for (int i=0; i<4; ++i) {
        QColor c = selected[i] ? QColor("#22a06b") : QColor("#dce3eb");
        p.setBrush(c);
        p.setPen(QPen(Qt::white, 3));
        p.drawPie(r, i*90*16, 90*16);
    }
    p.setPen(QPen(QColor("#263445"), 2));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(r);
    p.setPen(QColor("#172334"));
    QFont f = p.font(); f.setBold(true); f.setPointSize(12); p.setFont(f);
    p.drawText(rect(), Qt::AlignBottom | Qt::AlignHCenter,
               "Kliknij ćwiartki, aby wybrać ilość");
}

void PieWidget::mousePressEvent(QMouseEvent *e) {
    const int side = qMin(width(), height()) - 24;
    QPointF center(width()/2.0, height()/2.0);
    QPointF d = e->position() - center;
    if (QLineF(QPointF(0,0), d).length() > side/2.0) return;
    // Każda ćwiartka działa niezależnie: kliknięcie zaznacza lub odznacza sektor.
    double angle = qRadiansToDegrees(std::atan2(-d.y(), d.x()));
    if (angle < 0) angle += 360.0;
    int sector = qBound(0, int(angle / 90.0), 3);
    selected[sector] = !selected[sector];
    update();
    emit selectionChanged(selectedQuarters());
}

int PieWidget::selectedQuarters() const {
    int count = 0;
    for (bool part : selected) if (part) ++count;
    return count;
}

PieDialog::PieDialog(int initialQuarters, QWidget *parent) : QDialog(parent) {
    setWindowTitle("Wybierz część produktu");
    setModal(true);
    resize(330, 390);
    auto *layout = new QVBoxLayout(this);
    description = new QLabel(this);
    description->setAlignment(Qt::AlignCenter);
    pie = new PieWidget(initialQuarters, this);

    auto updateText = [this](int q) {
        static const QString names[] = {"Nie wybrano", "1/4 produktu", "1/2 produktu",
                                        "3/4 produktu", "Cały produkt"};
        description->setText(names[q]);
    };
    updateText(pie->selectedQuarters());
    connect(pie, &PieWidget::selectionChanged, this, updateText);
    layout->addWidget(description);
    layout->addWidget(pie, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}
int PieDialog::selectedQuarters() const { return pie->selectedQuarters(); }
