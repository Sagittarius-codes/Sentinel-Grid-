#ifndef BARCHART_H
#define BARCHART_H

#include <QColor>
#include <QStringList>
#include <QVector>
#include <QWidget>

// Lightweight custom-painted bar chart used by Analytics and Dashboard pages.
class BarChart : public QWidget {
public:
    enum Orientation { Vertical, Horizontal };

    explicit BarChart(QWidget *parent = nullptr);

    void setTitle(const QString &title);
    void setData(const QStringList &labels, const QVector<int> &values,
                 const QColor &color, Orientation orientation = Vertical);
    void setAccent(const QColor &color);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString title_;
    QStringList labels_;
    QVector<int> values_;
    QColor color_ = QColor("#38bdf8");
    Orientation orientation_ = Vertical;
    void paintVertical(QPainter &p, const QRectF &area);
    void paintHorizontal(QPainter &p, const QRectF &area);
};

#endif // BARCHART_H
