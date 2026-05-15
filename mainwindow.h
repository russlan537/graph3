#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>

class GraphWidget;
class QTableWidget;
class QTextEdit;
class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void solveTask();

private:
    QVector<QVector<int>> matrix_;

    GraphWidget* graphWidget_;
    QTableWidget* matrixTable_;
    QTextEdit* stepsEdit_;
    QLabel* answerLabel_;

    void fillMatrixTable();
};

#endif // MAINWINDOW_H