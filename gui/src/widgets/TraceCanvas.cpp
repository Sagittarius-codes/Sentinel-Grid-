#include "TraceCanvas.h"
#include "UiCommon.h"

#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

static QColor actionColor(const QString &action) {
    if (action == "compare") return QColor("#fbbf24");
    if (action == "swap" || action == "rotate") return QColor("#fb7185");
    if (action == "relax") return QColor("#a78bfa");
    if (action == "select" || action == "pop" || action == "remove" || action == "delete") return QColor("#f87171");
    if (action == "found" || action == "match" || action == "foundEntry" || action == "newKey") return QColor("#34d399");
    if (action == "notFound" || action == "empty" || action == "prune" || action == "suppressed") return QColor("#fb923c");
    if (action == "insert" || action == "push" || action == "enqueue" || action == "new" || action == "newNode" ||
        action == "newEntry")
        return QColor("#38bdf8");
    if (action == "visit" || action == "discover") return QColor("#22d3ee");
    if (action == "dequeue" || action == "pop" || action == "place" || action == "write" || action == "found")
        return QColor("#34d399");
    return QColor("#60a5fa");
}

TraceCanvas::TraceCanvas(QWidget *parent) : QWidget(parent) {
    setMinimumHeight(300);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void TraceCanvas::setSession(const TraceSession &session) {
    session_ = session;
    hasSession_ = true;
    step_ = 0;
    playing_ = false;
    update();
}

void TraceCanvas::clearSession() {
    hasSession_ = false;
    session_ = TraceSession();
    step_ = 0;
    playing_ = false;
    update();
}

void TraceCanvas::setStep(int step) {
    if (!hasSession_) return;
    const int n = (int)session_.steps.size();
    if (n <= 0) { step_ = 0; update(); return; }
    if (step < 0) step = 0;
    if (step >= n) step = n - 1;
    if (step_ != step) {
        step_ = step;
        update();
    }
}

void TraceCanvas::setPlaying(bool playing) {
    playing_ = playing;
    update();
}

QSize TraceCanvas::sizeHint() const {
    return QSize(820, 420);
}

QSize TraceCanvas::minimumSizeHint() const {
    return QSize(360, 290);
}

void TraceCanvas::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF canvas = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QLinearGradient bg(canvas.topLeft(), canvas.bottomRight());
    bg.setColorAt(0.0, QColor("#0b1526"));
    bg.setColorAt(1.0, QColor("#060d1a"));
    p.setPen(QPen(QColor("#1a2944"), 1));
    p.setBrush(bg);
    p.drawRoundedRect(canvas, 14, 14);

    if (!hasSession_ || session_.steps.empty()) {
        p.setFont(QFont(Ui::sansFamily(), 11, QFont::DemiBold));
        p.setPen(QColor("#b7c8e0"));
        p.drawText(QRectF(0, height() / 2.0 - 32, width(), 24), Qt::AlignCenter,
                   "Select a recorded operation to replay");
        p.setFont(QFont(Ui::sansFamily(), 9));
        p.setPen(Ui::Color::muted());
        p.drawText(QRectF(20, height() / 2.0 - 4, width() - 40, 44), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
                   "Run a traversal, lookup, sort, heap or trie operation from any page.\n"
                   "Every step recorded by the trace sink can be replayed here.");
        // Decorative chain of nodes.
        int cy = height() / 2 + 68;
        for (int i = 0; i < 5; i++) {
            QPointF pt(width() / 2.0 - 80 + i * 40, cy);
            if (i < 4) {
                p.setPen(QPen(QColor("#22375a"), 1.4));
                p.drawLine(pt, pt + QPointF(40, 0));
            }
            p.setPen(QPen(i == 2 ? QColor("#38bdf8") : QColor("#2c446a"), 1.4));
            p.setBrush(i == 2 ? QColor(56, 189, 248, 40) : QColor("#0d1b31"));
            p.drawEllipse(pt, 5, 5);
        }
        return;
    }

    const int n = (int)session_.steps.size();
    if (step_ >= n) step_ = n - 1;
    if (step_ < 0) step_ = 0;
    const TraceRecord &cur = session_.steps[step_];
    const QColor curColor = actionColor(QString::fromStdString(cur.action));

    // ---- header ------------------------------------------------------------
    p.setFont(QFont(Ui::monoFamily(), 12, QFont::Bold));
    p.setPen(Ui::Color::text());
    p.drawText(QRectF(20, 12, width() - 180, 26), Qt::AlignVCenter | Qt::AlignLeft, session_.title());

    // Replay badge.
    QString badge = playing_ ? QStringLiteral("● REPLAYING") : QStringLiteral("TRACE REPLAY");
    QFont badgeFont(Ui::sansFamily(), 7, QFont::DemiBold);
    QFontMetrics bfm(badgeFont);
    int bw = bfm.horizontalAdvance(badge) + 18;
    QRectF badgeRect(width() - bw - 20, 15, bw, 20);
    p.setPen(Qt::NoPen);
    p.setBrush(playing_ ? QColor(8, 78, 65) : QColor("#12233d"));
    p.drawRoundedRect(badgeRect, 10, 10);
    p.setFont(badgeFont);
    p.setPen(playing_ ? QColor("#6ee7b7") : QColor("#8fb3d9"));
    p.drawText(badgeRect, Qt::AlignCenter, badge);

    // Step counter + progress line.
    p.setFont(QFont(Ui::monoFamily(), 8));
    p.setPen(QColor("#8ba3c2"));
    p.drawText(QRectF(20, 38, width() - 40, 18), Qt::AlignVCenter | Qt::AlignRight,
               QString("step %1 / %2").arg(step_ + 1).arg(n));
    QRectF track(20, 58, width() - 40, 4);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#15243e"));
    p.drawRoundedRect(track, 2, 2);
    double frac = n > 1 ? (double)step_ / (double)(n - 1) : 1.0;
    QRectF fill(track.left(), track.top(), qMax<qreal>(5.0, track.width() * frac), track.height());
    p.setBrush(QColor("#38bdf8"));
    p.drawRoundedRect(fill, 2, 2);

    // ---- active step hero ---------------------------------------------------
    QRectF hero(18, 74, width() - 36, 92);
    p.setPen(QPen(QColor(curColor.red(), curColor.green(), curColor.blue(), 120), 1));
    p.setBrush(QColor("#0d1a30"));
    p.drawRoundedRect(hero, 10, 10);
    // Colored left accent bar.
    p.setPen(Qt::NoPen);
    p.setBrush(curColor);
    p.drawRoundedRect(QRectF(hero.left() + 8, hero.top() + 12, 4, hero.height() - 24), 2, 2);

    QFont actionFont(Ui::monoFamily(), 9, QFont::Bold);
    p.setFont(actionFont);
    p.setPen(curColor);
    p.drawText(QRectF(hero.left() + 22, hero.top() + 10, hero.width() - 240, 18),
               Qt::AlignVCenter | Qt::AlignLeft, QString::fromStdString(cur.action).toUpper());

    QFont labelFont(Ui::monoFamily(), 11, QFont::DemiBold);
    p.setFont(labelFont);
    p.setPen(QColor("#f1f7ff"));
    QRectF labelRect(hero.left() + 22, hero.top() + 32, hero.width() - 250, 48);
    QString label = QString::fromStdString(cur.label);
    if (label.trimmed().isEmpty()) label = QStringLiteral("(no label)");
    p.drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextWordWrap, label);

    // Value chips on the right of the hero.
    auto drawChip = [&](const QRectF &r, const QString &cap, const QString &val) {
        p.setPen(QPen(QColor("#22385c"), 1));
        p.setBrush(QColor("#0a1426"));
        p.drawRoundedRect(r, 8, 8);
        p.setFont(QFont(Ui::sansFamily(), 6, QFont::DemiBold));
        p.setPen(QColor("#6f88a8"));
        p.drawText(QRectF(r.left() + 8, r.top() + 6, r.width() - 16, 12), Qt::AlignLeft | Qt::AlignVCenter, cap);
        p.setFont(QFont(Ui::monoFamily(), 12, QFont::Bold));
        p.setPen(QColor("#e8f4ff"));
        p.drawText(QRectF(r.left() + 8, r.top() + 22, r.width() - 16, r.height() - 28),
                   Qt::AlignLeft | Qt::AlignVCenter, val);
    };
    double chipW = 86.0;
    QRectF chipIdx(hero.right() - 2 * chipW - 22, hero.top() + 14, chipW, 64);
    QRectF chipVal(hero.right() - chipW - 12, hero.top() + 14, chipW, 64);
    drawChip(chipIdx, "INDEX / POSITION", QString::number(cur.index));
    drawChip(chipVal, "VALUE / DEPTH", QString::number(cur.value));

    // ---- wrapped step cards -------------------------------------------------
    QRectF area(18, 178, width() - 36, height() - 178 - 14);
    if (area.height() < 48) return;

    const double gap = 8.0;
    const double cardH = qBound(44.0, area.height() / 3.0 - gap, 58.0);
    const double cardW = 148.0;
    int cols = qMax(1, (int)((area.width() + gap) / (cardW + gap)));
    int rows = qMax(1, (int)((area.height() + gap) / (cardH + gap)));
    int perPage = cols * rows;
    int page = step_ / perPage;
    int start = page * perPage;
    int end = qMin(n, start + perPage);
    int pages = (n + perPage - 1) / perPage;

    for (int idx = start; idx < end; idx++) {
        int local = idx - start;
        int col = local % cols;
        int row = local / cols;
        double x = area.left() + col * (cardW + gap);
        double y = area.top() + row * (cardH + gap);
        QRectF card(x, y, cardW, cardH);

        const TraceRecord &rec = session_.steps[idx];
        QColor c = actionColor(QString::fromStdString(rec.action));
        bool isCurrent = idx == step_;
        bool passed = idx < step_;

        QColor fill = isCurrent ? QColor(c.red(), c.green(), c.blue(), 42)
                                : (passed ? QColor("#0d1b31") : QColor("#0a1324"));
        QColor border = isCurrent ? c : (passed ? QColor("#1d3354") : QColor("#14233b"));
        p.setPen(QPen(border, isCurrent ? 1.8 : 1.0));
        p.setBrush(fill);
        p.drawRoundedRect(card, 8, 8);

        // Step number.
        p.setFont(QFont(Ui::monoFamily(), 7, QFont::Bold));
        p.setPen(isCurrent ? QColor("#e8f6ff") : QColor("#6883a8"));
        p.drawText(QRectF(card.right() - 34, card.top() + 5, 26, 12), Qt::AlignRight | Qt::AlignVCenter,
                   QString("#%1").arg(idx + 1));

        // Action name.
        p.setFont(QFont(Ui::monoFamily(), 7, QFont::Bold));
        p.setPen(isCurrent ? c.lighter(125) : (passed ? c.darker(115) : c.darker(150)));
        p.drawText(QRectF(card.left() + 8, card.top() + 5, card.width() - 42, 12),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::fromStdString(rec.action));

        // Label + values.
        QString line = QString::fromStdString(rec.label);
        if (line.trimmed().isEmpty()) line = QStringLiteral("(no label)");
        p.setFont(QFont(Ui::monoFamily(), 7));
        p.setPen(isCurrent ? QColor("#f1f7ff") : (passed ? QColor("#a9bdd9") : QColor("#7389a8")));
        QFontMetrics fm(p.font());
        QString shown = fm.elidedText(line, Qt::ElideRight, (int)card.width() - 16);
        p.drawText(QRectF(card.left() + 8, card.top() + 19, card.width() - 16, 14),
                   Qt::AlignLeft | Qt::AlignVCenter, shown);
        p.setFont(QFont(Ui::monoFamily(), 7));
        p.setPen(isCurrent ? QColor("#9ed8ff") : QColor("#5f789b"));
        p.drawText(QRectF(card.left() + 8, card.top() + 34, card.width() - 16, 12),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString("idx %1  ·  val %2").arg(rec.index).arg(rec.value));

        if (isCurrent) {
            // Small play-head triangle on the active card.
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            QPolygonF tri;
            tri << QPointF(card.right() - 11, card.bottom() - 12)
                << QPointF(card.right() - 5, card.bottom() - 8)
                << QPointF(card.right() - 11, card.bottom() - 4);
            p.drawPolygon(tri);
        }
    }

    // Page indicator.
    if (pages > 1) {
        p.setFont(QFont(Ui::monoFamily(), 7));
        p.setPen(QColor("#6c86a8"));
        p.drawText(QRectF(area.left(), area.bottom() - 2, area.width(), 14), Qt::AlignRight | Qt::AlignBottom,
                   QString("page %1 / %2").arg(page + 1).arg(pages));
    }
}
