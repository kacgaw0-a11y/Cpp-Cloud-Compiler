#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Product Manager");
    QApplication::setOrganizationName("ProductManager");
    app.setStyle("Fusion");
    app.setStyleSheet(R"(
        QWidget { font-family: "Segoe UI"; font-size: 10pt; color: #17233b; }
        QMainWindow, QDialog { background: #f3f6fb; }
        #header { background: #14213d; }
        #brandSmall { color: #9fb6ff; font-size: 9pt; font-weight: 700; letter-spacing: 2px; }
        #brandTitle { color: white; font-size: 20pt; font-weight: 700; }
        #pageTitle { color: #17233b; font-size: 17pt; font-weight: 700; }
        #muted { color: #71809a; }
        #card { background: white; border: 1px solid #e1e8f2; border-radius: 12px; }
        QPushButton { background: #e9eef7; color: #17233b; border: 0; border-radius: 8px; padding: 10px 16px; font-weight: 600; }
        QPushButton:hover { background: #dce5f4; }
        QPushButton#primary { background: #315efb; color: white; }
        QPushButton#primary:hover { background: #2449ce; }
        QPushButton#danger { background: #fff0f0; color: #b83d45; }
        QPushButton#danger:hover { background: #ffe0e0; }
        QLineEdit, QDoubleSpinBox, QSpinBox, QComboBox { background: white; border: 1px solid #d8e0ec; border-radius: 7px; padding: 8px; selection-background-color: #315efb; }
        QTableWidget { background: white; alternate-background-color: #f8faff; border: 1px solid #e1e8f2; border-radius: 10px; gridline-color: #edf1f7; selection-background-color: #e8eeff; selection-color: #17233b; }
        QHeaderView::section { background: #f3f6fb; color: #71809a; border: 0; padding: 10px; font-size: 9pt; font-weight: 700; }
        QTabWidget::pane { border: 0; }
        QTabBar::tab { background: #e9eef7; color: #71809a; padding: 11px 20px; margin-right: 5px; border-radius: 7px; font-weight: 700; }
        QTabBar::tab:selected { background: white; color: #315efb; }
        QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
        QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 5px; min-height: 25px; }
    )");
    MainWindow window;
    window.show();
    return app.exec();
}
