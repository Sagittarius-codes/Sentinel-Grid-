#ifndef SYSTEM_PAGE_H
#define SYSTEM_PAGE_H

#include <QWidget>
#include "UiCommon.h"

class QLabel;
class QPlainTextEdit;
class QTableWidget;
class QCheckBox;

// System / persistence page: save & load the six text files, reset state,
// inspect data-file status and live runtime diagnostics, toggle trace options.
class SystemPage : public QWidget {
public:
    explicit SystemPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    void saveState();
    void loadState();
    void resetEverything();
    void resetNetwork();
    void refreshFiles();
    void refreshDiagnostics();
    void syncToggles();

    Ui::AppContext ctx_;
    QLabel *statusBanner_ = nullptr;
    QTableWidget *filesTable_ = nullptr;
    QTableWidget *diagTable_ = nullptr;
    QPlainTextEdit *logBox_ = nullptr;
    QCheckBox *verboseCheck_ = nullptr;
    QCheckBox *recordCheck_ = nullptr;
    QLabel *dataNote_ = nullptr;
};

#endif // SYSTEM_PAGE_H
