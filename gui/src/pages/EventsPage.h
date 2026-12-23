#ifndef EVENTS_PAGE_H
#define EVENTS_PAGE_H

#include <QWidget>
#include "UiCommon.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

// Module 2 in the GUI: generate/process the 1,200-event stream, search via the
// hash table / linear search / binary search + scans, and inspect the indexes.
class EventsPage : public QWidget {
public:
    explicit EventsPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    enum Mode { AllEvents, ById, ByIp, Filtered };

    void setView(const QVector<int> &indices, const QString &title);
    void showAll();
    void showFiltered(bool announce);
    void showId(int id, bool announce);
    void showIp(const QString &ip, bool announce);
    void applyMode();
    void removeFromAvl();
    void updateIndexPanel();
    void updateSelectedDetail(int row);

    Ui::AppContext ctx_;
    QTableWidget *table_ = nullptr;
    QLabel *viewLabel_ = nullptr;
    QLabel *queueLabel_ = nullptr;
    QLabel *detailLabel_ = nullptr;
    QLabel *mixLabel_ = nullptr;
    QLabel *statIndexed_ = nullptr;
    QLabel *statQueue_ = nullptr;
    QLabel *statHash_ = nullptr;
    QLabel *statChain_ = nullptr;
    QLabel *statAvl_ = nullptr;
    QLabel *statRoot_ = nullptr;
    QLabel *statTrie_ = nullptr;
    QPlainTextEdit *hashBox_ = nullptr;
    QLineEdit *ipEdit_ = nullptr;
    QSpinBox *idSpin_ = nullptr;
    QComboBox *typeCombo_ = nullptr;
    QComboBox *sevCombo_ = nullptr;
    QComboBox *dayCombo_ = nullptr;
    QVector<int> currentView_;

    Mode mode_ = AllEvents;
    int lastId_ = 0;
    QString lastIp_;
};

#endif // EVENTS_PAGE_H
