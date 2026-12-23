#include "TopologyMap.h"
#include "GraphLayout.h"
#include "UiCommon.h"
#include "monitor.h"

#include <QFontMetrics>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

TopologyMap::TopologyMap(QWidget *parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(380);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::ArrowCursor);
}

void TopologyMap::setHighlight(const QVector<int> &nodes, const QVector<QPair<int, int>> &edges,
                               const QString &caption) {
    highlightNodes_ = nodes;
    highlightEdges_ = edges;
    caption_ = caption;
    update();
}

void TopologyMap::clearHighlight() {
    highlightNodes_.clear();
    highlightEdges_.clear();
    caption_.clear();
    update();
}

void TopologyMap::setSelectedDevice(int index) {
    if (selected_ == index) return;
    selected_ = index;
    update();
}

void TopologyMap::setShowLatency(bool on) {
    showLatency_ = on;
    update();
}

QSize TopologyMap::sizeHint() const {
    return QSize(860, 520);
}

QSize TopologyMap::minimumSizeHint() const {
    return QSize(520, 360);
}

TopologyMap::Geometry TopologyMap::computeGeometry() const {
    Geometry g;
    const double w = qMax(200, width());
    const double h = qMax(200, height());
    g.cardW = qBound(74.0, w * 0.098, 98.0);
    g.cardH = 46.0;
    const double marginX = g.cardW / 2.0 + 18.0;
    const double top = 46.0;
    const double bottom = 26.0;
    for (int i = 0; i < deviceCount; i++) {
        QPointF n = GraphLayout::normalizedPosition(i, devices[i].id, devices[i].type, deviceCount);
        double x = marginX + n.x() * (w - 2.0 * marginX);
        double y = top + n.y() * (h - top - bottom);
        g.centers.append(QPointF(x, y));
    }
    return g;
}

int TopologyMap::hitTest(const QPointF &pos, const Geometry &g) const {
    for (int i = deviceCount - 1; i >= 0; i--) {
        if (i >= g.centers.size()) continue;
        QRectF r(g.centers[i].x() - g.cardW / 2.0, g.centers[i].y() - g.cardH / 2.0,
                 g.cardW, g.cardH);
        if (r.contains(pos)) return i;
    }
    return -1;
}

bool TopologyMap::isHighlightNode(int index) const {
    return highlightNodes_.contains(index);
}

bool TopologyMap::isHighlightEdge(int a, int b) const {
    for (int i = 0; i < highlightEdges_.size(); i++) {
        const QPair<int, int> &e = highlightEdges_[i];
        if ((e.first == a && e.second == b) || (e.first == b && e.second == a)) return true;
    }
    return false;
}

int TopologyMap::activeLinkCount(int deviceIndex) const {
    int count = 0;
    for (AdjNode *n = devices[deviceIndex].head; n; n = n->next) count++;
    return count;
}

void TopologyMap::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF canvas = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    // Backdrop.
    QLinearGradient bg(canvas.topLeft(), canvas.bottomRight());
    bg.setColorAt(0.0, QColor("#0b1526"));
    bg.setColorAt(0.55, QColor("#081120"));
    bg.setColorAt(1.0, QColor("#060d1a"));
    p.setPen(QPen(QColor("#1a2944"), 1));
    p.setBrush(bg);
    p.drawRoundedRect(canvas, 14, 14);

    // Dot grid.
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(31, 51, 84, 80));
    for (int x = 22; x < width() - 12; x += 26)
        for (int y = 58; y < height() - 14; y += 26)
            p.drawEllipse(QPointF(x, y), 1.1, 1.1);

    // Caption pill (top-left).
    QFont titleFont(Ui::sansFamily(), 8, QFont::DemiBold);
    p.setFont(titleFont);
    QFontMetrics tfm(titleFont);
    QString cap = caption_.isEmpty() ? QStringLiteral("SIMULATED TOPOLOGY · CLICK A DEVICE") : caption_.toUpper();
    int capW = tfm.horizontalAdvance(cap) + 30;
    QRectF capRect(16, 12, capW, 24);
    p.setPen(Qt::NoPen);
    p.setBrush(caption_.isEmpty() ? QColor(20, 34, 58, 220) : QColor(14, 62, 92, 235));
    p.drawRoundedRect(capRect, 12, 12);
    p.setPen(caption_.isEmpty() ? QColor("#8596b0") : QColor("#7dd3fc"));
    p.drawText(capRect, Qt::AlignCenter, cap);
    if (!caption_.isEmpty()) {
        // Small leading pulse dot.
        p.setPen(Qt::NoPen);
        p.setBrush(Ui::Color::cyan());
        p.drawEllipse(QPointF(27, 24), 2.6, 2.6);
    }

    if (deviceCount == 0) {
        p.setPen(Ui::Color::muted());
        p.setFont(QFont(Ui::sansFamily(), 11));
        p.drawText(rect(), Qt::AlignCenter, "No devices in the topology. Use Add Device to build a network.");
        return;
    }

    const Geometry g = computeGeometry();

    // Links first so nodes sit on top.
    for (int i = 0; i < deviceCount; i++) {
        for (AdjNode *n = devices[i].head; n; n = n->next) {
            if (i >= n->to) continue;
            if (i >= g.centers.size() || n->to >= g.centers.size()) continue;
            int j = n->to;
            bool hl = isHighlightEdge(i, j);
            bool cut = !n->active;
            bool endpointOffline = !devices[i].online || !devices[j].online;
            bool nearSelection = (selected_ == i || selected_ == j || hover_ == i || hover_ == j);

            QPointF a = g.centers[i];
            QPointF b = g.centers[j];
            QPointF mid = (a + b) / 2.0;
            QPen pen;
            if (hl) {
                p.setPen(QPen(QColor(56, 189, 248, 55), 8, Qt::SolidLine, Qt::RoundCap));
                p.drawLine(a, b);
                pen = QPen(QColor("#7dd3fc"), 2.8, Qt::SolidLine, Qt::RoundCap);
            } else if (cut) {
                pen = QPen(QColor("#f87171"), 1.8, Qt::DashLine, Qt::RoundCap);
                pen.setDashPattern({4.0, 4.0});
            } else if (endpointOffline) {
                pen = QPen(QColor("#26364f"), 1.5, Qt::DotLine, Qt::RoundCap);
            } else {
                pen = QPen(nearSelection ? QColor("#3c5f96") : QColor("#29416a"), nearSelection ? 2.0 : 1.5,
                           Qt::SolidLine, Qt::RoundCap);
            }
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);
            p.drawLine(a, b);

            // Latency / state tag appears for highlighted, cut or selected-adjacent links.
            if (showLatency_ && (hl || cut || nearSelection)) {
                QString tag = cut ? QStringLiteral("CUT · %1 ms").arg(n->latency)
                                  : QStringLiteral("%1 ms").arg(n->latency);
                QFont lf(Ui::monoFamily(), 7, cut ? QFont::DemiBold : QFont::Normal);
                QFontMetrics lfm(lf);
                int tw = lfm.horizontalAdvance(tag) + 12;
                QRectF tagRect(mid.x() - tw / 2.0, mid.y() - 9, tw, 17);
                p.setPen(Qt::NoPen);
                if (hl) p.setBrush(QColor("#0c4a6e"));
                else if (cut) p.setBrush(QColor("#4c1420"));
                else p.setBrush(QColor("#0d1a2f"));
                p.drawRoundedRect(tagRect, 8, 8);
                p.setPen(hl ? QColor("#e0f2fe") : (cut ? QColor("#fecdd3") : QColor("#a9bbd6")));
                p.setFont(lf);
                p.drawText(tagRect, Qt::AlignCenter, tag);
            }
        }
    }

    // Nodes.
    for (int i = 0; i < deviceCount; i++) {
        if (i >= g.centers.size()) continue;
        const Device &d = devices[i];
        QColor typeColor = Ui::deviceColor(d.type);
        bool online = d.online;
        bool hl = isHighlightNode(i);
        bool selected = selected_ == i;
        bool hovered = hover_ == i;

        QRectF r(g.centers[i].x() - g.cardW / 2.0, g.centers[i].y() - g.cardH / 2.0,
                 g.cardW, g.cardH);

        if (hl || selected) {
            QColor glow = selected ? QColor(34, 211, 238, 70) : QColor(56, 189, 248, 52);
            p.setPen(QPen(glow, selected ? 8 : 6));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(r.adjusted(-1, -1, 1, 1), 12, 12);
        }

        QColor fill = online ? QColor(typeColor.red(), typeColor.green(), typeColor.blue(), 30)
                             : QColor("#0f1726");
        QColor border = online ? QColor(typeColor.red(), typeColor.green(), typeColor.blue(), 150)
                               : QColor("#37465e");
        if (selected) border = QColor("#22d3ee");
        else if (hl) border = QColor("#7dd3fc");
        else if (hovered) border = typeColor.lighter(125);

        p.setPen(QPen(border, (selected || hl) ? 2.2 : 1.3, online ? Qt::SolidLine : Qt::DashLine));
        p.setBrush(fill);
        p.drawRoundedRect(r, 10, 10);

        // Type marker at the left edge.
        QColor marker = online ? typeColor : QColor("#52627d");
        p.setPen(Qt::NoPen);
        p.setBrush(marker);
        p.drawRoundedRect(QRectF(r.left() + 7, r.top() + 8, 4, g.cardH - 16), 2, 2);

        // Device name.
        QFont nameFont(Ui::sansFamily(), 8, QFont::DemiBold);
        p.setFont(nameFont);
        p.setPen(online ? QColor("#edf5ff") : QColor("#7f8fa8"));
        QRectF nameRect(r.left() + 16, r.top() + 6, r.width() - 30, 17);
        QFontMetrics nfm(nameFont);
        QString shown = nfm.elidedText(QString::fromStdString(d.id), Qt::ElideRight, (int)nameRect.width());
        p.drawText(nameRect, Qt::AlignVCenter | Qt::AlignLeft, shown);

        // Status dot top-right.
        p.setPen(Qt::NoPen);
        p.setBrush(online ? Ui::Color::green() : Ui::Color::red());
        p.drawEllipse(QPointF(r.right() - 11, r.top() + 12), 3.0, 3.0);

        // Second line: IP address, or OFFLINE, plus link count.
        QFont subFont(Ui::monoFamily(), 7);
        p.setFont(subFont);
        p.setPen(online ? QColor("#8ba3c2") : QColor("#f87171"));
        QRectF subRect(r.left() + 16, r.top() + 24, r.width() - 22, 15);
        QString sub = online ? Ui::qs(d.ip) : QStringLiteral("OFFLINE");
        QFontMetrics sfm(subFont);
        p.drawText(subRect, Qt::AlignVCenter | Qt::AlignLeft,
                   sfm.elidedText(sub, Qt::ElideRight, (int)subRect.width()));

        // Link count chip in the lower-right corner.
        QFont countFont(Ui::monoFamily(), 7, QFont::DemiBold);
        p.setFont(countFont);
        p.setPen(QColor("#6f88a8"));
        p.drawText(QRectF(r.right() - 24, r.top() + 24, 18, 15), Qt::AlignVCenter | Qt::AlignRight,
                   QString::number(activeLinkCount(i)));
    }

    // Hover info strip at the bottom.
    if (hover_ >= 0 && hover_ < deviceCount) {
        const Device &d = devices[hover_];
        QString info = QString("%1 · %2 · %3 · %4 · %5 link(s)")
                           .arg(Ui::qs(d.id), Ui::deviceTypeText(d.type), Ui::qs(d.ip),
                                d.online ? QStringLiteral("ONLINE") : QStringLiteral("OFFLINE"))
                           .arg(activeLinkCount(hover_));
        QFont f(Ui::sansFamily(), 8, QFont::Medium);
        QFontMetrics fm(f);
        int tw = qMin(fm.horizontalAdvance(info) + 24, width() - 32);
        QRectF pill(width() - tw - 16, height() - 34, tw, 24);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(12, 23, 42, 235));
        p.drawRoundedRect(pill, 12, 12);
        p.setPen(QColor("#c7d7ee"));
        p.setFont(f);
        p.drawText(pill.adjusted(10, 0, -10, 0), Qt::AlignVCenter | Qt::AlignLeft,
                   fm.elidedText(info, Qt::ElideRight, tw - 20));
    }
}

void TopologyMap::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        const Geometry g = computeGeometry();
        int idx = hitTest(event->position(), g);
        if (idx >= 0) {
            selected_ = idx;
            update();
            if (onDeviceClicked) onDeviceClicked(idx);
        }
    }
    QWidget::mousePressEvent(event);
}

void TopologyMap::mouseMoveEvent(QMouseEvent *event) {
    const Geometry g = computeGeometry();
    int idx = hitTest(event->position(), g);
    if (idx != hover_) {
        hover_ = idx;
        setCursor(hover_ >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void TopologyMap::leaveEvent(QEvent *event) {
    if (hover_ != -1) {
        hover_ = -1;
        setCursor(Qt::ArrowCursor);
        update();
    }
    QWidget::leaveEvent(event);
}
