#include "graphwidget.h"
#include "tspsolver.h"

#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QtMath>
#include <algorithm>

GraphWidget::GraphWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(500, 420);
}

void GraphWidget::setMatrix(const QVector<QVector<int>>& matrix)
{
    matrix_ = matrix;
    update();
}

void GraphWidget::setRoute(const QVector<int>& route)
{
    route_ = route;
    update();
}

QVector<QPointF> GraphWidget::buildPoints() const
{
    QVector<QPointF> points;

    int n = matrix_.size();

    if (n == 0)
        return points;

    QRectF area = rect().adjusted(45, 45, -45, -45);

    QPointF center = area.center();

    double radius = std::min(area.width(), area.height()) / 2.0;
    const double pi = 3.14159265358979323846;

    for (int i = 0; i < n; ++i)
    {
        double angle = -pi / 2.0 + 2.0 * pi * i / n;

        double x = center.x() + radius * qCos(angle);
        double y = center.y() + radius * qSin(angle);

        points.append(QPointF(x, y));
    }

    return points;
}

void GraphWidget::drawArrow(QPainter& painter, const QPointF& from, const QPointF& to)
{
    QLineF line(from, to);

    if (line.length() < 1.0)
        return;

    painter.drawLine(line);

    const double arrowSize = 12.0;
    const double pi = 3.14159265358979323846;

    double angle = std::atan2(to.y() - from.y(), to.x() - from.x());

    QPointF arrowP1 = to - QPointF(qCos(angle - pi / 6.0) * arrowSize,
                                   qSin(angle - pi / 6.0) * arrowSize);

    QPointF arrowP2 = to - QPointF(qCos(angle + pi / 6.0) * arrowSize,
                                   qSin(angle + pi / 6.0) * arrowSize);

    QPolygonF arrowHead;
    arrowHead << to << arrowP1 << arrowP2;

    painter.drawPolygon(arrowHead);
}

void GraphWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.fillRect(rect(), QColor(250, 250, 250));

    int n = matrix_.size();

    if (n == 0)
        return;

    QVector<QPointF> points = buildPoints();

    painter.setFont(QFont("Arial", 9));

    // Рисуем все ребра графа
    painter.setPen(QPen(QColor(190, 190, 190), 1));

    for (int i = 0; i < n; ++i)
    {
        for (int j = i + 1; j < n; ++j)
        {
            if (matrix_[i][j] >= TspSolver::INF / 2)
                continue;

            painter.drawLine(points[i], points[j]);

            QPointF mid = (points[i] + points[j]) / 2.0;

            painter.setPen(QPen(QColor(90, 90, 90), 1));
            painter.drawText(mid + QPointF(4, -4), QString::number(matrix_[i][j]));
            painter.setPen(QPen(QColor(190, 190, 190), 1));
        }
    }

    // Рисуем оптимальный маршрут
    if (route_.size() > 1)
    {
        painter.setPen(QPen(QColor(220, 40, 40), 4));
        painter.setBrush(QBrush(QColor(220, 40, 40)));

        for (int i = 0; i + 1 < route_.size(); ++i)
        {
            int from = route_[i];
            int to = route_[i + 1];

            QPointF p1 = points[from];
            QPointF p2 = points[to];

            QLineF line(p1, p2);

            if (line.length() > 42.0)
            {
                line.setLength(line.length() - 22.0);
                QLineF startLine(p2, p1);
                startLine.setLength(startLine.length() - 22.0);

                drawArrow(painter, startLine.p2(), line.p2());
            }
            else
            {
                drawArrow(painter, p1, p2);
            }
        }
    }

    // Рисуем вершины поверх ребер
    for (int i = 0; i < n; ++i)
    {
        QRectF circle(points[i].x() - 20, points[i].y() - 20, 40, 40);

        painter.setPen(QPen(Qt::black, 2));
        painter.setBrush(QBrush(Qt::white));
        painter.drawEllipse(circle);

        painter.setPen(Qt::black);
        painter.setFont(QFont("Arial", 10, QFont::Bold));
        painter.drawText(circle, Qt::AlignCenter, QString("A%1").arg(i + 1));
    }
}