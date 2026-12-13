#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Product Manager");
    QApplication::setOrganizationName("ProductManager");
    app.setStyleSheet(R"(
QWidget { background:#f4f7fb; color:#1e293b; font-family:"Segoe UI"; font-size:10pt; }
#header { background:#142338; }
#brand { color:white; font-size:15pt; font-weight:700; letter-spacing:2px; padding:14px; }
QPushButton { background:#e2e8f0; border:0; border-radius:8px; padding:10px 16px; }
QPushButton:hover { background:#cbd5e1; }
#primaryButton { background:#2563eb; color:white; font-size:12pt; font-weight:600; }
#primaryButton:hover { background:#1d4ed8; }
#dangerButton { background:#dc3545; color:white; font-size:12pt; font-weight:600; }
#dangerButton:hover { background:#b91c1c; }
#welcome { font-size:24pt; font-weight:700; margin-bottom:22px; }
#pageTitle { font-size:22pt; font-weight:700; padding:12px 0; }
#summary { background:#e0f2fe; border-radius:10px; padding:14px; font-weight:600; }
QTableWidget { background:white; alternate-background-color:#f8fafc; gridline-color:#e2e8f0; border:1px solid #dbe3ec; border-radius:8px; }
QHeaderView::section { background:#e8eef6; padding:9px; border:0; font-weight:700; }
QLineEdit, QDoubleSpinBox, QComboBox { background:white; border:1px solid #cbd5e1; border-radius:6px; padding:7px; }
)");
MainWindow window;
    window.show();
    return app.exec();
}
