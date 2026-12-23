#ifndef TRACECANVAS_H
#define TRACECANVAS_H

#include <QWidget>
#include "TraceCollector.h"

// Painted replay surface for one recorded data-structure operation.
// Shows the active step, its label/index/value and a flowing grid of steps.
class TraceCanvas : public QWidget {
public:
    explicit TraceCanvas(QWidget *parent = nullptr);

    void setSession(const TraceSession &session);
    void clearSession();
    void setStep(int step);
    int step() const { return step_; }
    int stepCount() const { return hasSession_ ? (int)session_.steps.size() : 0; }
    bool hasSession() const { return hasSession_; }
    void setPlaying(bool playing);
    bool isPlaying() const { return playing_; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    TraceSession session_;
    bool hasSession_ = false;
    bool playing_ = false;
    int step_ = 0;
};

#endif // TRACECANVAS_H
