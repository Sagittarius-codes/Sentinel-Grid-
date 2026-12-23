#ifndef DASHBOARD_PAGE_H
#define DASHBOARD_PAGE_H

#include <QWidget>
#include "UiCommon.h"

class BarChart;
class KpiCard;
class QLabel;
class QTableWidget;

// Landing page: live KPIs, hourly activity, alert severity mix, latest
// high-priority alerts and a compact operational state panel.
class DashboardPage : public QWidget {
public:
    explicit DashboardPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    Ui::AppContext ctx_;
    KpiCard *eventsCard_ = nullptr;
    KpiCard *openCard_ = nullptr;
    KpiCard *riskCard_ = nullptr;
    KpiCard *avgCard_ = nullptr;
    BarChart *hourlyChart_ = nullptr;
    BarChart *severityChart_ = nullptr;
    QLabel *sevLegend_ = nullptr;
    QLabel *stateDevices_ = nullptr;
    QLabel *stateLinks_ = nullptr;
    QLabel *stateQueue_ = nullptr;
    QLabel *stateHash_ = nullptr;
    QLabel *stateAvl_ = nullptr;
    QLabel *stateTrie_ = nullptr;
    QLabel *stateSuppressed_ = nullptr;
    QTableWidget *alertsTable_ = nullptr;
    QLabel *emptyAlerts_ = nullptr;
};

#endif // DASHBOARD_PAGE_H
