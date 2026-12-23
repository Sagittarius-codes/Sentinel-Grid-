#ifndef ALERTS_PAGE_H
#define ALERTS_PAGE_H

#include <QVector>
#include <QWidget>
#include "UiCommon.h"

class IncidentCard;
class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;

// Module 4 in the GUI: min-heap priority queue, alert table, incident card,
// status workflow buttons, undo, history stack and escalation notifications.
class AlertsPage : public QWidget {
public:
    explicit AlertsPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    void fillTable();
    void updateHeader();
    void updateHistory();
    void updateCard();
    void onSelectionChanged();
    void selectAlertRow(int alertId);
    int selectedAlertIndex() const;
    void peekNext();
    void processNext();
    void undoLast();
    void changeStatus(int newStatus);
    void showEscalations();

    Ui::AppContext ctx_;
    QTableWidget *table_ = nullptr;
    QComboBox *statusFilter_ = nullptr;
    QComboBox *sevFilter_ = nullptr;
    QCheckBox *prioritySort_ = nullptr;
    IncidentCard *card_ = nullptr;
    QListWidget *historyList_ = nullptr;
    QLabel *historyTitle_ = nullptr;
    QLabel *summaryLabel_ = nullptr;
    QLabel *escalationSummary_ = nullptr;
    QPushButton *btnInvestigating_ = nullptr;
    QPushButton *btnResolved_ = nullptr;
    QPushButton *btnFalsePositive_ = nullptr;
    QPushButton *btnReopen_ = nullptr;
    QVector<int> rowToAlert_;
    int selectedAlertId_ = -1;
};

#endif // ALERTS_PAGE_H
