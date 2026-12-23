#ifndef GRAPH_LAYOUT_H
#define GRAPH_LAYOUT_H

#include <QPointF>
#include <QVector>
#include <string>

// Normalized node positions (0..1) shared by TopologyMap and TraceCanvas.
namespace GraphLayout {

QPointF normalizedPosition(int index, const std::string &id, int type, int totalDevices);
QVector<QPointF> positionsForDevices();   // one entry per device index in devices[]
bool hasFixedPosition(const std::string &id);

} // namespace GraphLayout

#endif // GRAPH_LAYOUT_H
