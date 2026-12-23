#include "UiCommon.h"

#include <QFont>
#include <QFontDatabase>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>

namespace Ui {

QString qs(const std::string &s) {
    return QString::fromStdString(s);
}

QString formatTime(int minutes) {
    if (minutes < 0) minutes = 0;
    int day = minutes / MINUTES_PER_DAY + 1;
    int m = minutes % MINUTES_PER_DAY;
    QString hh = QString("%1").arg(m / 60, 2, 10, QChar('0'));
    QString mm = QString("%1").arg(m % 60, 2, 10, QChar('0'));
    return QString("D%1 %2:%3").arg(day).arg(hh).arg(mm);
}

QString formatShortTime(int minutes) {
    return formatTime(minutes);
}

QString severityText(int severity) {
    return qs(severityName(severity));
}

QString alertStatusText(int status) {
    return qs(alertStatusName(status));
}

QString deviceTypeText(int type) {
    return qs(deviceTypeName(type));
}

QString ruleName(int ruleId) {
    if (ruleId >= 1 && ruleId <= RULE_COUNT) return qs(rules[ruleId - 1].name);
    return QStringLiteral("Unknown rule");
}

QString analystLabel(int idx) {
    if (idx < 0 || idx >= MAX_ANALYSTS) return QStringLiteral("Unassigned");
    return qs(analysts[idx]);
}

QString eventTypeLabel(int type) {
    return qs(eventTypeName(type));
}

QColor severityColor(int severity) {
    switch (severity) {
        case SEV_CRITICAL: return Color::rose();
        case SEV_HIGH: return Color::orange();
        case SEV_MEDIUM: return Color::amber();
        case SEV_LOW: return Color::green();
    }
    return Color::muted();
}

QColor statusColor(int status) {
    switch (status) {
        case ALERT_OPEN: return Color::red();
        case ALERT_INVESTIGATING: return Color::accent();
        case ALERT_RESOLVED: return Color::green();
        case ALERT_FALSE_POSITIVE: return Color::muted();
    }
    return Color::muted();
}

QColor deviceColor(int deviceType) {
    switch (deviceType) {
        case DEV_ROUTER: return Color::accent();
        case DEV_SWITCH: return Color::purple();
        case DEV_WORKSTATION: return Color::blue();
        case DEV_SERVER: return Color::green();
    }
    return Color::muted();
}

QString colorName(const QColor &c) {
    return c.name();
}

bool loadBundledFonts() {
    static const char *files[] = {
        ":/fonts/Inter-Regular.ttf",
        ":/fonts/Inter-Medium.ttf",
        ":/fonts/Inter-SemiBold.ttf",
        ":/fonts/Inter-Bold.ttf",
        ":/fonts/Inter-ExtraBold.ttf",
        ":/fonts/JetBrainsMono-Regular.ttf",
        ":/fonts/JetBrainsMono-Medium.ttf",
        ":/fonts/JetBrainsMono-Bold.ttf"
    };
    bool loadedAny = false;
    for (const char *path : files) {
        int id = QFontDatabase::addApplicationFont(QString::fromLatin1(path));
        if (id >= 0) loadedAny = true;
    }
    return loadedAny;
}

QString monoFamily() {
    return QStringLiteral("JetBrains Mono");
}

QString sansFamily() {
    return QStringLiteral("Inter");
}

QString appStyleSheet() {
    return QStringLiteral(R"QSS(
QMainWindow, QDialog { background-color: #070b14; }
QWidget { color: #e8eef8; font-family: "Inter"; font-size: 13px; }
QToolTip { background-color: #0d1424; color: #e8eef8; border: 1px solid #2b4168; padding: 6px; border-radius: 6px; }

QFrame#sidebar { background-color: #080d18; border-right: 1px solid #16223a; }
QFrame#topbar { background-color: #070b14; border-bottom: 1px solid #16223a; }
QFrame#panel { background-color: #0d1424; border: 1px solid #1c2944; border-radius: 12px; }
QFrame#kpiCard { background-color: #0d1424; border: 1px solid #1c2944; border-radius: 12px; }
QFrame#incidentCard { background-color: #0c1627; border: 1px solid #244469; border-radius: 12px; }
QFrame#toast { background-color: #0d1a2c; border: 1px solid #244469; border-radius: 9px; }

QLabel#brandTitle { font-size: 17px; font-weight: 800; color: #f6fbff; }
QLabel#brandTag { font-size: 10px; font-weight: 600; color: #5f7ea6; }
QLabel#pageTitle { font-size: 24px; font-weight: 700; color: #f6fbff; }
QLabel#pageSubtitle { font-size: 13px; color: #8596b0; }
QLabel#sectionTitle { font-size: 14px; font-weight: 600; color: #edf4ff; }
QLabel#muted { color: #8596b0; }
QLabel#mono { font-family: "JetBrains Mono"; font-size: 12px; color: #bcd0ea; }
QLabel#sidebarFoot { font-size: 10px; color: #4f6a8f; }
QLabel#kpiTitle { font-size: 11px; font-weight: 600; color: #7f92ad; }
QLabel#kpiValue { font-size: 26px; font-weight: 700; color: #f7fbff; }
QLabel#kpiSub { font-size: 11px; color: #7d92ae; }
QLabel#toastLabel { font-weight: 500; padding: 2px 4px; }
QLabel#legendDot { font-size: 12px; }

QPushButton { background-color: #111b2e; border: 1px solid #223253; border-radius: 8px; padding: 7px 13px; color: #e8eef8; font-weight: 500; }
QPushButton:hover { background-color: #16243d; border-color: #2d426b; }
QPushButton:pressed { background-color: #0d1729; }
QPushButton:disabled { color: #4d5d78; background-color: #0c1422; border-color: #152036; }
QPushButton#primaryBtn { background-color: #0ea5e9; border: 1px solid #38bdf8; color: #03121e; font-weight: 700; }
QPushButton#primaryBtn:hover { background-color: #38bdf8; }
QPushButton#primaryBtn:pressed { background-color: #0284c7; }
QPushButton#dangerBtn { background-color: #3b1218; border: 1px solid #7f1d2b; color: #fecdd3; }
QPushButton#dangerBtn:hover { background-color: #521722; }
QPushButton#ghostBtn { background-color: transparent; border: 1px solid #223253; color: #b8c6db; }
QPushButton#ghostBtn:hover { background-color: #101b2f; color: #e8eef8; }
QPushButton#navBtn { text-align: left; padding: 10px 14px; border: 1px solid transparent; background-color: transparent; border-radius: 9px; color: #93a4bf; font-weight: 500; }
QPushButton#navBtn:hover { background-color: #0f1a2e; color: #e8eef8; }
QPushButton#navBtn:checked { background-color: #11243d; color: #e8f6ff; border: 1px solid #1f4a73; font-weight: 600; }
QPushButton#chipBtn { background-color: #0a1424; border: 1px solid #1c2d49; border-radius: 14px; padding: 5px 11px; font-size: 11px; color: #b7c8df; }
QPushButton#chipBtn:hover { border-color: #2e4c78; color: #e8f6ff; }

QLineEdit, QSpinBox, QComboBox { background-color: #081020; border: 1px solid #1e2c47; border-radius: 7px; padding: 6px 9px; color: #e8eef8; selection-background-color: #0ea5e9; min-height: 18px; }
QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border-color: #38bdf8; }
QLineEdit:disabled, QSpinBox:disabled, QComboBox:disabled { color: #52627d; background-color: #0a101c; }
QComboBox QAbstractItemView { background-color: #0d1424; border: 1px solid #1e2c47; selection-background-color: #143653; color: #e8eef8; outline: 0; }
QSpinBox::up-button, QSpinBox::down-button { width: 16px; background-color: #111b2e; border: none; }

QCheckBox { spacing: 8px; color: #c7d3e6; }
QCheckBox::indicator { width: 15px; height: 15px; border: 1px solid #2c3f63; border-radius: 4px; background-color: #081020; }
QCheckBox::indicator:checked { background-color: #0ea5e9; border-color: #38bdf8; }

QTableWidget { background-color: #0a1120; alternate-background-color: #0c1526; border: 1px solid #18253e; border-radius: 10px; gridline-color: #132036; selection-background-color: #12314c; selection-color: #e8f6ff; outline: 0; }
QTableWidget::item { padding: 5px 8px; border: none; }
QHeaderView::section { background-color: #0d1729; color: #8596b0; border: none; border-bottom: 1px solid #1c2944; padding: 8px; font-weight: 600; font-size: 11px; }
QTableCornerButton::section { background-color: #0d1729; border: none; }

QListWidget { background-color: #0a1120; border: 1px solid #18253e; border-radius: 10px; outline: 0; padding: 4px; }
QListWidget::item { padding: 8px 10px; border-radius: 7px; color: #c3d0e5; }
QListWidget::item:selected { background-color: #12314c; color: #e8f6ff; }
QListWidget::item:hover { background-color: #0f1d33; }

QPlainTextEdit, QTextEdit { background-color: #081020; border: 1px solid #18253e; border-radius: 9px; padding: 8px; color: #c8d6ea; selection-background-color: #0ea5e9; font-family: "JetBrains Mono"; font-size: 12px; }

QScrollArea { border: none; background: transparent; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #243654; border-radius: 4px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #34507a; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #243654; border-radius: 4px; min-width: 28px; }
QScrollBar::handle:horizontal:hover { background: #34507a; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }

QSlider::groove:horizontal { height: 4px; background: #1a2942; border-radius: 2px; }
QSlider::handle:horizontal { background: #38bdf8; width: 14px; margin: -5px 0; border-radius: 7px; }
QSlider::sub-page:horizontal { background: #0ea5e9; border-radius: 2px; }

QMenu { background-color: #0d1424; border: 1px solid #223253; padding: 6px; }
QMenu::item { padding: 6px 18px; border-radius: 5px; }
QMenu::item:selected { background-color: #143653; }
QStatusBar { background-color: #080d18; color: #7f92ad; border-top: 1px solid #16223a; font-size: 11px; }
QStatusBar::item { border: none; }

QTabWidget::pane { border: 1px solid #1c2944; border-radius: 10px; background-color: #0d1424; top: -1px; }
QTabBar::tab { background-color: transparent; color: #8596b0; padding: 8px 16px; border: 1px solid transparent; border-bottom: none; border-top-left-radius: 8px; border-top-right-radius: 8px; font-weight: 500; }
QTabBar::tab:selected { background-color: #0d1424; color: #e8f6ff; border-color: #1c2944; font-weight: 600; }
QTabBar::tab:hover:!selected { color: #dbeafe; }

QDialog { background-color: #070b14; }
QMessageBox { background-color: #0d1424; }
QMessageBox QLabel { color: #e8eef8; }
QGroupBox { border: 1px solid #1c2944; border-radius: 8px; margin-top: 10px; padding-top: 8px; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: #8596b0; }
)QSS");
}

QFrame *makePanel(const QString &objectName) {
    QFrame *f = new QFrame();
    f->setObjectName(objectName);
    return f;
}

QLabel *makeSectionTitle(const QString &text) {
    QLabel *l = new QLabel(text);
    l->setObjectName("sectionTitle");
    return l;
}

QLabel *makeMuted(const QString &text) {
    QLabel *l = new QLabel(text);
    l->setObjectName("muted");
    l->setWordWrap(true);
    return l;
}

QLabel *makeBadgeLabel(const QString &text, const QColor &color) {
    QLabel *l = new QLabel(text);
    l->setStyleSheet(QString("background-color: %1; color: %2; border-radius: 9px; padding: 3px 9px; font-size: 11px; font-weight: 600;")
                         .arg(color.darker(240).name(), color.lighter(135).name()));
    l->setAlignment(Qt::AlignCenter);
    return l;
}

QPushButton *makePrimaryButton(const QString &text) {
    QPushButton *b = new QPushButton(text);
    b->setObjectName("primaryBtn");
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QPushButton *makeGhostButton(const QString &text) {
    QPushButton *b = new QPushButton(text);
    b->setObjectName("ghostBtn");
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QPushButton *makeDangerButton(const QString &text) {
    QPushButton *b = new QPushButton(text);
    b->setObjectName("dangerBtn");
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

void configureTable(QTableWidget *t) {
    t->setAlternatingRowColors(true);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setShowGrid(false);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(34);
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setStretchLastSection(false);
    t->setFocusPolicy(Qt::NoFocus);
    t->setWordWrap(false);
}

QTableWidget *makeTable(const QStringList &headers) {
    QTableWidget *t = new QTableWidget(0, headers.size());
    t->setHorizontalHeaderLabels(headers);
    configureTable(t);
    return t;
}

QTableWidgetItem *cell(const QString &text, bool mono, int align) {
    QTableWidgetItem *item = new QTableWidgetItem(text);
    if (mono) item->setFont(QFont(monoFamily(), 10));
    item->setTextAlignment(Qt::Alignment(align));
    return item;
}

void styleSeverityCell(QTableWidgetItem *item, int severity) {
    QColor c = severityColor(severity);
    item->setForeground(c);
    item->setFont(QFont(sansFamily(), 10, QFont::DemiBold));
}

void styleStatusCell(QTableWidgetItem *item, int status) {
    item->setForeground(statusColor(status));
    item->setFont(QFont(sansFamily(), 10, QFont::DemiBold));
}

void setRowHeightCompact(QTableWidget *table, int height) {
    table->verticalHeader()->setDefaultSectionSize(height);
}

} // namespace Ui
