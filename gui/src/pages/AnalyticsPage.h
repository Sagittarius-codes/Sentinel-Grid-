#ifndef ANALYTICS_PAGE_H
#define ANALYTICS_PAGE_H

#include <QWidget>
#include "UiCommon.h"

class BarChart;
class KpiCard;
class QComboBox;
class QLabel;
class QTableWidget;

// Module 6 in the GUI: aggregated security analytics, max-heap top alert IPs,
// quick-sorted device volumes, hourly / daily charts and report generation.
class AnalyticsPage : public QWidget {
public:
    explicit AnalyticsPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    void writeDaily();
    void writeWeekly();

    Ui::AppContext ctx_;
    QComboBox *dayCombo_ = nullptr;
    QLabel *reportResult_ = nullptr;
    KpiCard *eventsCard_ = nullptr;
    KpiCard *alertsCard_ = nullptr;
    KpiCard *riskCard_ = nullptr;
    KpiCard *avgCard_ = nullptr;
    BarChart *hourlyChart_ = nullptr;
    BarChart *dailyChart_ = nullptr;
    BarChart *ruleChart_ = nullptr;
    QLabel *statusSummary_ = nullptr;
    QTableWidget *topIpsTable_ = nullptr;
    QLabel *topIpsEmpty_ = nullptr;
    QTableWidget *deviceTable_ = nullptr;
};

#endif // ANALYTICS_PAGE_H
