#ifndef INVESTIGATION_PAGE_H
#define INVESTIGATION_PAGE_H

#include <QWidget>
#include "UiCommon.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class QTableWidget;

// Module 5 in the GUI: IP activity via hash table, prefix search via trie,
// adjacency list neighbors, Dijkstra path trace, AVL suspicious timeline,
// quick-sorted device volumes and incident reports.
class InvestigationPage : public QWidget {
public:
    explicit InvestigationPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    QWidget *buildIpTab();
    QWidget *buildTrieDeviceTab();
    QWidget *buildTimelineTab();
    QWidget *buildReportsTab();

    void searchIp(const QString &ip, bool announce);
    void searchPrefix(const QString &prefix, bool announce);
    void showNeighbors();
    void tracePath();
    void loadTimeline(bool announce);
    void loadVolumes();
    void generateReport();
    void fillEventTable(QTableWidget *table, const QVector<int> &rows);
    void fillCombos();
    void fillAlertTable(const QString &ip);

    Ui::AppContext ctx_;
    QTabWidget *tabs_ = nullptr;

    // IP activity tab.
    QLineEdit *ipEdit_ = nullptr;
    QLabel *ipSummary_ = nullptr;
    QLabel *ipAlertsTitle_ = nullptr;
    QTableWidget *ipEventsTable_ = nullptr;
    QTableWidget *ipAlertsTable_ = nullptr;

    // Trie & devices tab.
    QLineEdit *prefixEdit_ = nullptr;
    QLabel *trieStats_ = nullptr;
    QLabel *prefixSummary_ = nullptr;
    QListWidget *prefixList_ = nullptr;
    QComboBox *neighborCombo_ = nullptr;
    QComboBox *pathFromCombo_ = nullptr;
    QComboBox *pathToCombo_ = nullptr;
    QPlainTextEdit *deviceOutput_ = nullptr;

    // Timeline tab.
    QLabel *timelineSummary_ = nullptr;
    QTableWidget *timelineTable_ = nullptr;

    // Reports & rankings tab.
    QLabel *volumeSummary_ = nullptr;
    QTableWidget *volumeTable_ = nullptr;
    QLineEdit *reportIpEdit_ = nullptr;
    QLabel *reportResult_ = nullptr;

    QString lastIp_;
    QString lastPrefix_;
    bool hasSearchedIp_ = false;
    bool hasSearchedPrefix_ = false;
    bool timelineLoaded_ = false;
    bool volumesLoaded_ = false;
    bool autoRan_ = false;
};

#endif // INVESTIGATION_PAGE_H
