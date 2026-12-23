#include "GraphLayout.h"
#include "monitor.h"

namespace GraphLayout {

struct FixedSpot {
    const char *id;
    double x;
    double y;
};

static const FixedSpot FIXED[] = {
    {"core-router",   0.50, 0.09},
    {"edge-switch-1", 0.30, 0.31},
    {"edge-switch-2", 0.70, 0.31},
    {"ws-01",         0.05, 0.50},
    {"ws-02",         0.16, 0.50},
    {"ws-03",         0.27, 0.50},
    {"ws-04",         0.72, 0.50},
    {"ws-05",         0.83, 0.50},
    {"ws-06",         0.94, 0.50},
    {"admin-pc",      0.08, 0.68},
    {"web-server",    0.43, 0.60},
    {"db-server",     0.57, 0.60},
    {"file-server",   0.80, 0.77},
    {"mail-server",   0.24, 0.77},
    {"dns-server",    0.40, 0.88},
    {"backup-server", 0.60, 0.88}
};
static const int FIXED_COUNT = sizeof(FIXED) / sizeof(FIXED[0]);

bool hasFixedPosition(const std::string &id) {
    for (int i = 0; i < FIXED_COUNT; i++)
        if (id == FIXED[i].id) return true;
    return false;
}

QPointF normalizedPosition(int index, const std::string &id, int type, int totalDevices) {
    Q_UNUSED(type);
    for (int i = 0; i < FIXED_COUNT; i++)
        if (id == FIXED[i].id) return QPointF(FIXED[i].x, FIXED[i].y);

    // Extra devices added at runtime: arrange them along the lower middle band.
    int extras = 0;
    for (int i = 0; i < deviceCount; i++)
        if (!hasFixedPosition(devices[i].id)) extras++;
    if (extras < 1) extras = 1;
    int slot = 0;
    for (int i = 0; i < index && i < deviceCount; i++)
        if (!hasFixedPosition(devices[i].id)) slot++;
    double x = 0.30 + 0.40 * ((slot + 0.5) / extras);
    double y = 0.70 + 0.10 * (slot % 2);
    Q_UNUSED(totalDevices);
    return QPointF(x, y);
}

QVector<QPointF> positionsForDevices() {
    QVector<QPointF> out;
    out.reserve(deviceCount);
    for (int i = 0; i < deviceCount; i++)
        out.append(normalizedPosition(i, devices[i].id, devices[i].type, deviceCount));
    return out;
}

} // namespace GraphLayout
