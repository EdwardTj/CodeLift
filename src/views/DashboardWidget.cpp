#include "DashboardWidget.h"
#include "CurriculumTree.h"
#include "HeatmapWidget.h"
#include "stats/StatsService.h"
#include "stats/ReviewService.h"
#include "stats/StreakService.h"
#include "core/Database.h"
#include "core/SubmissionRepository.h"

#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QDate>
#include <QPushButton>
#include <QMessageBox>
#include <QSqlQuery>
#include <QtMath>
#include <QProgressBar>

DashboardWidget::DashboardWidget(QWidget* parent) : QWidget(parent) {
    setupUi();
}

void DashboardWidget::setupUi() {
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* topBar = new QHBoxLayout;
    topBar->setContentsMargins(12, 8, 12, 8);

    auto* logoLabel = new QLabel("<b>C++ 学习器</b>  v1.4");
    logoLabel->setStyleSheet("font-size: 14px; color: #1F1E1B;");

    topBar->addWidget(logoLabel);
    topBar->addStretch();

    auto* manualBtn = new QPushButton("📖 手册");
    manualBtn->setFlat(true);
    manualBtn->setStyleSheet("QPushButton { color: #185FA5; border: none; font-size: 13px; padding: 4px 12px; }"
                             "QPushButton:hover { background: #EBF5FF; border-radius: 4px; }");
    connect(manualBtn, &QPushButton::clicked, this, &DashboardWidget::manualRequested);

    auto* notebookBtn = new QPushButton("📚 代码本");
    notebookBtn->setFlat(true);
    notebookBtn->setStyleSheet("QPushButton { color: #8A1AC2; border: none; font-size: 13px; padding: 4px 12px; }"
                               "QPushButton:hover { background: #F3E8FF; border-radius: 4px; }");
    connect(notebookBtn, &QPushButton::clicked, this, &DashboardWidget::notebookRequested);

    auto* memVizBtn = new QPushButton("🧠 内存可视化");
    memVizBtn->setFlat(true);
    memVizBtn->setStyleSheet("QPushButton { color: #C27A1A; border: none; font-size: 13px; padding: 4px 12px; }"
                             "QPushButton:hover { background: #FFF3E0; border-radius: 4px; }");
    connect(memVizBtn, &QPushButton::clicked, this, &DashboardWidget::memoryVizRequested);

    auto* reportBtn = new QPushButton("📋 导出周报");
    reportBtn->setFlat(true);
    reportBtn->setStyleSheet("QPushButton { color: #6E6D68; border: none; font-size: 13px; padding: 4px 12px; }"
                             "QPushButton:hover { background: #F0F0F0; border-radius: 4px; }");
    connect(reportBtn, &QPushButton::clicked, this, &DashboardWidget::reportExportRequested);

    auto* timelineBtn = new QPushButton("🕐 C++ 时间线");
    timelineBtn->setFlat(true);
    timelineBtn->setStyleSheet("QPushButton { color: #E65100; border: none; font-size: 13px; padding: 4px 12px; }"
                               "QPushButton:hover { background: #FFF3E0; border-radius: 4px; }");
    connect(timelineBtn, &QPushButton::clicked, this, &DashboardWidget::cppTimelineRequested);

    auto* settingsBtn = new QPushButton("⚙ 设置");
    settingsBtn->setFlat(true);
    settingsBtn->setStyleSheet("QPushButton { color: #6E6D68; border: none; font-size: 13px; padding: 4px 12px; }"
                               "QPushButton:hover { background: #F0F0F0; border-radius: 4px; }");
    connect(settingsBtn, &QPushButton::clicked, this, &DashboardWidget::settingsRequested);

    topBar->addWidget(manualBtn);
    topBar->addWidget(notebookBtn);
    topBar->addWidget(memVizBtn);
    topBar->addWidget(reportBtn);
    topBar->addWidget(timelineBtn);
    topBar->addWidget(settingsBtn);
    rootLayout->addLayout(topBar);

    auto* separator = new QFrame;
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet("QFrame { color: rgba(0,0,0,0.08); }");
    rootLayout->addWidget(separator);

    auto* bodyLayout = new QHBoxLayout;
    bodyLayout->setContentsMargins(12, 12, 12, 12);
    bodyLayout->setSpacing(12);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(buildLeftPanel());
    splitter->addWidget(buildRightPanel());
    splitter->setSizes({260, 800});
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    bodyLayout->addWidget(splitter);
    rootLayout->addLayout(bodyLayout, 1);
}

QWidget* DashboardWidget::buildLeftPanel() {
    auto* panel = new QWidget;
    auto* v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 0, 0);

    auto* title = new QLabel("学习路径");
    title->setStyleSheet("color: #6E6D68; font-size: 11px; text-transform: uppercase;");
    v->addWidget(title);

    m_tree = new CurriculumTree;
    connect(m_tree, &CurriculumTree::problemActivated,
            this, &DashboardWidget::problemSelected);
    v->addWidget(m_tree, 1);

    return panel;
}

QWidget* DashboardWidget::buildRightPanel() {
    auto* panel = new QWidget;
    auto* v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(16);

    auto* metricsRow = new QHBoxLayout;
    metricsRow->setSpacing(12);
    metricsRow->addWidget(buildMetricCard("今日学习", "0 分钟", "#3B6D11"));
    metricsRow->addWidget(buildMetricCard("连续打卡", "0 天", "#C27A1A"));
    metricsRow->addWidget(buildMetricCard("已完成", "0 / 0", "#1A6FC2"));
    metricsRow->addWidget(buildMetricCard("代码行数", "0", "#8A1AC2"));
    v->addLayout(metricsRow);

    m_heatmap = new HeatmapWidget;
    auto* heatmapFrame = new QFrame;
    heatmapFrame->setStyleSheet("QFrame { background: white; border: 0.5px solid rgba(0,0,0,0.08); border-radius: 8px; padding: 12px; }");
    auto* heatmapLayout = new QVBoxLayout(heatmapFrame);
    heatmapLayout->setContentsMargins(0, 0, 0, 0);
    auto* heatmapTitle = new QLabel("学习日历 · 近 8 周");
    heatmapTitle->setStyleSheet("font-size: 13px; font-weight: 500;");
    heatmapLayout->addWidget(heatmapTitle);
    heatmapLayout->addWidget(m_heatmap);
    connect(m_heatmap, &HeatmapWidget::dateClicked, this, &DashboardWidget::onHeatmapDateClicked);
    v->addWidget(heatmapFrame);

    auto* chapterFrame = new QFrame;
    chapterFrame->setStyleSheet("QFrame { background: white; border: 0.5px solid rgba(0,0,0,0.08); border-radius: 8px; padding: 12px; }");
    auto* chapterLayout = new QVBoxLayout(chapterFrame);
    chapterLayout->setContentsMargins(0, 0, 0, 0);
    chapterLayout->addWidget(new QLabel("章节进度"));
    m_chapterProgressLayout = new QVBoxLayout;
    chapterLayout->addLayout(m_chapterProgressLayout);
    v->addWidget(chapterFrame);

    auto* bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(12);

    auto* recentFrame = new QFrame;
    recentFrame->setStyleSheet("QFrame { background: white; border: 0.5px solid rgba(0,0,0,0.08); border-radius: 8px; padding: 12px; }");
    auto* recentLayout = new QVBoxLayout(recentFrame);
    recentLayout->setContentsMargins(0, 0, 0, 0);
    recentLayout->addWidget(new QLabel("最近练习"));
    m_recentLayout = recentLayout;
    recentLayout->addStretch();
    bottomRow->addWidget(recentFrame);

    auto* reviewFrame = new QFrame;
    reviewFrame->setStyleSheet("QFrame { background: white; border: 0.5px solid rgba(0,0,0,0.08); border-radius: 8px; padding: 12px; }");
    auto* reviewLayout = new QVBoxLayout(reviewFrame);
    reviewLayout->setContentsMargins(0, 0, 0, 0);
    reviewLayout->addWidget(new QLabel("建议复习"));
    m_reviewLayout = reviewLayout;
    reviewLayout->addStretch();
    bottomRow->addWidget(reviewFrame);

    v->addLayout(bottomRow);

    auto* recommendFrame = new QFrame;
    recommendFrame->setStyleSheet("QFrame { background: white; border: 0.5px solid rgba(0,0,0,0.08); border-radius: 8px; padding: 12px; }");
    auto* recommendOuter = new QVBoxLayout(recommendFrame);
    recommendOuter->setContentsMargins(0, 0, 0, 0);
    auto* recommendTitle = new QLabel("🤖 智能复习推荐");
    recommendTitle->setStyleSheet("font-size: 13px; font-weight: 500;");
    recommendOuter->addWidget(recommendTitle);
    m_recommendLayout = new QVBoxLayout;
    recommendOuter->addLayout(m_recommendLayout);
    v->addWidget(recommendFrame);

    auto* badgeFrame = new QFrame;
    badgeFrame->setStyleSheet("QFrame { background: white; border: 0.5px solid rgba(0,0,0,0.08); border-radius: 8px; padding: 12px; }");
    auto* badgeOuter = new QVBoxLayout(badgeFrame);
    badgeOuter->setContentsMargins(0, 0, 0, 0);
    auto* badgeTitle = new QLabel("🏅 成就徽章");
    badgeTitle->setStyleSheet("font-size: 13px; font-weight: 500;");
    badgeOuter->addWidget(badgeTitle);
    m_badgeLayout = new QVBoxLayout;
    badgeOuter->addLayout(m_badgeLayout);
    v->addWidget(badgeFrame);

    return panel;
}

QWidget* DashboardWidget::buildMetricCard(const QString& label, const QString& value, const QString& color) {
    auto* card = new QFrame;
    card->setStyleSheet(QString(
        "QFrame { background: white; border: 0.5px solid rgba(0,0,0,0.08); "
        "border-radius: 8px; padding: 12px; }"
    ));

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    auto* valLabel = new QLabel(value);
    valLabel->setStyleSheet(QString("font-size: 22px; font-weight: 500; color: %1;").arg(color));
    layout->addWidget(valLabel);

    auto* lblLabel = new QLabel(label);
    lblLabel->setStyleSheet("font-size: 12px; color: #6E6D68;");
    layout->addWidget(lblLabel);

    if (label == "今日学习") m_todayLabel = valLabel;
    else if (label == "连续打卡") m_streakLabel = valLabel;
    else if (label == "已完成") m_doneLabel = valLabel;
    else if (label == "代码行数") m_linesLabel = valLabel;

    return card;
}

void DashboardWidget::loadMetrics() {
    auto& stats = StatsService::instance();

    m_todayLabel->setText(QString("%1 分钟").arg(stats.todayMinutes()));
    m_streakLabel->setText(QString("%1 天").arg(stats.currentStreak()));
    m_doneLabel->setText(QString("%1 / %2").arg(stats.completedCount()).arg(stats.totalCount()));
    m_linesLabel->setText(QString::number(stats.totalLines()));

    QDate to = QDate::currentDate();
    QDate from = to.addDays(-55);
    m_heatmap->setData(stats.dailyMinutesInRange(from, to));

    while (m_recentLayout->count() > 1) {
        QLayoutItem* item = m_recentLayout->takeAt(1);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    auto recentEntries = stats.recentEntries(5);
    for (const auto& e : recentEntries) {
        QString statusIcon = e.status == "passed" ? "✓" :
                             e.status == "failed" ? "✗" : "▶";
        QString color = e.status == "passed" ? "#3B6D11" :
                        e.status == "failed" ? "#A32D2D" : "#C27A1A";
        auto* btn = new QPushButton(QString("%1 %2  %3分").arg(statusIcon, e.title).arg(e.score));
        btn->setFlat(true);
        btn->setStyleSheet(QString("QPushButton { text-align: left; color: %1; border: none; font-size: 12px; padding: 2px 4px; }"
                                   "QPushButton:hover { background: #F0F0F0; border-radius: 4px; }").arg(color));
        QString pid = e.problemId;
        connect(btn, &QPushButton::clicked, this, [this, pid]() {
            emit problemSelected(pid);
        });
        m_recentLayout->addWidget(btn);
    }

    while (m_reviewLayout->count() > 1) {
        QLayoutItem* item = m_reviewLayout->takeAt(1);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    auto suggestions = stats.reviewSuggestions(5);
    for (const auto& s : suggestions) {
        QString urgency = s.daysSinceLastSolved > 7 ? "🔴" :
                          s.daysSinceLastSolved > 3 ? "🟡" : "🟢";
        auto* btn = new QPushButton(QString("%1 %2 (%3天)").arg(urgency, s.title).arg(s.daysSinceLastSolved));
        btn->setFlat(true);
        btn->setStyleSheet("QPushButton { text-align: left; color: #1F1E1B; border: none; font-size: 12px; padding: 2px 4px; }"
                           "QPushButton:hover { background: #F0F0F0; border-radius: 4px; }");
        QString pid = s.problemId;
        connect(btn, &QPushButton::clicked, this, [this, pid]() {
            emit problemSelected(pid);
        });
        m_reviewLayout->addWidget(btn);
    }

    while (m_recommendLayout->count() > 0) {
        QLayoutItem* item = m_recommendLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    auto recs = ReviewService::recommendations(5);
    if (recs.isEmpty()) {
        auto* empty = new QLabel("太棒了！暂时没有需要复习的题目 🎉");
        empty->setStyleSheet("font-size: 11px; color: #9E9E9E; padding: 8px 4px;");
        m_recommendLayout->addWidget(empty);
    } else {
        for (const auto& r : recs) {
            auto* card = new QFrame;
            card->setStyleSheet("QFrame { background: #F8F9FA; border: 1px solid #E8E8E4; border-radius: 6px; padding: 8px; }"
                                "QFrame:hover { border-color: #1A6FC2; background: #EBF5FF; }");
            card->setCursor(Qt::PointingHandCursor);
            auto* cl = new QHBoxLayout(card);
            cl->setContentsMargins(0, 0, 0, 0);

            QString emoji = r.bestScore >= 80 ? "✅" : r.bestScore >= 60 ? "⚠️" : "❌";
            auto* titleLabel = new QLabel(QString("%1 <b>%2</b>").arg(emoji, r.title));
            titleLabel->setStyleSheet("font-size: 12px;");
            cl->addWidget(titleLabel);

            cl->addStretch();

            auto* reasonLabel = new QLabel(r.reason);
            reasonLabel->setStyleSheet("font-size: 10px; color: #9E9E9E;");
            cl->addWidget(reasonLabel);

            auto* goBtn = new QPushButton("去做 →");
            goBtn->setFlat(true);
            goBtn->setStyleSheet("QPushButton { color: #185FA5; font-size: 11px; padding: 2px 8px; }"
                                 "QPushButton:hover { text-decoration: underline; }");
            cl->addWidget(goBtn);

            QString pid = r.problemId;
            connect(goBtn, &QPushButton::clicked, this, [this, pid]() {
                emit problemSelected(pid);
            });

            m_recommendLayout->addWidget(card);
        }
    }

    while (m_badgeLayout->count() > 0) {
        QLayoutItem* item = m_badgeLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    auto badges = StreakService::allBadges();
    auto* badgeRow = new QHBoxLayout;
    badgeRow->setSpacing(8);
    for (const auto& b : badges) {
        auto* badge = new QFrame;
        if (b.unlocked) {
            badge->setStyleSheet("QFrame { background: #FFF8E1; border: 1px solid #FFD54F; border-radius: 8px; padding: 6px 10px; }");
        } else {
            badge->setStyleSheet("QFrame { background: #F5F5F5; border: 1px solid #E0E0E0; border-radius: 8px; padding: 6px 10px; }");
        }
        auto* bl = new QVBoxLayout(badge);
        bl->setContentsMargins(0, 0, 0, 0);
        bl->setSpacing(2);

        auto* iconLabel = new QLabel(QString("%1 %2").arg(b.icon, b.name));
        iconLabel->setStyleSheet(QString("font-size: 12px; font-weight: 500; color: %1;")
                                     .arg(b.unlocked ? "#1F1E1B" : "#BDBDBD"));
        bl->addWidget(iconLabel);

        auto* descLabel = new QLabel(b.description);
        descLabel->setStyleSheet(QString("font-size: 10px; color: %1;")
                                     .arg(b.unlocked ? "#6E6D68" : "#BDBDBD"));
        bl->addWidget(descLabel);

        badgeRow->addWidget(badge);
    }
    badgeRow->addStretch();
    m_badgeLayout->addLayout(badgeRow);

    m_tree->refresh();

    while (m_chapterProgressLayout->count() > 0) {
        QLayoutItem* item = m_chapterProgressLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    auto chapters = stats.chapterProgress();
    static const QColor barColors[] = {
        QColor("#1A6FC2"), QColor("#C27A1A"), QColor("#3B6D11"),
        QColor("#8A1AC2"), QColor("#A32D2D"), QColor("#1A9C84")
    };
    int ci = 0;

    for (const auto& cp : chapters) {
        auto* row = new QHBoxLayout;
        row->setSpacing(8);

        auto* name = new QLabel(cp.topic);
        name->setStyleSheet("font-size: 11px; color: #6E6D68; min-width: 64px;");
        row->addWidget(name);

        auto* bar = new QProgressBar;
        bar->setRange(0, cp.total > 0 ? cp.total : 1);
        bar->setValue(cp.completed);
        bar->setTextVisible(true);
        bar->setFormat(QString("%1/%2").arg(cp.completed).arg(cp.total));
        bar->setFixedHeight(16);
        QString color = (ci < 6) ? barColors[ci].name() : "#1A6FC2";
        bar->setStyleSheet(QString(
            "QProgressBar { background: #F0F0F0; border-radius: 4px; text-align: center; font-size: 10px; }"
            "QProgressBar::chunk { background: %1; border-radius: 4px; }").arg(color));
        row->addWidget(bar, 1);

        m_chapterProgressLayout->addLayout(row);
        ++ci;
    }
}

void DashboardWidget::refreshAll() {
    loadMetrics();
}

void DashboardWidget::onHeatmapDateClicked(const QDate& date) {
    auto entries = SubmissionRepository::byDate(date);

    QString detail;
    for (const auto& s : entries) {
        QString title = s.note.isEmpty() ? s.problemId : s.note;
        QString line = QString("· %1").arg(title);
        if (s.kind == "submit") line += QString("  %1分").arg(s.score);
        else if (s.kind == "run") line += s.runStatus == "pass" ? "  ✓" : "  ✗";
        detail += line + "\n";
    }

    if (detail.isEmpty()) detail = "当日无学习记录";

    QMessageBox::information(this,
        date.toString("yyyy-MM-dd"),
        QString("%1 %2\n\n%3").arg(date.toString("yyyy-MM-dd"), "学习详情", detail));
}
