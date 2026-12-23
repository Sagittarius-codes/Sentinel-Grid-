#ifndef INCIDENTCARD_H
#define INCIDENTCARD_H

#include <QFrame>
#include <QString>

class QLabel;
class StatusBadge;

// Compact card that summarises one alert for the Alerts and Investigation pages.
class IncidentCard : public QFrame {
public:
    explicit IncidentCard(QWidget *parent = nullptr);

    void setAlert(int alertIndex);   // -1 clears the card
    void clear(const QString &message = QStringLiteral("Select an alert to inspect it."));
    int alertIndex() const { return alertIndex_; }

private:
    int alertIndex_ = -1;
    QLabel *headline_ = nullptr;
    QLabel *rule_ = nullptr;
    QLabel *source_ = nullptr;
    QLabel *event_ = nullptr;
    QLabel *time_ = nullptr;
    QLabel *analyst_ = nullptr;
    QLabel *resolution_ = nullptr;
    QLabel *placeholder_ = nullptr;
    StatusBadge *statusBadge_ = nullptr;
    StatusBadge *severityBadge_ = nullptr;
};

#endif // INCIDENTCARD_H
