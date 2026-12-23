#include "TraceCollector.h"

QString TraceSession::title() const {
    return structure + QStringLiteral(".") + operation;
}

QString TraceSession::detail() const {
    QString d = QString("%1 steps").arg((int)steps.size());
    if (droppedSteps > 0) d += QString(" (+%1 omitted)").arg(droppedSteps);
    return d;
}

TraceCollector &TraceCollector::instance() {
    static TraceCollector collector;
    return collector;
}

void TraceCollector::sink(const TraceRecord &record) {
    instance().handle(record);
}

void TraceCollector::setRecording(bool on) {
    recording_ = on;
    setTraceSink(on ? &TraceCollector::sink : NULL);
    if (!on) inSession_ = false;
}

void TraceCollector::clear() {
    sessions_.clear();
    inSession_ = false;
    lastLoose_ = false;
    totalRecords_ = 0;
}

std::vector<TraceSession> TraceCollector::snapshot() const {
    return std::vector<TraceSession>(sessions_.begin(), sessions_.end());
}

void TraceCollector::trimSessions() {
    while (sessions_.size() > MAX_SESSIONS) sessions_.pop_front();
}

void TraceCollector::appendStep(TraceSession &s, const TraceRecord &record) {
    if (s.steps.size() < MAX_STEPS) s.steps.push_back(record);
    else s.droppedSteps++;
}

void TraceCollector::handle(const TraceRecord &record) {
    if (!recording_) return;
    totalRecords_++;

    const QString structure = QString::fromStdString(record.structure);
    const QString operation = QString::fromStdString(record.operation);
    const QString action = QString::fromStdString(record.action);

    if (action == QLatin1String("begin")) {
        TraceSession s;
        s.structure = structure;
        s.operation = operation;
        sessions_.push_back(s);
        trimSessions();
        inSession_ = true;
        lastLoose_ = false;
        return;
    }

    if (action == QLatin1String("end")) {
        if (inSession_) {
            inSession_ = false;
            lastLoose_ = false;
            // Drop begin/end-only sessions so the Displays list stays meaningful.
            if (!sessions_.empty() && sessions_.back().steps.empty())
                sessions_.pop_back();
        }
        return;
    }

    if (inSession_ && !sessions_.empty()) {
        appendStep(sessions_.back(), record);
        return;
    }

    // Standalone trace records: group consecutive records of the same operation
    // (for example queue enqueue during generation) into a single loose session.
    bool sameAsLast = lastLoose_ && !sessions_.empty() &&
                      sessions_.back().structure == structure &&
                      sessions_.back().operation == operation &&
                      sessions_.back().steps.size() < MAX_STEPS;
    if (sameAsLast) {
        appendStep(sessions_.back(), record);
        return;
    }

    TraceSession s;
    s.structure = structure;
    s.operation = operation;
    s.steps.push_back(record);
    sessions_.push_back(s);
    trimSessions();
    lastLoose_ = true;
    inSession_ = false;
}
