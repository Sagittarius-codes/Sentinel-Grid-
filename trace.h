#ifndef TRACE_H
#define TRACE_H

#include <string>
using namespace std;

// One step of a data-structure operation, recorded for the GUI Displays page.
struct TraceRecord {
    string structure;   // "graph", "hash", "avl", "heap", ...
    string operation;   // "bfs", "insert", "siftUp", ...
    string action;      // "begin", "visit", "compare", "swap", "rotate", "end"
    string label;       // node / key description shown on screen
    int index;          // position or secondary value
    int value;          // primary value (distance, priority, balance factor...)
    TraceRecord() : index(0), value(0) {}
};

typedef void (*TraceSink)(const TraceRecord &);

// Installs the collector. NULL disables tracing.
void setTraceSink(TraceSink sink);

// Console debugging: print trace lines to cout when true.
void setTraceVerbose(bool on);

// Main hook used by the structures. Cheap no-op when no sink is active.
void trace(const string &structure, const string &operation,
           const string &action, const string &label,
           int index = 0, int value = 0);

// Marks the start and end of one replayable operation.
void traceBegin(const string &structure, const string &operation);
void traceEnd();

bool traceActive();

#endif
