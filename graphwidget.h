#ifndef GRAPHWIDGET_H
#define GRAPHWIDGET_H

#include <QWidget>
#include <QVector>

class GraphWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GraphWidget(QWidget* parent = nullptr);

    void setMatrix(const QVector<QVector<int>>& matrix);
    void setRoute(const QVector<int>& route);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVector<QVector<int>> matrix_;
    QVector<int> route_;

    QVector<QPointF> buildPoints() const;
    void drawArrow(QPainter& painter, const QPointF& from, const QPointF& to);
};

#endif // GRAPHWIDGET_H