#include "tspsolver.h"

#include <queue>
#include <vector>
#include <algorithm>
#include <QStringList>

namespace
{
struct Node
{
    QVector<QVector<int>> matrix;
    QVector<QPair<int, int>> edges;

    int bound = 0;
    int level = 0;
    int id = 0;
};

struct CompareNode
{
    bool operator()(const Node& a, const Node& b) const
    {
        if (a.bound == b.bound)
            return a.level < b.level;

        return a.bound > b.bound;
    }
};

struct ZeroChoice
{
    int row = -1;
    int col = -1;
    int penalty = -1;
};

QString edgeToString(int from, int to)
{
    return QString("A%1->A%2").arg(from + 1).arg(to + 1);
}

QString edgesToString(const QVector<QPair<int, int>>& edges)
{
    if (edges.isEmpty())
        return "нет выбранных ребер";

    QStringList list;

    for (const auto& edge : edges)
        list << edgeToString(edge.first, edge.second);

    return list.join(", ");
}

QString minsToString(const QVector<int>& values)
{
    QStringList list;

    for (int i = 0; i < values.size(); ++i)
        list << QString("A%1=%2").arg(i + 1).arg(values[i]);

    return list.join(", ");
}

int routeCost(const QVector<QVector<int>>& sourceMatrix, const QVector<int>& route)
{
    if (route.size() < 2)
        return TspSolver::INF;

    int total = 0;

    for (int i = 0; i + 1 < route.size(); ++i)
    {
        int from = route[i];
        int to = route[i + 1];

        if (sourceMatrix[from][to] >= TspSolver::INF / 2)
            return TspSolver::INF;

        total += sourceMatrix[from][to];
    }

    return total;
}

QVector<int> nearestNeighborRoute(const QVector<QVector<int>>& sourceMatrix)
{
    int n = sourceMatrix.size();

    QVector<int> route;
    QVector<bool> used(n, false);

    int current = 0;
    used[current] = true;
    route.append(current);

    for (int step = 1; step < n; ++step)
    {
        int bestVertex = -1;
        int bestCost = TspSolver::INF;

        for (int j = 0; j < n; ++j)
        {
            if (!used[j] && sourceMatrix[current][j] < bestCost)
            {
                bestCost = sourceMatrix[current][j];
                bestVertex = j;
            }
        }

        if (bestVertex == -1)
            return {};

        current = bestVertex;
        used[current] = true;
        route.append(current);
    }

    if (sourceMatrix[current][0] >= TspSolver::INF / 2)
        return {};

    route.append(0);

    return route;
}

int reduceMatrix(QVector<QVector<int>>& matrix, QString* log, const QString& title)
{
    int n = matrix.size();
    int addedBound = 0;

    if (log && !title.isEmpty())
        *log += title + "\n\n";

    QVector<int> rowMins(n, 0);

    for (int i = 0; i < n; ++i)
    {
        int minValue = TspSolver::INF;

        for (int j = 0; j < n; ++j)
        {
            if (matrix[i][j] < minValue)
                minValue = matrix[i][j];
        }

        if (minValue < TspSolver::INF / 2 && minValue > 0)
        {
            rowMins[i] = minValue;
            addedBound += minValue;

            for (int j = 0; j < n; ++j)
            {
                if (matrix[i][j] < TspSolver::INF / 2)
                    matrix[i][j] -= minValue;
            }
        }
    }

    if (log)
    {
        *log += "Редукция строк.\n";
        *log += "Минимальные элементы строк: " + minsToString(rowMins) + "\n";
        *log += TspSolver::matrixToString(matrix) + "\n";
    }

    QVector<int> colMins(n, 0);

    for (int j = 0; j < n; ++j)
    {
        int minValue = TspSolver::INF;

        for (int i = 0; i < n; ++i)
        {
            if (matrix[i][j] < minValue)
                minValue = matrix[i][j];
        }

        if (minValue < TspSolver::INF / 2 && minValue > 0)
        {
            colMins[j] = minValue;
            addedBound += minValue;

            for (int i = 0; i < n; ++i)
            {
                if (matrix[i][j] < TspSolver::INF / 2)
                    matrix[i][j] -= minValue;
            }
        }
    }

    if (log)
    {
        *log += "Редукция столбцов.\n";
        *log += "Минимальные элементы столбцов: " + minsToString(colMins) + "\n";
        *log += TspSolver::matrixToString(matrix) + "\n";
        *log += QString("Добавка к нижней границе: %1\n\n").arg(addedBound);
    }

    return addedBound;
}

ZeroChoice chooseZero(const QVector<QVector<int>>& matrix)
{
    int n = matrix.size();

    ZeroChoice best;

    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            if (matrix[i][j] != 0)
                continue;

            int minRow = TspSolver::INF;

            for (int col = 0; col < n; ++col)
            {
                if (col != j && matrix[i][col] < minRow)
                    minRow = matrix[i][col];
            }

            if (minRow >= TspSolver::INF / 2)
                minRow = 0;

            int minCol = TspSolver::INF;

            for (int row = 0; row < n; ++row)
            {
                if (row != i && matrix[row][j] < minCol)
                    minCol = matrix[row][j];
            }

            if (minCol >= TspSolver::INF / 2)
                minCol = 0;

            int penalty = minRow + minCol;

            if (penalty > best.penalty)
            {
                best.row = i;
                best.col = j;
                best.penalty = penalty;
            }
        }
    }

    return best;
}

bool hasPrematureCycle(const QVector<QPair<int, int>>& edges, int n)
{
    QVector<int> next(n, -1);

    for (const auto& edge : edges)
        next[edge.first] = edge.second;

    for (int start = 0; start < n; ++start)
    {
        QVector<bool> seen(n, false);

        int current = start;
        int count = 0;

        while (current != -1)
        {
            if (seen[current])
            {
                if (edges.size() < n)
                    return true;

                return count != n;
            }

            seen[current] = true;
            ++count;

            current = next[current];
        }
    }

    return false;
}

bool edgeCompatible(const QVector<QPair<int, int>>& edges, int from, int to, int n)
{
    if (from == to)
        return false;

    for (const auto& edge : edges)
    {
        if (edge.first == from)
            return false;

        if (edge.second == to)
            return false;
    }

    QVector<QPair<int, int>> temp = edges;
    temp.append(qMakePair(from, to));

    if (hasPrematureCycle(temp, n))
        return false;

    return true;
}

void forbidPrematureReturns(QVector<QVector<int>>& matrix,
                            const QVector<QPair<int, int>>& edges)
{
    int n = matrix.size();

    if (edges.size() >= n)
        return;

    QVector<int> next(n, -1);
    QVector<int> prev(n, -1);

    for (const auto& edge : edges)
    {
        next[edge.first] = edge.second;
        prev[edge.second] = edge.first;
    }

    for (int start = 0; start < n; ++start)
    {
        if (prev[start] != -1)
            continue;

        int end = start;
        int count = 1;

        while (next[end] != -1)
        {
            end = next[end];
            ++count;
        }

        if (count < n)
            matrix[end][start] = TspSolver::INF;
    }
}

QVector<int> buildRouteFromEdges(const QVector<QPair<int, int>>& edges, int n)
{
    if (edges.size() != n)
        return {};

    QVector<int> next(n, -1);
    QVector<int> in(n, 0);
    QVector<int> out(n, 0);

    for (const auto& edge : edges)
    {
        int from = edge.first;
        int to = edge.second;

        if (from < 0 || from >= n || to < 0 || to >= n)
            return {};

        next[from] = to;
        ++out[from];
        ++in[to];
    }

    for (int i = 0; i < n; ++i)
    {
        if (in[i] != 1 || out[i] != 1)
            return {};
    }

    QVector<int> route;
    QVector<bool> used(n, false);

    int current = 0;
    route.append(current);
    used[current] = true;

    for (int step = 0; step < n; ++step)
    {
        int to = next[current];

        if (to == -1)
            return {};

        route.append(to);

        if (step < n - 1)
        {
            if (to == 0 || used[to])
                return {};

            used[to] = true;
        }
        else
        {
            if (to != 0)
                return {};
        }

        current = to;
    }

    return route;
}

} // namespace

QString TspSolver::matrixToString(const QVector<QVector<int>>& matrix)
{
    QString result;

    int n = matrix.size();

    result += QString("%1").arg("", 8);

    for (int j = 0; j < n; ++j)
        result += QString("%1").arg(QString("A%1").arg(j + 1), 6);

    result += "\n";

    for (int i = 0; i < n; ++i)
    {
        result += QString("%1").arg(QString("A%1").arg(i + 1), 8);

        for (int j = 0; j < n; ++j)
        {
            QString value;

            if (matrix[i][j] >= INF / 2)
                value = "нн";
            else
                value = QString::number(matrix[i][j]);

            result += QString("%1").arg(value, 6);
        }

        result += "\n";
    }

    return result;
}

QString TspSolver::routeToString(const QVector<int>& route)
{
    if (route.isEmpty())
        return "маршрут не найден";

    QStringList list;

    for (int vertex : route)
        list << QString("A%1").arg(vertex + 1);

    return list.join(" -> ");
}

TspSolver::Result TspSolver::solve(const QVector<QVector<int>>& sourceMatrix)
{
    Result result;

    int n = sourceMatrix.size();

    QString log;
    log += "Исходная матрица условий:\n";
    log += matrixToString(sourceMatrix) + "\n";

    QVector<int> bestRoute = nearestNeighborRoute(sourceMatrix);
    int bestCost = routeCost(sourceMatrix, bestRoute);

    if (!bestRoute.isEmpty())
    {
        log += "Начальная верхняя граница получена простым жадным маршрутом:\n";
        log += routeToString(bestRoute) + "\n";
        log += QString("Стоимость начального маршрута: %1\n\n").arg(bestCost);
    }
    else
    {
        bestCost = INF;
        log += "Начальную верхнюю границу построить не удалось.\n\n";
    }

    Node root;
    root.id = 1;
    root.matrix = sourceMatrix;
    root.level = 0;
    root.bound = reduceMatrix(root.matrix, &log, "Начальная редукция матрицы");

    log += QString("Нижняя граница корневого узла H0 = %1\n\n").arg(root.bound);

    std::priority_queue<Node, std::vector<Node>, CompareNode> queue;
    queue.push(root);

    int createdNodes = 1;
    int expandedNodes = 0;

    while (!queue.empty())
    {
        Node current = queue.top();
        queue.pop();

        if (current.bound >= bestCost)
        {
            log += QString("Узел №%1 отсечен, так как его нижняя граница %2 >= текущей верхней границы %3.\n\n")
                       .arg(current.id)
                       .arg(current.bound)
                       .arg(bestCost);
            continue;
        }

        if (current.edges.size() == n)
        {
            QVector<int> route = buildRouteFromEdges(current.edges, n);
            int cost = routeCost(sourceMatrix, route);

            if (!route.isEmpty() && cost < bestCost)
            {
                bestCost = cost;
                bestRoute = route;

                log += QString("Найден новый лучший маршрут в узле №%1:\n").arg(current.id);
                log += routeToString(bestRoute) + "\n";
                log += QString("Стоимость маршрута: %1\n\n").arg(bestCost);
            }

            continue;
        }

        ZeroChoice choice = chooseZero(current.matrix);

        if (choice.row == -1 || choice.col == -1)
            continue;

        ++expandedNodes;

        log += QString("Узел №%1.\n").arg(current.id);
        log += QString("Текущая нижняя граница: %1\n").arg(current.bound);
        log += "Выбранные ребра: " + edgesToString(current.edges) + "\n";
        log += QString("Выбран ноль %1 с оценкой %2.\n\n")
                   .arg(edgeToString(choice.row, choice.col))
                   .arg(choice.penalty);

        // Ветвь 1: исключаем выбранное ребро
        Node excludeNode;
        excludeNode.id = ++createdNodes;
        excludeNode.matrix = current.matrix;
        excludeNode.edges = current.edges;
        excludeNode.level = current.level;
        excludeNode.matrix[choice.row][choice.col] = INF;

        QString excludeLog;
        int excludeAdd = reduceMatrix(excludeNode.matrix,
                                      &excludeLog,
                                      QString("Ветвь 1: исключаем ребро %1")
                                          .arg(edgeToString(choice.row, choice.col)));

        excludeNode.bound = current.bound + excludeAdd;

        log += excludeLog;
        log += QString("Нижняя граница ветви без ребра %1: %2\n\n")
                   .arg(edgeToString(choice.row, choice.col))
                   .arg(excludeNode.bound);

        if (excludeNode.bound < bestCost)
        {
            queue.push(excludeNode);
        }
        else
        {
            log += QString("Ветвь без ребра %1 отсечена.\n\n")
                       .arg(edgeToString(choice.row, choice.col));
        }

        // Ветвь 2: включаем выбранное ребро
        if (edgeCompatible(current.edges, choice.row, choice.col, n))
        {
            Node includeNode;
            includeNode.id = ++createdNodes;
            includeNode.matrix = current.matrix;
            includeNode.edges = current.edges;
            includeNode.edges.append(qMakePair(choice.row, choice.col));
            includeNode.level = current.level + 1;

            for (int j = 0; j < n; ++j)
                includeNode.matrix[choice.row][j] = INF;

            for (int i = 0; i < n; ++i)
                includeNode.matrix[i][choice.col] = INF;

            includeNode.matrix[choice.col][choice.row] = INF;

            forbidPrematureReturns(includeNode.matrix, includeNode.edges);

            QString includeLog;
            int includeAdd = reduceMatrix(includeNode.matrix,
                                          &includeLog,
                                          QString("Ветвь 2: включаем ребро %1")
                                              .arg(edgeToString(choice.row, choice.col)));

            includeNode.bound = current.bound + includeAdd;

            log += includeLog;
            log += "Ребра после включения: " + edgesToString(includeNode.edges) + "\n";
            log += QString("Нижняя граница ветви с ребром %1: %2\n\n")
                       .arg(edgeToString(choice.row, choice.col))
                       .arg(includeNode.bound);

            if (includeNode.edges.size() == n)
            {
                QVector<int> route = buildRouteFromEdges(includeNode.edges, n);
                int cost = routeCost(sourceMatrix, route);

                if (!route.isEmpty() && cost < bestCost)
                {
                    bestCost = cost;
                    bestRoute = route;

                    log += "Получен полный гамильтонов цикл:\n";
                    log += routeToString(bestRoute) + "\n";
                    log += QString("Стоимость маршрута: %1\n\n").arg(bestCost);
                }
            }

            if (includeNode.bound < bestCost)
            {
                queue.push(includeNode);
            }
            else
            {
                log += QString("Ветвь с ребром %1 отсечена.\n\n")
                           .arg(edgeToString(choice.row, choice.col));
            }
        }
        else
        {
            log += QString("Ребро %1 не включается, так как оно нарушает условия маршрута или образует преждевременный цикл.\n\n")
                       .arg(edgeToString(choice.row, choice.col));
        }
    }

    result.route = bestRoute;
    result.cost = bestCost;

    for (int i = 0; i + 1 < bestRoute.size(); ++i)
        result.routeEdges.append(qMakePair(bestRoute[i], bestRoute[i + 1]));

    log += "Итоговое решение:\n";
    log += "Оптимальный маршрут: " + routeToString(bestRoute) + "\n";
    log += QString("Минимальная стоимость маршрута: %1\n").arg(bestCost);
    log += QString("Количество раскрытых узлов: %1\n").arg(expandedNodes);

    result.stepsText = log;

    return result;
}