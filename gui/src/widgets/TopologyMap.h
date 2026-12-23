#ifndef TOPOLOGY_MAP_H
#define TOPOLOGY_MAP_H

#include <QPair>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QWidget>
#include <functional>

// Interactive painted graph of the simulated network. Nodes are device cards,
// links are weighted edges. Offline devices, cut links, selected devices and
// traversal / path highlights are all visualised here.
class TopologyMap : public QWidget {
public:
    explicit TopologyMap(QWidget *parent = nullptr);

    // Nodes and edges to glow (device indices, undirected pairs of indices).
    void setHighlight(const QVector<int> &nodes, const QVector<QPair<int, int>> &edges,
                      const QString &caption = QString());
    void clearHighlight();
    void setSelectedDevice(int index);
    int selectedDevice() const { return selected_; }
    void setShowLatency(bool on);
    std::function<void(int)> onDeviceClicked;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    struct Geometry {
        QVector<QPointF> centers;
        double cardW = 88.0;
        double cardH = 46.0;
    };

    Geometry computeGeometry() const;
    int hitTest(const QPointF &pos, const Geometry &g) const;
    bool isHighlightEdge(int a, int b) const;
    bool isHighlightNode(int index) const;
    int activeLinkCount(int deviceIndex) const;

    QVector<int> highlightNodes_;
    QVector<QPair<int, int>> highlightEdges_;
    QString caption_;
    int selected_ = -1;
    int hover_ = -1;
    bool showLatency_ = true;
};

#endif // TOPOLOGY_MAP_H
