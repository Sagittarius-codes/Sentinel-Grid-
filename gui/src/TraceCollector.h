#ifndef TRACECOLLECTOR_H
#define TRACECOLLECTOR_H

#include <QString>
#include <deque>
#include <vector>
#include "trace.h"

// One replayable data-structure operation (begin ... steps ... end).
struct TraceSession {
    QString structure;
    QString operation;
    std::vector<TraceRecord> steps;
    int droppedSteps = 0;

    QString title() const;
    QString detail() const;
};

// Installs itself as the global TraceSink. The core structures keep calling trace()
// unchanged; every recorded operation is grouped into a TraceSession for the Displays page.
class TraceCollector {
public:
    static TraceCollector &instance();

    void setRecording(bool on);
    bool recording() const { return recording_; }
    void clear();
    std::vector<TraceSession> snapshot() const;   // oldest -> newest
    int totalRecords() const { return (int)totalRecords_; }
    int sessionCount() const { return (int)sessions_.size(); }

private:
    TraceCollector() = default;
    static void sink(const TraceRecord &record);
    void handle(const TraceRecord &record);
    void appendStep(TraceSession &s, const TraceRecord &record);
    void trimSessions();

    std::deque<TraceSession> sessions_;
    bool recording_ = false;
    bool inSession_ = false;
    bool lastLoose_ = false;
    long long totalRecords_ = 0;

    static const size_t MAX_SESSIONS = 260;
    static const size_t MAX_STEPS = 450;
};

#endif // TRACECOLLECTOR_H
