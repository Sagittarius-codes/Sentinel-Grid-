#include "StatusBadge.h"
#include "UiCommon.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

StatusBadge::StatusBadge(QWidget *parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
}

void StatusBadge::setStatus(int alertStatus) {
    text_ = Ui::alertStatusText(alertStatus);
    color_ = Ui::statusColor(alertStatus);
    updateGeometry();
    update();
}

void StatusBadge::setText(const QString &text, const QColor &color) {
    text_ = text;
    color_ = color;
    updateGeometry();
    update();
}

QSize StatusBadge::sizeHint() const {
    QFont f(Ui::sansFamily(), 9, QFont::DemiBold);
    QFontMetrics fm(f);
    return QSize(fm.horizontalAdvance(text_) + 34, 24);
}

QSize StatusBadge::minimumSizeHint() const {
    return sizeHint();
}

void StatusBadge::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
    QColor bg = color_;
    bg.setAlpha(34);
    QColor border = color_;
    border.setAlpha(140);

    p.setPen(QPen(border, 1));
    p.setBrush(bg);
    p.drawRoundedRect(r, r.height() / 2.0, r.height() / 2.0);

    // Status dot.
    QColor dot = color_;
    p.setPen(Qt::NoPen);
    p.setBrush(dot);
    p.drawEllipse(QPointF(r.left() + 11, r.center().y()), 3.0, 3.0);

    QFont f(Ui::sansFamily(), 9, QFont::DemiBold);
    p.setFont(f);
    p.setPen(color_.lighter(135));
    QRectF textRect(r.left() + 19, r.top(), r.width() - 25, r.height());
    p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text_);
}
