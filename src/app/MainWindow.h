#pragma once

#include <QMainWindow>

class QStackedWidget;
class DashboardWidget;
class ProblemView;
class ManualWidget;
class CodeNotebook;
class MemoryVisualizer;
class CppTimelineWidget;
class SessionTracker;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void setSessionTracker(SessionTracker* tracker);

private slots:
    void showDashboard();
    void showProblem(const QString& problemId);
    void showNotebookProblem(const QString& problemId, int submissionId);
    void showManual();
    void showManualAnchor(const QString& anchor);
    void showNotebook();
    void showMemoryViz();
    void showCppTimeline();
    void exportWeeklyReport();
    void showSettings();
    void showAboutDialog();

private:
    void setupUi();
    void setupMenu();

    QStackedWidget *m_stack          = nullptr;
    DashboardWidget *m_dashboard     = nullptr;
    ProblemView    *m_problemView    = nullptr;
    ManualWidget   *m_manualWidget   = nullptr;
    CodeNotebook   *m_notebook       = nullptr;
    MemoryVisualizer *m_memoryViz    = nullptr;
    CppTimelineWidget *m_timeline    = nullptr;
    SessionTracker *m_sessionTracker = nullptr;
};
