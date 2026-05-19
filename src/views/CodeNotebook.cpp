#include "CodeNotebook.h"
#include "core/SubmissionRepository.h"
#include "core/ProblemRepository.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QListWidget>
#include <QTableWidget>
#include <QTextBrowser>
#include <QLabel>
#include <QHeaderView>
#include <QPushButton>
#include <QFrame>
#include <QFont>
#include <QDateTime>

CodeNotebook::CodeNotebook(QWidget* parent) : QWidget(parent) {
    setupUi();
}

void CodeNotebook::setupUi() {
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* topBar = new QHBoxLayout;
    topBar->setContentsMargins(12, 8, 12, 8);

    auto* backBtn = new QPushButton("← 仪表盘");
    backBtn->setFlat(true);
    backBtn->setStyleSheet("QPushButton { color: #185FA5; border: none; font-size: 13px; padding: 4px 12px; }"
                           "QPushButton:hover { background: #EBF5FF; border-radius: 4px; }");
    connect(backBtn, &QPushButton::clicked, this, &CodeNotebook::backRequested);

    auto* titleLabel = new QLabel("📚 我的代码本");
    titleLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #1F1E1B;");

    m_infoLabel = new QLabel;
    m_infoLabel->setStyleSheet("font-size: 12px; color: #9E9E9E;");

    topBar->addWidget(backBtn);
    topBar->addWidget(titleLabel);
    topBar->addStretch();
    topBar->addWidget(m_infoLabel);
    rootLayout->addLayout(topBar);

    auto* separator = new QFrame;
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet("QFrame { color: rgba(0,0,0,0.08); }");
    rootLayout->addWidget(separator);

    m_splitter = new QSplitter(Qt::Horizontal, this);

    auto* leftPanel = new QWidget;
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(8, 8, 8, 8);

    auto* chapterLabel = new QLabel("章节");
    chapterLabel->setStyleSheet("color: #6E6D68; font-size: 11px; text-transform: uppercase;");
    leftLayout->addWidget(chapterLabel);

    m_chapterList = new QListWidget;
    m_chapterList->setStyleSheet(
        "QListWidget { border: none; background: transparent; }"
        "QListWidget::item { padding: 8px 12px; border-radius: 4px; font-size: 12px; }"
        "QListWidget::item:hover { background: #F0F0F0; }"
        "QListWidget::item:selected { background: #EBF5FF; color: #185FA5; }");
    connect(m_chapterList, &QListWidget::currentRowChanged,
            this, &CodeNotebook::onChapterSelected);
    leftLayout->addWidget(m_chapterList, 1);

    auto* rightPanel = new QWidget;
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(8);

    m_chapterTitle = new QLabel;
    m_chapterTitle->setStyleSheet("font-size: 14px; font-weight: 500; color: #1F1E1B; padding: 4px 0;");
    rightLayout->addWidget(m_chapterTitle);

    m_table = new QTableWidget;
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({
        "题目",
        "类型",
        "时间",
        "分数"
    });
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    m_table->setColumnWidth(1, 60);
    m_table->setColumnWidth(2, 130);
    m_table->setColumnWidth(3, 60);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    m_table->setStyleSheet(
        "QTableWidget { border: none; font-size: 12px; }"
        "QTableWidget::item { padding: 8px 12px; border-bottom: 1px solid #F0F0F0; }"
        "QTableWidget::item:selected { background: #EBF5FF; color: #1F1E1B; }"
        "QHeaderView::section { background: #FAFAF9; border: none; border-bottom: 2px solid #E0E0E0; "
        "  padding: 8px 12px; font-size: 11px; font-weight: bold; color: #6E6D68; }");
    connect(m_table, &QTableWidget::cellClicked,
            this, &CodeNotebook::onSubmissionClicked);
    connect(m_table, &QTableWidget::cellDoubleClicked,
            this, &CodeNotebook::onSubmissionDoubleClicked);
    rightLayout->addWidget(m_table, 2);

    m_codeView = new QTextBrowser;
    m_codeView->setStyleSheet(
        "QTextBrowser { background: #1E1E1E; color: #D4D4D4; border-radius: 6px; "
        "font-family: 'Consolas', 'Cascadia Code', monospace; font-size: 12px; padding: 10px; }");
    m_codeView->setPlaceholderText("点击左侧提交记录查看代码");
    rightLayout->addWidget(m_codeView, 3);

    m_splitter->addWidget(leftPanel);
    m_splitter->addWidget(rightPanel);
    m_splitter->setSizes({200, 800});
    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 1);

    rootLayout->addWidget(m_splitter, 1);
}

void CodeNotebook::refresh() {
    loadChapters();
}

void CodeNotebook::loadChapters() {
    m_chapterList->clear();

    auto topicCounts = SubmissionRepository::topicCounts();
    for (const auto& tc : topicCounts)
        m_chapterList->addItem(QString("%1  (%2)").arg(tc.first).arg(tc.second));

    int totalSubmissions = 0;
    if (m_chapterList->count() > 0) {
        m_chapterList->setCurrentRow(0);
        for (int i = 0; i < m_chapterList->count(); ++i) {
            QString text = m_chapterList->item(i)->text();
            int start = text.lastIndexOf('(');
            if (start > 0) {
                bool ok;
                int n = text.mid(start + 1).remove(')').toInt(&ok);
                if (ok) totalSubmissions += n;
            }
        }
    }

    m_infoLabel->setText(QString("共 %1 个章节, %2 条记录")
                         .arg(m_chapterList->count()).arg(totalSubmissions));
}

void CodeNotebook::loadSubmissions(const QString& topic) {
    m_table->setRowCount(0);
    m_submissionIds.clear();
    m_codeView->clear();

    m_currentTopic = topic;
    m_chapterTitle->setText(topic);

    auto submissions = SubmissionRepository::byTopic(topic);

    for (const auto& s : submissions) {
        int row = m_table->rowCount();
        m_table->insertRow(row);
        m_submissionIds.append(s.id);

        QString kindText;
        QColor kindColor;
        if (s.kind == "submit") {
            kindText = "提交";
            kindColor = QColor("#C27A1A");
        } else if (s.kind == "manual") {
            kindText = "手动";
            kindColor = QColor("#1A6FC2");
        } else {
            kindText = "运行";
            kindColor = QColor("#6E6D68");
        }

        auto* titleItem = new QTableWidgetItem(s.title);
        titleItem->setData(Qt::UserRole, s.problemId);

        auto* kindItem = new QTableWidgetItem(kindText);
        kindItem->setForeground(kindColor);

        auto* timeItem = new QTableWidgetItem(s.createdAt.toString("MM-dd HH:mm"));

        QString scoreText;
        if (s.kind == "submit") {
            scoreText = QString("%1%2  %3/%4").arg(s.score).arg("分").arg(s.testPassed).arg(s.testTotal);
        } else if (s.kind == "run") {
            scoreText = (s.runStatus == "pass" ? "✓" : "✗");
        } else {
            scoreText = "—";
        }
        auto* scoreItem = new QTableWidgetItem(scoreText);

        if (s.kind == "submit" && s.score >= 60) {
            titleItem->setForeground(QColor("#3B6D11"));
            scoreItem->setForeground(QColor("#3B6D11"));
        }

        m_table->setItem(row, 0, titleItem);
        m_table->setItem(row, 1, kindItem);
        m_table->setItem(row, 2, timeItem);
        m_table->setItem(row, 3, scoreItem);
    }
}

void CodeNotebook::onChapterSelected(int row) {
    if (row < 0 || row >= m_chapterList->count()) return;
    QString text = m_chapterList->item(row)->text();
    int paren = text.lastIndexOf('(');
    QString topic = (paren > 0) ? text.left(paren).trimmed() : text;
    loadSubmissions(topic);
}

void CodeNotebook::onSubmissionClicked(int row, int) {
    if (row < 0 || row >= m_submissionIds.size()) return;

    Submission sub = SubmissionRepository::byId(m_submissionIds[row]);
    if (sub.id != -1)
        m_codeView->setPlainText(sub.code);
}

void CodeNotebook::onSubmissionDoubleClicked(int row, int) {
    if (row < 0 || row >= m_submissionIds.size() || row >= m_table->rowCount()) return;

    QString problemId = m_table->item(row, 0)->data(Qt::UserRole).toString();
    int submissionId = m_submissionIds[row];
    emit problemRequested(problemId, submissionId);
}