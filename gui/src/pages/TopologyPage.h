#ifndef TOPOLOGY_PAGE_H
#define TOPOLOGY_PAGE_H

#include <QWidget>
#include "UiCommon.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class QTableWidget;
class TopologyMap;

// Module 1 in the GUI: interactive topology canvas, device/link editing and
// BFS / DFS / Dijkstra / Prim / connectivity tools backed by the adjacency list.
class TopologyPage : public QWidget {
public:
    explicit TopologyPage(const Ui::AppContext &ctx, QWidget *parent = nullptr);
    void refresh();

private:
    void addDeviceDialog();
    void removeDeviceDialog();
    void addLinkDialog();
    void removeLinkDialog();
    void toggleDeviceDialog();
    void toggleLinkDialog();
    void runAlgorithm();
    void onMapClick(int index);
    void rebuildCombos();
    void refreshTables();
    void showResult(const QString &text);

    Ui::AppContext ctx_;
    TopologyMap *map_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *selectionLabel_ = nullptr;
    QComboBox *algoCombo_ = nullptr;
    QComboBox *srcCombo_ = nullptr;
    QComboBox *dstCombo_ = nullptr;
    QLabel *dstLabel_ = nullptr;
    QPushButton *runBtn_ = nullptr;
    QPlainTextEdit *resultBox_ = nullptr;
    QTabWidget *tabs_ = nullptr;
    QTableWidget *devicesTable_ = nullptr;
    QTableWidget *linksTable_ = nullptr;
    bool updating_ = false;
};

#endif // TOPOLOGY_PAGE_H
