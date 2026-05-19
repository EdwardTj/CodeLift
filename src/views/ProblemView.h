#pragma once

#include <QWidget>
#include "core/Problem.h"

class CodeEditor;
class CompilerRunner;
class HistoryPanel;

class QTextBrowser;
class QTabWidget;
class QPlainTextEdit;
class QPushButton;
class QLabel;
class QTimer;
class QLineEdit;

class ProblemView : public QWidget {
    Q_OBJECT

public:
    explicit ProblemView(QWidget* parent = nullptr);

    bool loadProblem(const QString& problemId);
    void loadSubmissionCode(int submissionId);

signals:
    void backRequested();
    void manualAnchorRequested(const QString& anchor);

private slots:
    void onRunClicked();
    void onSubmitClicked();
    void onCompareReferenceClicked();
    void onAutosave(const QString& code);
    void onSaveSnapshot();
    void onUnlockHint();
    void onReferenceClicked();
    void onNoteClicked();

    void onCompileStarted();
    void onCompileFinished(bool success, const QString& errorOutput);
    void onRunStarted();
    void onRunFinished(int exitCode, const QString& stdoutData, const QString& stderrData);
    void onRunTimedOut();

    void checkCodeStyle();
    void onTimerTick();

private:
    void setupUi();
    QWidget* buildLeftPanel();
    QWidget* buildRightPanel();

    void renderProblem();
    void setBusy(bool busy);
    void appendOutput(const QString& text, const QString& color = QString());
    void showAutosaveHint();
    void updateHintsDisplay();

    Problem m_problem;

    QTextBrowser   *m_description    = nullptr;
    QLabel         *m_breadcrumb     = nullptr;
    QLabel         *m_timerLabel     = nullptr;
    QLabel         *m_editorStatus   = nullptr;
    QLabel         *m_dirtyIndicator = nullptr;

    QWidget        *m_knowledgeCard  = nullptr;
    QLabel         *m_knowledgeLabel = nullptr;
    QWidget        *m_hintsPanel     = nullptr;
    QLabel         *m_hintsLabel     = nullptr;
    QPushButton    *m_unlockHintBtn  = nullptr;
    QPushButton    *m_hintsToggleBtn = nullptr;
    bool            m_hintsExpanded  = false;
    QWidget        *m_ioExamplePanel = nullptr;

    CodeEditor     *m_editor         = nullptr;
    QTabWidget     *m_outputTabs     = nullptr;
    QPlainTextEdit *m_outputText     = nullptr;
    QPlainTextEdit *m_compileText    = nullptr;
    QPlainTextEdit *m_testText       = nullptr;
    QPlainTextEdit *m_stdinInput     = nullptr;
    QPushButton    *m_runBtn         = nullptr;
    QPushButton    *m_submitBtn      = nullptr;
    QPushButton    *m_compareBtn     = nullptr;
    QLabel         *m_runStatusLabel = nullptr;

    CompilerRunner *m_runner         = nullptr;
    HistoryPanel   *m_history        = nullptr;

    QTimer         *m_sessionTimer   = nullptr;
    int             m_sessionSeconds = 0;

    int  m_hintsUnlocked = 0;
    bool m_submitting     = false;
    bool m_busy           = false;
    bool m_referenceViewed = false;
};
