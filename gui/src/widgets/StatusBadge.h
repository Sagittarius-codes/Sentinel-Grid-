#ifndef STATUSBADGE_H
#define STATUSBADGE_H

#include <QColor>
#include <QString>
#include <QWidget>

// Small rounded pill used for alert statuses and severity labels.
class StatusBadge : public QWidget {
public:
    explicit StatusBadge(QWidget *parent = nullptr);

    void setStatus(int alertStatus);
    void setText(const QString &text, const QColor &color);
    QString text() const { return text_; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString text_ = QStringLiteral("Open");
    QColor color_ = QColor("#f87171");
};

#endif // STATUSBADGE_H
