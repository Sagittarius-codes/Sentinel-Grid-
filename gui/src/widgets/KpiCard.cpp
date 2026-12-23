#include "KpiCard.h"
#include "UiCommon.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

KpiCard::KpiCard(const QString &title, const QString &value, const QString &subtitle,
                 const QColor &accent, QWidget *parent)
    : QFrame(parent), accent_(accent) {
    setObjectName("kpiCard");
    setMinimumHeight(104);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 13, 16, 13);
    root->setSpacing(4);

    QHBoxLayout *top = new QHBoxLayout();
    top->setSpacing(8);
    QLabel *titleLabel = new QLabel(title.toUpper());
    titleLabel->setObjectName("kpiTitle");
    dot_ = new QLabel(QStringLiteral("●"));
    dot_->setStyleSheet(QString("color: %1; font-size: 10px; background: transparent;").arg(accent.name()));
    top->addWidget(titleLabel);
    top->addStretch(1);
    top->addWidget(dot_);
    root->addLayout(top);

    value_ = new QLabel(value);
    value_->setObjectName("kpiValue");
    root->addWidget(value_);

    subtitle_ = new QLabel(subtitle);
    subtitle_->setObjectName("kpiSub");
    subtitle_->setWordWrap(true);
    root->addWidget(subtitle_);
}

void KpiCard::setValue(const QString &value) {
    value_->setText(value);
}

void KpiCard::setSubtitle(const QString &subtitle) {
    subtitle_->setText(subtitle);
}

void KpiCard::setAccent(const QColor &accent) {
    accent_ = accent;
    dot_->setStyleSheet(QString("color: %1; font-size: 10px; background: transparent;").arg(accent.name()));
}
