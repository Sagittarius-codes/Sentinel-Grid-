#ifndef UI_COMMON_H
#define UI_COMMON_H

#include <QColor>
#include <QString>
#include <QStringList>
#include <functional>
#include <string>
#include "monitor.h"

class QFrame;
class QLabel;
class QPushButton;
class QTableWidget;
class QTableWidgetItem;
class QVBoxLayout;

namespace Ui {

// Shared colors for the dark security-operations theme.
namespace Color {
inline QColor bg()        { return QColor("#070b14"); }
inline QColor bgDeep()    { return QColor("#04070d"); }
inline QColor panel()     { return QColor("#0d1424"); }
inline QColor panelAlt()  { return QColor("#111b2e"); }
inline QColor border()    { return QColor("#1e2c47"); }
inline QColor text()      { return QColor("#e8eef8"); }
inline QColor muted()     { return QColor("#8596b0"); }
inline QColor accent()    { return QColor("#38bdf8"); }
inline QColor cyan()      { return QColor("#22d3ee"); }
inline QColor green()     { return QColor("#34d399"); }
inline QColor amber()     { return QColor("#fbbf24"); }
inline QColor orange()    { return QColor("#fb923c"); }
inline QColor red()       { return QColor("#f87171"); }
inline QColor rose()      { return QColor("#fb7185"); }
inline QColor purple()    { return QColor("#a78bfa"); }
inline QColor blue()      { return QColor("#60a5fa"); }
} // namespace Color

// Callbacks shared by every page. MainWindow wires these once.
struct AppContext {
    std::function<void()> refreshAll;
    std::function<void(const QString &, const QString &)> toast; // message, kind: info|ok|warn|error
    std::function<void(int)> navigate;
    std::function<void()> generateEvents;   // generate 1,200 deterministic events
    std::function<void()> processQueue;     // process the incoming FIFO queue
    std::function<void()> runDetection;     // run all enabled detection rules
    std::function<void()> saveState;        // persist all six text files
};

// Conversions and labels.
QString qs(const std::string &s);
QString formatTime(int minutes);
QString formatShortTime(int minutes);
QString severityText(int severity);
QString alertStatusText(int status);
QString deviceTypeText(int type);
QString ruleName(int ruleId);
QString analystLabel(int idx);
QString eventTypeLabel(int type);
QColor severityColor(int severity);
QColor statusColor(int status);
QColor deviceColor(int deviceType);
QString colorName(const QColor &c);

// Fonts and global stylesheet.
bool loadBundledFonts();
QString appStyleSheet();
QString monoFamily();
QString sansFamily();

// Widget factories.
QFrame *makePanel(const QString &objectName = QStringLiteral("panel"));
QLabel *makeSectionTitle(const QString &text);
QLabel *makeMuted(const QString &text);
QLabel *makeBadgeLabel(const QString &text, const QColor &color);
QPushButton *makePrimaryButton(const QString &text);
QPushButton *makeGhostButton(const QString &text);
QPushButton *makeDangerButton(const QString &text);
QTableWidget *makeTable(const QStringList &headers);

// Table helpers.
QTableWidgetItem *cell(const QString &text, bool mono = false, int align = 0);
void configureTable(QTableWidget *table);
void styleSeverityCell(QTableWidgetItem *item, int severity);
void styleStatusCell(QTableWidgetItem *item, int status);
void setRowHeightCompact(QTableWidget *table, int height = 36);

} // namespace Ui

#endif // UI_COMMON_H
