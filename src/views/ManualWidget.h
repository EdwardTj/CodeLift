#pragma once

#include <QWidget>

class QTextBrowser;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class ManualWidget : public QWidget {
    Q_OBJECT

public:
    explicit ManualWidget(QWidget* parent = nullptr);

    void navigateToAnchor(const QString& anchor);

signals:
    void problemAnchorRequested(const QString& problemId);

private slots:
    void onSearchChanged(const QString& text);
    void onTreeItemClicked(QTreeWidgetItem* item, int column);

private:
    void setupUi();
    void loadManualStructure();
    void searchManual(const QString& query);

    QTreeWidget*  m_tree    = nullptr;
    QTextBrowser* m_content = nullptr;
    QLineEdit*    m_search  = nullptr;
    QString       m_manualDir;
};
