#pragma once

#include <QWidget>

class CurriculumTree;
class HeatmapWidget;
class QLabel;
class QVBoxLayout;

class DashboardWidget : public QWidget {
    Q_OBJECT

public:
    explicit DashboardWidget(QWidget* parent = nullptr);

    void refreshAll();

signals:
    void problemSelected(const QString& problemId);
    void manualRequested();
    void settingsRequested();
    void notebookRequested();
    void memoryVizRequested();
    void reportExportRequested();
    void cppTimelineRequested();

private:
    void setupUi();
    QWidget* buildLeftPanel();
    QWidget* buildRightPanel();
    QWidget* buildMetricCard(const QString& label, const QString& value, const QString& color);
    void loadMetrics();
    void onHeatmapDateClicked(const QDate& date);

    CurriculumTree* m_tree = nullptr;
    HeatmapWidget*  m_heatmap = nullptr;

    QLabel* m_todayLabel   = nullptr;
    QLabel* m_streakLabel  = nullptr;
    QLabel* m_doneLabel    = nullptr;
    QLabel* m_linesLabel   = nullptr;

    QVBoxLayout* m_recentLayout = nullptr;
    QVBoxLayout* m_reviewLayout          = nullptr;
    QVBoxLayout* m_recommendLayout       = nullptr;
    QVBoxLayout* m_badgeLayout           = nullptr;
    QVBoxLayout* m_chapterProgressLayout = nullptr;
};
