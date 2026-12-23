#ifndef KPICARD_H
#define KPICARD_H

#include <QColor>
#include <QFrame>
#include <QString>

class QLabel;

// Dashboard / analytics metric card.
class KpiCard : public QFrame {
public:
    KpiCard(const QString &title, const QString &value, const QString &subtitle,
            const QColor &accent, QWidget *parent = nullptr);

    void setValue(const QString &value);
    void setSubtitle(const QString &subtitle);
    void setAccent(const QColor &accent);

private:
    QLabel *value_ = nullptr;
    QLabel *subtitle_ = nullptr;
    QLabel *dot_ = nullptr;
    QColor accent_;
};

#endif // KPICARD_H
