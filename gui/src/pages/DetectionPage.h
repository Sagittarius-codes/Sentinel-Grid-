#ifndef DETECTION_PAGE_H
#define DETECTION_PAGE_H

#include <QWidget>
#include "UiCommon.h"

class BarChart;
class KpiCard;
class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QSpinBox;
class QTableWidget;

// Module 3 in the GUI: transparent rules with tunable thresholds, the
// suspicious-indicator trie, duplicate suppression and detection results.
class DetectionPage : public QWidget {
public:
    explicit DetectionPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    struct RuleWidgets {
        QCheckBox *enabled = nullptr;
        QSpinBox *threshold = nullptr;
        QSpinBox *window = nullptr;
        QLabel *name = nullptr;
        QLabel *desc = nullptr;
        QLabel *badge = nullptr;
        bool thresholdRule = false;
    };

    void applyRuleChanges();
    void addIndicator();
    void removeIndicator();
    void restoreDefaults();
    void updateSummary();

    Ui::AppContext ctx_;
    RuleWidgets ruleW_[RULE_COUNT];
    QSpinBox *intervalSpin_ = nullptr;
    QListWidget *indicatorList_ = nullptr;
    QLineEdit *indicatorEdit_ = nullptr;
    QLabel *trieStats_ = nullptr;
    QLabel *runSummary_ = nullptr;
    BarChart *severityChart_ = nullptr;
    QTableWidget *ruleResultTable_ = nullptr;
    KpiCard *alertsCard_ = nullptr;
    KpiCard *suppCard_ = nullptr;
    KpiCard *riskCard_ = nullptr;
    KpiCard *queueCard_ = nullptr;
};

#endif // DETECTION_PAGE_H
