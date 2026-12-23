#include "BarChart.h"
#include "UiCommon.h"

#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>

BarChart::BarChart(QWidget *parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumHeight(180);
}

void BarChart::setTitle(const QString &title) {
    title_ = title;
    update();
}

void BarChart::setAccent(const QColor &color) {
    color_ = color;
    update();
}

void BarChart::setData(const QStringList &labels, const QVector<int> &values,
                       const QColor &color, Orientation orientation) {
    labels_ = labels;
    values_ = values;
    color_ = color;
    orientation_ = orientation;
    update();
}

QSize BarChart::sizeHint() const {
    return QSize(520, orientation_ == Vertical ? 230 : 300);
}

QSize BarChart::minimumSizeHint() const {
    return QSize(280, orientation_ == Vertical ? 170 : 190);
}

void BarChart::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int titleHeight = title_.isEmpty() ? 0 : 26;
    if (!title_.isEmpty()) {
        p.setFont(QFont(Ui::sansFamily(), 10, QFont::DemiBold));
        p.setPen(Ui::Color::text());
        p.drawText(QRectF(0, 0, width(), titleHeight), Qt::AlignVCenter | Qt::AlignLeft, title_);
    }

    QRectF area(4, titleHeight + 2, width() - 8, height() - titleHeight - 6);
    if (area.height() < 20 || area.width() < 40) return;

    if (values_.isEmpty()) {
        p.setPen(Ui::Color::muted());
        p.setFont(QFont(Ui::sansFamily(), 9));
        p.drawText(area, Qt::AlignCenter, "No data yet");
        return;
    }

    if (orientation_ == Vertical) paintVertical(p, area);
    else paintHorizontal(p, area);
}

void BarChart::paintVertical(QPainter &p, const QRectF &area) {
    int n = qMin(labels_.size(), values_.size());
    if (n <= 0) return;
    int maxValue = 1;
    for (int i = 0; i < n; i++) maxValue = qMax(maxValue, values_[i]);

    const qreal labelH = 20;
    QRectF plot(area.left(), area.top() + 8, area.width(), area.height() - labelH - 12);
    if (plot.height() < 12) return;

    // Horizontal guide lines.
    p.setPen(QPen(QColor(38, 60, 92, 110), 1, Qt::DotLine));
    for (int g = 1; g <= 3; g++) {
        qreal y = plot.bottom() - plot.height() * g / 4.0;
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
    }
    p.setPen(QPen(QColor(38, 60, 92, 170), 1));
    p.drawLine(plot.bottomLeft(), plot.bottomRight());

    qreal slot = plot.width() / n;
    qreal barW = qBound<qreal>(3.0, slot * 0.62, 22.0);
    QFont valueFont(Ui::monoFamily(), 7);
    QFont labelFont(Ui::monoFamily(), 7);
    p.setFont(valueFont);

    for (int i = 0; i < n; i++) {
        qreal h = maxValue > 0 ? plot.height() * (double)values_[i] / maxValue : 0;
        QRectF bar(plot.left() + slot * i + (slot - barW) / 2.0, plot.bottom() - h, barW, h);
        QLinearGradient grad(bar.topLeft(), bar.bottomLeft());
        QColor top = color_.lighter(115);
        QColor bottom = color_.darker(150);
        grad.setColorAt(0, top);
        grad.setColorAt(1, bottom);
        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        if (h > 0.5) p.drawRoundedRect(bar, qMin<qreal>(3.0, barW / 2.0), qMin<qreal>(3.0, barW / 2.0));

        // Value labels on non-empty bars if space allows.
        if (slot >= 16 && values_[i] > 0) {
            p.setFont(valueFont);
            p.setPen(Ui::Color::muted());
            p.drawText(QRectF(plot.left() + slot * i, plot.bottom() - h - 14, slot, 12),
                       Qt::AlignHCenter | Qt::AlignBottom, QString::number(values_[i]));
        }

        // X labels: every label when few, or every 3rd for 24 hours.
        if (n <= 12 || i % 3 == 0) {
            p.setFont(labelFont);
            p.setPen(Ui::Color::muted());
            p.drawText(QRectF(plot.left() + slot * i, plot.bottom() + 3, slot, labelH - 2),
                       Qt::AlignHCenter | Qt::AlignTop, labels_[i]);
        }
    }
}

void BarChart::paintHorizontal(QPainter &p, const QRectF &area) {
    int n = qMin(labels_.size(), values_.size());
    if (n <= 0) return;
    int maxValue = 1;
    for (int i = 0; i < n; i++) maxValue = qMax(maxValue, values_[i]);

    QFont labelFont(Ui::sansFamily(), 9);
    QFont valueFont(Ui::monoFamily(), 8);
    QFontMetrics fmLabel(labelFont);
    int labelWidth = 0;
    for (int i = 0; i < n; i++) labelWidth = qMax(labelWidth, fmLabel.horizontalAdvance(labels_[i]));
    labelWidth = qBound(60, labelWidth + 10, qMin(150, (int)(area.width() * 0.36)));

    qreal rowH = area.height() / n;
    qreal barH = qBound<qreal>(6.0, rowH * 0.52, 16.0);
    QRectF plot(area.left() + labelWidth, area.top(), area.width() - labelWidth - 42, area.height());

    for (int i = 0; i < n; i++) {
        qreal centerY = area.top() + rowH * (i + 0.5);
        // Label
        p.setFont(labelFont);
        p.setPen(i < 3 ? Ui::Color::text() : Ui::Color::muted());
        QString shown = labels_[i];
        QFontMetrics fm(labelFont);
        if (fm.horizontalAdvance(shown) > labelWidth - 6)
            shown = fm.elidedText(shown, Qt::ElideRight, labelWidth - 6);
        p.drawText(QRectF(area.left(), centerY - rowH / 2.0, labelWidth - 8, rowH),
                   Qt::AlignVCenter | Qt::AlignLeft, shown);

        // Track
        QRectF track(plot.left(), centerY - barH / 2.0, plot.width(), barH);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(20, 34, 56, 180));
        p.drawRoundedRect(track, barH / 2.0, barH / 2.0);

        // Value bar
        qreal w = plot.width() * (double)values_[i] / maxValue;
        QColor c = i == 0 ? color_ : color_.darker(120 + (i % 3) * 12);
        QRectF bar(plot.left(), centerY - barH / 2.0, qMax<qreal>(w, values_[i] > 0 ? 3.0 : 0.0), barH);
        QLinearGradient grad(bar.topLeft(), bar.topRight());
        grad.setColorAt(0, c.darker(125));
        grad.setColorAt(1, c.lighter(115));
        p.setBrush(grad);
        p.drawRoundedRect(bar, barH / 2.0, barH / 2.0);

        // Value
        p.setFont(valueFont);
        p.setPen(Ui::Color::text());
        p.drawText(QRectF(plot.right() + 6, centerY - rowH / 2.0, 36, rowH),
                   Qt::AlignVCenter | Qt::AlignRight, QString::number(values_[i]));
    }
}
