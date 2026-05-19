#include "HistoryPanel.h"
#include "core/SubmissionRepository.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QMenu>
#include <QAction>
#include <QInputDialog>
#include <QLineEdit>
#include <QFileDialog>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDateTime>

HistoryPanel::HistoryPanel(QWidget* parent) : QWidget(parent) {
    setupUi();
}

void HistoryPanel::setupUi() {
    auto* v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(4);

    auto* header = new QHBoxLayout;
    auto* title = new QLabel("提交历史");
    title->setStyleSheet("font-size: 13px; font-weight: 500;");
    header->addWidget(title);
    header->addStretch();

    m_snapshotBtn = new QPushButton("📑 保存快照");
    m_snapshotBtn->setFlat(true);
    m_snapshotBtn->setStyleSheet("QPushButton { color: #185FA5; border: none; font-size: 11px; padding: 2px 8px; }"
                                 "QPushButton:hover { background: #EBF5FF; border-radius: 4px; }");
    connect(m_snapshotBtn, &QPushButton::clicked, this, &HistoryPanel::snapshotRequested);

    m_compareBtn = new QPushButton("⇄ 对比");
    m_compareBtn->setFlat(true);
    m_compareBtn->setStyleSheet("QPushButton { color: #6E6D68; border: none; font-size: 11px; padding: 2px 8px; }"
                                "QPushButton:hover { background: #F0F0F0; border-radius: 4px; }");
    m_compareBtn->setEnabled(false);
    connect(m_compareBtn, &QPushButton::clicked, this, [this]() {
        auto sel = m_table->selectionModel()->selectedRows();
        if (sel.size() >= 2) {
            int id1 = m_table->item(sel[0].row(), 0)->data(Qt::UserRole).toInt();
            int id2 = m_table->item(sel[1].row(), 0)->data(Qt::UserRole).toInt();
            emit compareRequested(id1, id2);
        }
    });

    m_exportBtn = new QPushButton("⬇ 导出");
    m_exportBtn->setFlat(true);
    m_exportBtn->setStyleSheet("QPushButton { color: #6E6D68; border: none; font-size: 11px; padding: 2px 8px; }"
                               "QPushButton:hover { background: #F0F0F0; border-radius: 4px; }");
    connect(m_exportBtn, &QPushButton::clicked, this, &HistoryPanel::exportRequested);

    header->addWidget(m_snapshotBtn);
    header->addWidget(m_compareBtn);
    header->addWidget(m_exportBtn);
    v->addLayout(header);

    auto* filterLayout = new QHBoxLayout;
    filterLayout->setSpacing(4);

    auto makeFilterBtn = [this, filterLayout](const QString& label, const QString& kind) -> QPushButton* {
        auto* btn = new QPushButton(label);
        btn->setFlat(true);
        btn->setCheckable(true);
        btn->setStyleSheet("QPushButton { color: #6E6D68; border: none; font-size: 11px; padding: 2px 8px; border-radius: 10px; }"
                           "QPushButton:checked { background: #1F1E1B; color: white; }"
                           "QPushButton:hover { background: #E0E0E0; }");
        connect(btn, &QPushButton::clicked, this, [this, kind]() { onFilterClicked(kind); });
        filterLayout->addWidget(btn);
        return btn;
    };

    m_filterAll    = makeFilterBtn("全部 0", "");
    m_filterManual = makeFilterBtn("手动 0", "manual");
    m_filterSubmit = makeFilterBtn("提交 0", "submit");
    m_filterRun    = makeFilterBtn("运行 0", "run");
    m_filterAuto   = makeFilterBtn("自动 0", "autosave");
    m_filterAll->setChecked(true);
    m_currentFilter = "";

    filterLayout->addStretch();
    v->addLayout(filterLayout);

    m_table = new QTableWidget;
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({
        "标记",
        "类型",
        "摘要",
        "时间",
        "分数"
    });
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_table->setColumnWidth(0, 70);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    m_table->setColumnWidth(1, 60);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    m_table->setColumnWidth(3, 100);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    m_table->setColumnWidth(4, 100);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setMaximumHeight(180);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    m_table->setStyleSheet(
        "QTableWidget { border: 0.5px solid rgba(0,0,0,0.08); border-radius: 4px; font-size: 12px; }"
        "QTableWidget::item { padding: 3px; }"
        "QTableWidget::item:selected { background: #E8F0FE; }"
    );

    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row) {
        auto* item = m_table->item(row, 0);
        if (!item) return;
        int subId = item->data(Qt::UserRole).toInt();
        auto result = QMessageBox::question(this,
            "载入历史版本",
            "当前未保存代码会先存为自动快照，确定载入此版本吗？");
        if (result == QMessageBox::Yes)
            emit versionSelected(subId);
    });

    connect(m_table, &QTableWidget::customContextMenuRequested, this, &HistoryPanel::onTableContextMenu);

    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
        int count = m_table->selectionModel()->selectedRows().count();
        m_compareBtn->setEnabled(count == 2);
    });

    v->addWidget(m_table);
}

void HistoryPanel::setProblemId(const QString& problemId) {
    m_problemId = problemId;
    refresh();
}

void HistoryPanel::onFilterClicked(const QString& kind) {
    m_currentFilter = kind;
    m_filterAll->setChecked(kind.isEmpty());
    m_filterManual->setChecked(kind == "manual");
    m_filterSubmit->setChecked(kind == "submit");
    m_filterRun->setChecked(kind == "run");
    m_filterAuto->setChecked(kind == "autosave");
    refresh();
}

void HistoryPanel::onTableContextMenu(const QPoint& pos) {
    int row = m_table->rowAt(pos.y());
    if (row < 0) return;

    auto* item = m_table->item(row, 0);
    if (!item) return;
    int subId = item->data(Qt::UserRole).toInt();

    QMenu menu(this);
    auto* markAction = menu.addAction("标记为快照");
    auto* noteAction = menu.addAction("添加备注");
    menu.addSeparator();
    auto* deleteAction = menu.addAction("删除");

    Submission sub = SubmissionRepository::byId(subId);
    bool isBest = sub.isBest;
    bool isManual = (sub.kind == "manual");

    if (isBest || isManual) deleteAction->setEnabled(false);

    auto* action = menu.exec(m_table->viewport()->mapToGlobal(pos));
    if (action == markAction) {
        SubmissionRepository::updateKind(subId, "manual");
        refresh();
    } else if (action == noteAction) {
        bool ok;
        QString note = QInputDialog::getText(this,
            "添加备注",
            "备注：",
            QLineEdit::Normal, QString(), &ok);
        if (ok) {
            SubmissionRepository::updateNote(subId, note);
            refresh();
        }
    } else if (action == deleteAction) {
        auto result = QMessageBox::question(this,
            "删除",
            "确定删除此记录吗？");
        if (result == QMessageBox::Yes) {
            SubmissionRepository::deleteIfSafe(subId);
            refresh();
        }
    }
}

void HistoryPanel::updateFilterCounts() {
    if (m_problemId.isEmpty()) return;

    auto counts = SubmissionRepository::countByKind(m_problemId);

    int total = 0, manual = 0, submit = 0, run = 0, autosave = 0;
    for (auto it = counts.begin(); it != counts.end(); ++it) {
        total += it.value();
        if (it.key() == "manual") manual = it.value();
        else if (it.key() == "submit") submit = it.value();
        else if (it.key() == "run") run = it.value();
        else if (it.key() == "autosave") autosave = it.value();
    }

    m_filterAll->setText(QString("全部 %1").arg(total));
    m_filterManual->setText(QString("手动 %1").arg(manual));
    m_filterSubmit->setText(QString("提交 %1").arg(submit));
    m_filterRun->setText(QString("运行 %1").arg(run));
    m_filterAuto->setText(QString("自动 %1").arg(autosave));
}

void HistoryPanel::refresh() {
    m_table->setRowCount(0);
    if (m_problemId.isEmpty()) return;

    updateFilterCounts();

    auto submissions = SubmissionRepository::byProblem(m_problemId);

    int row = 0;
    for (int i = 0; i < submissions.size(); ++i) {
        const auto& s = submissions[i];

        if (!m_currentFilter.isEmpty() && s.kind != m_currentFilter) continue;

        QString statusIcon;
        if (s.isBest) statusIcon = "★最佳";
        else if (s.kind == "manual") statusIcon = "📌快照";
        else if (s.kind == "submit") statusIcon = "✓提交";
        else if (s.kind == "run") statusIcon = "▶运行";
        else statusIcon = "💾自动";

        auto* statusItem = new QTableWidgetItem(statusIcon);
        statusItem->setData(Qt::UserRole, s.id);
        if (s.isBest) {
            QFont f = statusItem->font();
            f.setBold(true);
            statusItem->setFont(f);
            statusItem->setForeground(QColor("#3B6D11"));
        }

        QString kindText;
        QString kindColor;
        if (s.kind == "submit") { kindText = "提交"; kindColor = "#C27A1A"; }
        else if (s.kind == "manual") { kindText = "手动"; kindColor = "#185FA5"; }
        else if (s.kind == "run") { kindText = "运行"; kindColor = "#6E6D68"; }
        else { kindText = "自动"; kindColor = "#6E6D68"; }

        auto* kindItem = new QTableWidgetItem(kindText);
        kindItem->setForeground(QColor(kindColor));

        QString summary;
        if (s.kind == "manual" && !s.note.isEmpty()) summary = s.note.left(30);
        else if (s.kind == "run" && s.runStatus == "compile_error") summary = "编译错误";
        else if (s.kind == "run" && s.runStatus == "pass") summary = "通过";
        else if (s.kind == "run") summary = "运行失败";

        auto* summaryItem = new QTableWidgetItem(summary);

        QString timeText = s.createdAt.toString("MM/dd HH:mm");
        auto* timeItem = new QTableWidgetItem(timeText);

        QString scoreText;
        if (s.kind == "submit") {
            scoreText = QString("%1%2 %3/%4")
                .arg(s.score)
                .arg("分")
                .arg(s.testPassed)
                .arg(s.testTotal);
        } else if (s.kind == "run") {
            scoreText = (s.runStatus == "pass") ? "✓" : "✗";
        } else {
            scoreText = "—";
        }
        auto* scoreItem = new QTableWidgetItem(scoreText);
        if (s.kind == "submit" && s.score >= 60) scoreItem->setForeground(QColor("#3B6D11"));
        else if (s.kind == "submit") scoreItem->setForeground(QColor("#A32D2D"));

        m_table->insertRow(row);
        m_table->setItem(row, 0, statusItem);
        m_table->setItem(row, 1, kindItem);
        m_table->setItem(row, 2, summaryItem);
        m_table->setItem(row, 3, timeItem);
        m_table->setItem(row, 4, scoreItem);

        if (s.isBest) {
            for (int c = 0; c < 5; ++c) {
                if (auto* ci = m_table->item(row, c)) {
                    ci->setBackground(QColor("#EAF3DE"));
                }
            }
        }

        row++;
    }
}
