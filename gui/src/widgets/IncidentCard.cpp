#include "IncidentCard.h"
#include "StatusBadge.h"
#include "UiCommon.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

static QLabel *fieldLabel(const QString &text) {
    QLabel *l = new QLabel(text.toUpper());
    l->setStyleSheet("color: #6f84a2; font-size: 10px; font-weight: 600; background: transparent;");
    return l;
}

static QLabel *fieldValue(const QString &text) {
    QLabel *l = new QLabel(text);
    l->setStyleSheet("color: #e8f1fd; font-size: 12px; font-weight: 500; background: transparent;");
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return l;
}

IncidentCard::IncidentCard(QWidget *parent) : QFrame(parent) {
    setObjectName("incidentCard");
    setMinimumWidth(280);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(9);

    QHBoxLayout *head = new QHBoxLayout();
    head->setSpacing(8);
    headline_ = new QLabel("Alert");
    headline_->setStyleSheet("font-size: 15px; font-weight: 700; color: #f5faff; background: transparent;");
    statusBadge_ = new StatusBadge();
    severityBadge_ = new StatusBadge();
    head->addWidget(headline_);
    head->addStretch(1);
    head->addWidget(severityBadge_);
    head->addWidget(statusBadge_);
    root->addLayout(head);

    rule_ = new QLabel("No alert selected");
    rule_->setStyleSheet("font-size: 12px; color: #9db3d1; background: transparent;");
    root->addWidget(rule_);

    placeholder_ = new QLabel("Choose an alert from the list or process the priority queue.");
    placeholder_->setWordWrap(true);
    placeholder_->setStyleSheet("font-size: 12px; color: #7c90ad; background: transparent; padding: 8px 0;");
    root->addWidget(placeholder_);

    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(8);
    source_ = fieldValue("—");
    event_ = fieldValue("—");
    time_ = fieldValue("—");
    analyst_ = fieldValue("—");
    resolution_ = fieldValue("—");

    grid->addWidget(fieldLabel("Source IP"), 0, 0);
    grid->addWidget(fieldLabel("Event"), 0, 1);
    grid->addWidget(source_, 1, 0);
    grid->addWidget(event_, 1, 1);
    grid->addWidget(fieldLabel("Event time"), 2, 0);
    grid->addWidget(fieldLabel("Assigned analyst"), 2, 1);
    grid->addWidget(time_, 3, 0);
    grid->addWidget(analyst_, 3, 1);
    grid->addWidget(fieldLabel("Simulated clock"), 4, 0);
    grid->addWidget(resolution_, 5, 0, 1, 2);
    root->addLayout(grid);

    clear();
}

void IncidentCard::clear(const QString &message) {
    alertIndex_ = -1;
    headline_->setText("Alert");
    rule_->setText("No alert selected");
    placeholder_->setText(message);
    placeholder_->setVisible(true);
    statusBadge_->setVisible(false);
    severityBadge_->setVisible(false);
    source_->setText("—");
    event_->setText("—");
    time_->setText("—");
    analyst_->setText("—");
    resolution_->setText("—");
}

void IncidentCard::setAlert(int alertIndex) {
    if (alertIndex < 0 || alertIndex >= alertCount) {
        clear();
        return;
    }
    alertIndex_ = alertIndex;
    const Alert &a = alerts[alertIndex];

    placeholder_->setVisible(false);
    headline_->setText(QString("Alert #%1").arg(a.id));
    rule_->setText(Ui::ruleName(a.ruleId));
    severityBadge_->setVisible(true);
    severityBadge_->setText(Ui::severityText(a.severity).toUpper(), Ui::severityColor(a.severity));
    statusBadge_->setVisible(true);
    statusBadge_->setStatus(a.status);

    source_->setText(Ui::qs(a.srcIp));
    event_->setText(QString("#%1").arg(a.eventId));
    time_->setText(Ui::formatTime(a.time));
    analyst_->setText(Ui::analystLabel(a.analyst));
    if (a.resolvedTime >= 0) {
        resolution_->setText(QString("Raised at %1 · closed at %2 simulated minutes")
                                 .arg(a.raisedTime).arg(a.resolvedTime));
    } else {
        resolution_->setText(QString("Raised at %1 simulated minutes · not closed yet").arg(a.raisedTime));
    }
}
