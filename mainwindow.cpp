#include "mainwindow.h"
#include "graphwidget.h"
#include "tspsolver.h"

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QHeaderView>
#include <QFont>
#include <QGroupBox>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Лабораторная работа №3 — Задача коммивояжера");
    resize(1150, 760);

    matrix_ =
        {
            {TspSolver::INF, 12, 10, 19, 8, 14},
            {12, TspSolver::INF, 3, 7, 6, 20},
            {10, 3, TspSolver::INF, 2, 18, 15},
            {19, 7, 2, TspSolver::INF, 4, 6},
            {8, 6, 18, 4, TspSolver::INF, 11},
            {14, 20, 15, 6, 11, TspSolver::INF}
        };

    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout* mainLayout = new QVBoxLayout(central);

    QLabel* titleLabel = new QLabel("Задача коммивояжера. Метод ветвей и границ", this);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setFont(QFont("Arial", 15, QFont::Bold));

    mainLayout->addWidget(titleLabel);

    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);

    graphWidget_ = new GraphWidget(this);
    graphWidget_->setMatrix(matrix_);

    QWidget* rightPanel = new QWidget(this);
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);

    QGroupBox* matrixBox = new QGroupBox("Матрица условий", this);
    QVBoxLayout* matrixLayout = new QVBoxLayout(matrixBox);

    matrixTable_ = new QTableWidget(this);
    matrixLayout->addWidget(matrixTable_);

    QPushButton* solveButton = new QPushButton("Решить задачу", this);
    solveButton->setMinimumHeight(36);

    answerLabel_ = new QLabel("Оптимальный маршрут пока не найден", this);
    answerLabel_->setWordWrap(true);
    answerLabel_->setFont(QFont("Arial", 11, QFont::Bold));

    rightLayout->addWidget(matrixBox);
    rightLayout->addWidget(solveButton);
    rightLayout->addWidget(answerLabel_);

    splitter->addWidget(graphWidget_);
    splitter->addWidget(rightPanel);

    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    mainLayout->addWidget(splitter, 3);

    stepsEdit_ = new QTextEdit(this);
    stepsEdit_->setReadOnly(true);
    stepsEdit_->setFont(QFont("Consolas", 9));
    stepsEdit_->setPlaceholderText("Здесь будет поэтапное решение: редукция строк, редукция столбцов, выбор нулей, ветвление и отсечение.");

    mainLayout->addWidget(stepsEdit_, 2);

    fillMatrixTable();

    connect(solveButton, &QPushButton::clicked, this, &MainWindow::solveTask);
}

void MainWindow::fillMatrixTable()
{
    int n = matrix_.size();

    matrixTable_->setRowCount(n);
    matrixTable_->setColumnCount(n);

    QStringList headers;

    for (int i = 0; i < n; ++i)
        headers << QString("A%1").arg(i + 1);

    matrixTable_->setHorizontalHeaderLabels(headers);
    matrixTable_->setVerticalHeaderLabels(headers);

    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            QString text;

            if (matrix_[i][j] >= TspSolver::INF / 2)
                text = "нн";
            else
                text = QString::number(matrix_[i][j]);

            QTableWidgetItem* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);

            matrixTable_->setItem(i, j, item);
        }
    }

    matrixTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    matrixTable_->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    matrixTable_->setMinimumHeight(260);
}

void MainWindow::solveTask()
{
    TspSolver::Result result = TspSolver::solve(matrix_);

    graphWidget_->setRoute(result.route);

    answerLabel_->setText(
        "Оптимальный маршрут:\n" +
        TspSolver::routeToString(result.route) +
        QString("\n\nМинимальная стоимость: %1").arg(result.cost)
        );

    stepsEdit_->setPlainText(result.stepsText);
}