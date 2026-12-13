#pragma once
#include <QDialog>
#include <QVector>
#include <QWidget>
#include <QLabel>

class PieWidget : public QWidget {
    Q_OBJECT
public:
    explicit PieWidget(int initialQuarters = 0, QWidget *parent = nullptr);
    int selectedQuarters() const;
signals:
    void selectionChanged(int quarters);
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
private:
    bool selected[4] = {false, false, false, false};
};

class PieDialog : public QDialog {
    Q_OBJECT
public:
    explicit PieDialog(int initialQuarters, QWidget *parent = nullptr);
    int selectedQuarters() const;
private:
    PieWidget *pie;
    QLabel *description;
};
