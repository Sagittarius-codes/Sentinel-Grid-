#ifndef DISPLAYS_PAGE_H
#define DISPLAYS_PAGE_H

#include <QWidget>
#include <vector>
#include "UiCommon.h"
#include "TraceCollector.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSlider;
class QTableWidget;
class QTimer;
class TraceCanvas;

// "Displays": replays recorded data-structure operations step by step.
// The TraceCollector sinks every trace() call from the core; this page lists
// sessions (one per operation), draws the active step on TraceCanvas and keeps
// a step-by-step table with replay controls.
class DisplaysPage : public QWidget {
public:
    explicit DisplaysPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    QString sessionKey(const TraceSession &s) const;
    void rebuildSessionList();
    void selectSession(int index, bool resetStep);
    void populateSteps();
    void setStepIndex(int index);
    void updateStepUi();
    void togglePlay();
    void stopPlay();
    void advanceReplay();
    void onSliderMoved(int pos);
    void onStepRowClicked(int row);
    void applySpeed();
    void clearRecordings();
    void syncRecordingCheck();

    Ui::AppContext ctx_;
    std::vector<TraceSession> sessions_;
    QStringList keys_;
    QVector<int> rowToSession_;
    QVector<int> visibleSessions_;

    QListWidget *sessionList_ = nullptr;
    QComboBox *filterCombo_ = nullptr;
    QCheckBox *recordCheck_ = nullptr;
    QLabel *countLabel_ = nullptr;
    QLabel *sessionTitle_ = nullptr;
    QLabel *sessionDetail_ = nullptr;
    TraceCanvas *canvas_ = nullptr;
    QLabel *stepDetail_ = nullptr;
    QPushButton *playBtn_ = nullptr;
    QPushButton *prevBtn_ = nullptr;
    QPushButton *nextBtn_ = nullptr;
    QSlider *slider_ = nullptr;
    QLabel *stepLabel_ = nullptr;
    QComboBox *speedCombo_ = nullptr;
    QTableWidget *stepsTable_ = nullptr;
    QTimer *timer_ = nullptr;

    int currentIndex_ = -1;
    int currentStep_ = 0;
    bool updatingUi_ = false;
};

#endif // DISPLAYS_PAGE_H
