#include "DisplaysPage.h"
#include "widgets/TraceCanvas.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

DisplaysPage::DisplaysPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    // ---- header / capture toolbar -------------------------------------------
    QFrame *bar = Ui::makePanel();
    QHBoxLayout *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(14, 9, 12, 9);
    barLay->setSpacing(9);
    barLay->addWidget(Ui::makeSectionTitle("Displays"));
    QLabel *sub = Ui::makeMuted("Every begin…end block recorded from the core structures becomes a replayable session");
    barLay->addWidget(sub);
    barLay->addStretch(1);

    countLabel_ = Ui::makeMuted("0 sessions");
    filterCombo_ = new QComboBox();
    filterCombo_->addItems({"All structures", "graph", "hash", "avl", "trie", "heap", "queue",
                            "stack", "circularqueue", "sort", "search", "alerts"});
    filterCombo_->setToolTip("Show sessions for one data structure only");
    recordCheck_ = new QCheckBox("Record traces");
    recordCheck_->setToolTip("Installs the TraceCollector as the trace sink. When unchecked, core trace() calls are silent no-ops.");
    QPushButton *clearBtn = Ui::makeDangerButton("Clear recordings");

    barLay->addWidget(countLabel_);
    barLay->addWidget(filterCombo_);
    barLay->addWidget(recordCheck_);
    barLay->addWidget(clearBtn);
    root->addWidget(bar);

    QObject::connect(filterCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                     [this](int) { rebuildSessionList(); });
    QObject::connect(recordCheck_, &QCheckBox::toggled, this, [this](bool on) {
        if (updatingUi_) return;
        TraceCollector::instance().setRecording(on);
        ctx_.toast(on ? "Trace recording enabled — new operations will be captured."
                      : "Trace recording paused — replay still works on captured sessions.",
                   on ? "ok" : "info");
        syncRecordingCheck();
        refresh();
    });
    QObject::connect(clearBtn, &QPushButton::clicked, this, [this] { clearRecordings(); });

    // ---- body: session list | canvas + step table ---------------------------
    QHBoxLayout *body = new QHBoxLayout();
    body->setSpacing(12);

    // Left: sessions list.
    QFrame *listPanel = Ui::makePanel();
    listPanel->setMinimumWidth(268);
    listPanel->setMaximumWidth(318);
    QVBoxLayout *listLay = new QVBoxLayout(listPanel);
    listLay->setContentsMargins(12, 12, 12, 12);
    listLay->setSpacing(7);
    listLay->addWidget(Ui::makeSectionTitle("Recorded sessions"));
    QLabel *listHint = Ui::makeMuted("Newest first · one session per data-structure operation");
    listHint->setStyleSheet("color: #6f88a8; font-size: 10px; background: transparent;");
    listLay->addWidget(listHint);
    sessionList_ = new QListWidget();
    sessionList_->setFont(QFont(Ui::monoFamily(), 9));
    sessionList_->setUniformItemSizes(false);
    listLay->addWidget(sessionList_, 1);
    body->addWidget(listPanel, 0);
    QObject::connect(sessionList_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (updatingUi_) return;
        if (row < 0 || row >= rowToSession_.size()) return;
        int idx = rowToSession_[row];
        if (idx != currentIndex_) selectSession(idx, true);
    });

    // Right: canvas + controls + step table.
    QVBoxLayout *right = new QVBoxLayout();
    right->setSpacing(10);

    QFrame *canvasPanel = Ui::makePanel();
    QVBoxLayout *canvasLay = new QVBoxLayout(canvasPanel);
    canvasLay->setContentsMargins(14, 11, 14, 10);
    canvasLay->setSpacing(6);
    QHBoxLayout *canvasHead = new QHBoxLayout();
    sessionTitle_ = Ui::makeSectionTitle("No session selected");
    sessionDetail_ = Ui::makeMuted("");
    canvasHead->addWidget(sessionTitle_);
    canvasHead->addStretch(1);
    canvasHead->addWidget(sessionDetail_);
    canvasLay->addLayout(canvasHead);

    canvas_ = new TraceCanvas();
    canvas_->setMinimumHeight(228);
    canvasLay->addWidget(canvas_, 1);

    stepDetail_ = new QLabel("Pick a session on the left to inspect its recorded steps.");
    stepDetail_->setWordWrap(true);
    stepDetail_->setFont(QFont(Ui::monoFamily(), 9));
    stepDetail_->setStyleSheet("color: #b9d4f2; background: #081020; border: 1px solid #18253e; "
                               "border-radius: 7px; padding: 7px 10px;");
    canvasLay->addWidget(stepDetail_);
    right->addWidget(canvasPanel, 3);

    // Replay controls.
    QFrame *ctrlBar = Ui::makePanel();
    QHBoxLayout *ctrlLay = new QHBoxLayout(ctrlBar);
    ctrlLay->setContentsMargins(12, 8, 12, 8);
    ctrlLay->setSpacing(8);
    prevBtn_ = Ui::makeGhostButton("◀ Prev");
    playBtn_ = Ui::makePrimaryButton("▶ Play");
    nextBtn_ = Ui::makeGhostButton("Next ▶");
    slider_ = new QSlider(Qt::Horizontal);
    slider_->setRange(0, 0);
    slider_->setMinimumWidth(140);
    stepLabel_ = new QLabel("0 / 0");
    stepLabel_->setFont(QFont(Ui::monoFamily(), 9));
    stepLabel_->setStyleSheet("color: #9fc4ea; background: transparent;");
    stepLabel_->setMinimumWidth(64);
    stepLabel_->setAlignment(Qt::AlignCenter);
    speedCombo_ = new QComboBox();
    speedCombo_->addItems({"0.5×", "1×", "2×", "4×"});
    speedCombo_->setCurrentIndex(1);
    speedCombo_->setToolTip("Replay speed while playing");
    ctrlLay->addWidget(prevBtn_);
    ctrlLay->addWidget(playBtn_);
    ctrlLay->addWidget(nextBtn_);
    ctrlLay->addWidget(slider_, 1);
    ctrlLay->addWidget(stepLabel_);
    ctrlLay->addWidget(speedCombo_);
    right->addWidget(ctrlBar);
    QObject::connect(prevBtn_, &QPushButton::clicked, this, [this] {
        if (currentStep_ > 0) { stopPlay(); setStepIndex(currentStep_ - 1); }
    });
    QObject::connect(nextBtn_, &QPushButton::clicked, this, [this] {
        if (canvas_->hasSession() && currentStep_ + 1 < canvas_->stepCount()) { stopPlay(); setStepIndex(currentStep_ + 1); }
    });
    QObject::connect(playBtn_, &QPushButton::clicked, this, [this] { togglePlay(); });
    QObject::connect(slider_, &QSlider::valueChanged, this, [this](int pos) {
        if (updatingUi_) return;
        stopPlay();
        setStepIndex(pos);
    });
    QObject::connect(speedCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                     [this](int) { applySpeed(); });

    timer_ = new QTimer(this);
    timer_->setInterval(750);
    QObject::connect(timer_, &QTimer::timeout, this, [this] { advanceReplay(); });

    // Steps table.
    QFrame *stepsPanel = Ui::makePanel();
    QVBoxLayout *stepsLay = new QVBoxLayout(stepsPanel);
    stepsLay->setContentsMargins(12, 9, 12, 10);
    stepsLay->setSpacing(6);
    QHBoxLayout *stepsHead = new QHBoxLayout();
    stepsHead->addWidget(Ui::makeSectionTitle("Steps of the selected session"));
    stepsHead->addStretch(1);
    stepsHead->addWidget(Ui::makeMuted("Click a row to jump to that step"));
    stepsLay->addLayout(stepsHead);
    stepsTable_ = Ui::makeTable({"#", "Action", "Label", "Index", "Value"});
    stepsTable_->verticalHeader()->setDefaultSectionSize(24);
    stepsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    stepsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    stepsTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    stepsTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    stepsTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    stepsTable_->setColumnWidth(3, 70);
    stepsTable_->setColumnWidth(4, 70);
    stepsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    stepsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    stepsLay->addWidget(stepsTable_, 1);
    right->addWidget(stepsPanel, 2);
    QObject::connect(stepsTable_, &QTableWidget::cellClicked, this, [this](int row, int) { onStepRowClicked(row); });

    body->addLayout(right, 1);
    root->addLayout(body, 1);

    syncRecordingCheck();
}

// --------------------------------------------------------------- helpers -----
QString DisplaysPage::sessionKey(const TraceSession &s) const {
    QString key = s.structure + QLatin1Char('|') + s.operation + QLatin1Char('|') +
                  QString::number((int)s.steps.size()) + QLatin1Char('|') + QString::number(s.droppedSteps);
    if (!s.steps.empty()) {
        key += QLatin1Char('|') + QString::fromStdString(s.steps.front().action) + QLatin1Char(':') +
               QString::fromStdString(s.steps.front().label);
        key += QLatin1Char('|') + QString::fromStdString(s.steps.back().action) + QLatin1Char(':') +
               QString::fromStdString(s.steps.back().label);
    }
    return key;
}

void DisplaysPage::syncRecordingCheck() {
    updatingUi_ = true;
    recordCheck_->setChecked(TraceCollector::instance().recording());
    updatingUi_ = false;
}

void DisplaysPage::applySpeed() {
    static const int intervals[] = {1500, 750, 380, 170};
    int idx = speedCombo_->currentIndex();
    if (idx < 0 || idx > 3) idx = 1;
    timer_->setInterval(intervals[idx]);
}

void DisplaysPage::rebuildSessionList() {
    TraceCollector &collector = TraceCollector::instance();
    sessions_ = collector.snapshot();
    QStringList newKeys;
    newKeys.reserve((int)sessions_.size());
    for (const TraceSession &s : sessions_) newKeys << sessionKey(s);
    bool changed = (newKeys != keys_);
    keys_ = newKeys;

    int previous = currentIndex_;
    QString previousKey = (previous >= 0 && previous < (int)sessions_.size()) ? keys_[previous] : QString();

    QString structureFilter = filterCombo_->currentIndex() <= 0 ? QString() : filterCombo_->currentText();

    if (changed) {
        updatingUi_ = true;
        sessionList_->clear();
        rowToSession_.clear();
        visibleSessions_.clear();
        for (int i = (int)sessions_.size() - 1; i >= 0; i--) {
            const TraceSession &s = sessions_[i];
            if (!structureFilter.isEmpty() && s.structure != structureFilter) continue;
            QString line = QString("%1\n    %2").arg(s.title(), s.detail());
            QListWidgetItem *item = new QListWidgetItem(line);
            sessionList_->addItem(item);
            rowToSession_.append(i);
            visibleSessions_.append(i);
        }
        updatingUi_ = false;

        // Preserve the selected session if it is still present, else pick the newest visible.
        int found = -1;
        for (int r = 0; r < rowToSession_.size(); r++)
            if (rowToSession_[r] == previous && keys_[previous] == previousKey) { found = r; break; }
        if (found < 0 && !previousKey.isEmpty()) {
            for (int r = 0; r < rowToSession_.size(); r++)
                if (keys_[rowToSession_[r]] == previousKey) { found = r; break; }
        }
        int targetRow = found;
        if (targetRow < 0 && rowToSession_.size() > 0) targetRow = 0;

        updatingUi_ = true;
        if (targetRow >= 0) {
            sessionList_->setCurrentRow(targetRow);
            updatingUi_ = false;
            int idx = rowToSession_[targetRow];
            bool sameSession = (idx == currentIndex_ && canvas_->hasSession());
            selectSession(idx, !sameSession);
        } else {
            sessionList_->setCurrentRow(-1);
            updatingUi_ = false;
            currentIndex_ = -1;
            canvas_->clearSession();
            stopPlay();
            sessionTitle_->setText("No session selected");
            sessionDetail_->setText("");
            stepsTable_->setRowCount(0);
            stepDetail_->setText("No recorded sessions match this filter. Enable recording, then generate/process events or run an algorithm.");
            slider_->setRange(0, 0);
            stepLabel_->setText("0 / 0");
            playBtn_->setEnabled(false);
            prevBtn_->setEnabled(false);
            nextBtn_->setEnabled(false);
        }
    }

    int total = (int)sessions_.size();
    countLabel_->setText(QString("%1 session%2 · %3 trace records")
                             .arg(total).arg(total == 1 ? "" : "s")
                             .arg(collector.totalRecords()));
    playBtn_->setEnabled(canvas_->hasSession() && canvas_->stepCount() > 0);
    prevBtn_->setEnabled(currentStep_ > 0);
    nextBtn_->setEnabled(canvas_->hasSession() && currentStep_ + 1 < canvas_->stepCount());
}

void DisplaysPage::selectSession(int index, bool resetStep) {
    if (index < 0 || index >= (int)sessions_.size()) return;
    if (index != currentIndex_ || !canvas_->hasSession()) {
        // Session objects in sessions_ remain stable until the next rebuild, so copying into
        // the canvas is safe and keeps the canvas independent of later snapshot refreshes.
        canvas_->setSession(sessions_[index]);
    }
    currentIndex_ = index;
    const TraceSession &s = sessions_[index];
    sessionTitle_->setText(s.title());
    sessionDetail_->setText(QString("%1 · %2 step%3%4")
                                .arg(s.detail()).arg((int)s.steps.size())
                                .arg(s.steps.size() == 1 ? "" : "s")
                                .arg(s.droppedSteps > 0 ? " (step cap reached)" : ""));
    populateSteps();
    stopPlay();
    int targetStep = resetStep ? 0 : qBound(0, currentStep_, qMax(0, canvas_->stepCount() - 1));
    updatingUi_ = true;
    slider_->setRange(0, qMax(0, canvas_->stepCount() - 1));
    slider_->setValue(targetStep);
    updatingUi_ = false;
    setStepIndex(targetStep);
}

void DisplaysPage::populateSteps() {
    stepsTable_->setRowCount(0);
    if (!canvas_->hasSession()) return;
    const TraceSession &s = sessions_[currentIndex_];
    stepsTable_->setRowCount((int)s.steps.size());
    for (int i = 0; i < (int)s.steps.size(); i++) {
        const TraceRecord &r = s.steps[i];
        stepsTable_->setItem(i, 0, Ui::cell(QString::number(i + 1), true, Qt::AlignCenter));
        stepsTable_->setItem(i, 1, Ui::cell(QString::fromStdString(r.action)));
        stepsTable_->setItem(i, 2, Ui::cell(QString::fromStdString(r.label)));
        stepsTable_->setItem(i, 3, Ui::cell(QString::number(r.index), true, Qt::AlignCenter));
        stepsTable_->setItem(i, 4, Ui::cell(QString::number(r.value), true, Qt::AlignCenter));
    }
}

void DisplaysPage::setStepIndex(int index) {
    int count = canvas_->stepCount();
    if (count <= 0) {
        currentStep_ = 0;
        canvas_->setStep(0);
        updateStepUi();
        return;
    }
    if (index < 0) index = 0;
    if (index >= count) index = count - 1;
    currentStep_ = index;
    canvas_->setStep(index);
    updateStepUi();
}

void DisplaysPage::updateStepUi() {
    int count = canvas_->stepCount();
    stepLabel_->setText(QString("%1 / %2").arg(count > 0 ? currentStep_ + 1 : 0).arg(count));
    updatingUi_ = true;
    if (slider_->maximum() != qMax(0, count - 1)) slider_->setRange(0, qMax(0, count - 1));
    slider_->setValue(currentStep_);
    updatingUi_ = false;

    if (canvas_->hasSession() && currentIndex_ >= 0 && currentIndex_ < (int)sessions_.size() && count > 0) {
        const TraceSession &s = sessions_[currentIndex_];
        int idx = qBound(0, currentStep_, (int)s.steps.size() - 1);
        const TraceRecord &r = s.steps[idx];
        const TraceRecord &prev = idx > 0 ? s.steps[idx - 1] : r;
        stepDetail_->setText(
            QString("step %1/%2 · %3.%4 · action '%5' · label '%6' · index %7 · value %8%9")
                .arg(idx + 1).arg(count)
                .arg(s.structure, s.operation)
                .arg(QString::fromStdString(r.action))
                .arg(QString::fromStdString(r.label))
                .arg(r.index).arg(r.value)
                .arg(idx > 0 ? QString("   (previous: %1 / %2)").arg(QString::fromStdString(prev.action),
                                                                     QString::fromStdString(prev.label))
                             : QString()));
        // Subtle row emphasis for the active step.
        for (int i = 0; i < stepsTable_->rowCount(); i++) {
            for (int c = 0; c < stepsTable_->columnCount(); c++) {
                QTableWidgetItem *it = stepsTable_->item(i, c);
                if (!it) continue;
                it->setForeground(i == idx ? Ui::Color::accent() : Ui::Color::text());
                QFont f = it->font();
                f.setBold(i == idx);
                it->setFont(f);
            }
        }
        updatingUi_ = true;
        stepsTable_->selectRow(idx);
        if (QTableWidgetItem *item = stepsTable_->item(idx, 0)) stepsTable_->scrollToItem(item);
        updatingUi_ = false;
    } else {
        stepDetail_->setText("Pick a session on the left to inspect its recorded steps.");
    }

    bool has = canvas_->hasSession() && count > 0;
    prevBtn_->setEnabled(has && currentStep_ > 0);
    nextBtn_->setEnabled(has && currentStep_ + 1 < count);
    playBtn_->setEnabled(has);
    playBtn_->setText(canvas_->isPlaying() ? "⏸ Pause" : "▶ Play");
}

// ----------------------------------------------------------------- replay -----
void DisplaysPage::togglePlay() {
    if (!canvas_->hasSession() || canvas_->stepCount() <= 0) return;
    if (canvas_->isPlaying()) {
        stopPlay();
        return;
    }
    if (currentStep_ + 1 >= canvas_->stepCount()) setStepIndex(0);
    canvas_->setPlaying(true);
    applySpeed();
    timer_->start();
    updateStepUi();
}

void DisplaysPage::stopPlay() {
    if (timer_ && timer_->isActive()) timer_->stop();
    if (canvas_ && canvas_->isPlaying()) canvas_->setPlaying(false);
    if (playBtn_) playBtn_->setText("▶ Play");
}

void DisplaysPage::advanceReplay() {
    if (!canvas_->hasSession()) { stopPlay(); return; }
    if (currentStep_ + 1 >= canvas_->stepCount()) {
        stopPlay();
        updateStepUi();
        return;
    }
    setStepIndex(currentStep_ + 1);
}

void DisplaysPage::onSliderMoved(int pos) {
    if (updatingUi_) return;
    stopPlay();
    setStepIndex(pos);
}

void DisplaysPage::onStepRowClicked(int row) {
    if (row < 0 || row >= canvas_->stepCount()) return;
    stopPlay();
    setStepIndex(row);
}

void DisplaysPage::clearRecordings() {
    stopPlay();
    TraceCollector::instance().clear();
    currentIndex_ = -1;
    currentStep_ = 0;
    canvas_->clearSession();
    ctx_.toast("Recorded trace sessions cleared.", "info");
    refresh();
}

// ---------------------------------------------------------------- refresh -----
void DisplaysPage::refresh() {
    syncRecordingCheck();
    rebuildSessionList();
}
