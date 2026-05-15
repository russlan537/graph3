#ifndef TSPSOLVER_H
#define TSPSOLVER_H

#include <QVector>
#include <QString>
#include <QPair>

class TspSolver
{
public:
    static constexpr int INF = 1000000000;

    struct Result
    {
        QVector<int> route;
        QVector<QPair<int, int>> routeEdges;
        int cost = 0;
        QString stepsText;
    };

    static Result solve(const QVector<QVector<int>>& sourceMatrix);

    static QString matrixToString(const QVector<QVector<int>>& matrix);
    static QString routeToString(const QVector<int>& route);
};

#endif // TSPSOLVER_H