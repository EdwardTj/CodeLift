#pragma once

#include <QWidget>

class QTableWidget;
class QPushButton;
class QMenu;

class HistoryPanel : public QWidget {
    Q_OBJECT

public:
    explicit HistoryPanel(QWidget* parent = nullptr);

    void setProblemId(const QString& problemId);
    void refresh();

signals:
    void versionSelected(int submissionId);
    void snapshotRequested();
    void compareRequested(int id1, int id2);
    void exportRequested();

private slots:
    void onFilterClicked(const QString& kind);
    void onTableContextMenu(const QPoint& pos);

private:
    void setupUi();
    void updateFilterCounts();

    QTableWidget* m_table      = nullptr;
    QWidget*      m_filterBar  = nullptr;
    QString       m_problemId;
    QString       m_currentFilter;
    QPushButton*  m_filterAll    = nullptr;
    QPushButton*  m_filterManual = nullptr;
    QPushButton*  m_filterSubmit = nullptr;
    QPushButton*  m_filterRun    = nullptr;
    QPushButton*  m_filterAuto   = nullptr;
    QPushButton*  m_snapshotBtn  = nullptr;
    QPushButton*  m_compareBtn   = nullptr;
    QPushButton*  m_exportBtn    = nullptr;
};
