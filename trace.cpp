#include "trace.h"
#include <iostream>

using namespace std;

static TraceSink sink = NULL;
static bool verbose = false;

void setTraceSink(TraceSink s) {
    sink = s;
}

void setTraceVerbose(bool on) {
    verbose = on;
}

bool traceActive() {
    return sink != NULL || verbose;
}

void trace(const string &structure, const string &operation,
           const string &action, const string &label, int index, int value) {
    if (!sink && !verbose) return;          // tracing is off: do nothing
    TraceRecord r;
    r.structure = structure;
    r.operation = operation;
    r.action = action;
    r.label = label;
    r.index = index;
    r.value = value;
    if (sink) sink(r);
    if (verbose)
        cout << "  [" << structure << "." << operation << "] " << action
             << " " << label << " (" << index << ", " << value << ")\n";
}

void traceBegin(const string &structure, const string &operation) {
    trace(structure, operation, "begin", "", 0, 0);
}

void traceEnd() {
    trace("", "", "end", "", 0, 0);
}
