#pragma once

#include <QWidget>

class QListWidget;
class QTableWidget;
class QTextBrowser;
class QSplitter;
class QLabel;

class CodeNotebook : public QWidget {
    Q_OBJECT

public:
    explicit CodeNotebook(QWidget* parent = nullptr);

    void refresh();

signals:
    void backRequested();
    void problemRequested(const QString& problemId, int submissionId);

private slots:
    void onChapterSelected(int row);
    void onSubmissionClicked(int row, int col);
    void onSubmissionDoubleClicked(int row, int col);

private:
    void setupUi();
    void loadChapters();
    void loadSubmissions(const QString& topic);

    QListWidget*   m_chapterList  = nullptr;
    QTableWidget*  m_table        = nullptr;
    QTextBrowser*  m_codeView     = nullptr;
    QSplitter*     m_splitter     = nullptr;
    QLabel*        m_chapterTitle = nullptr;
    QLabel*        m_infoLabel    = nullptr;

    QString m_currentTopic;
    QList<int> m_submissionIds;
};