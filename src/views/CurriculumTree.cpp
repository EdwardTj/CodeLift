#include "CurriculumTree.h"
#include "core/ProblemRepository.h"
#include "core/SubmissionRepository.h"

#include <QHeaderView>
#include <QDebug>

CurriculumTree::CurriculumTree(QWidget* parent) : QTreeWidget(parent) {
    header()->close();
    setIndentation(16);
    setAnimated(true);
    setStyleSheet(
        "QTreeWidget { border: none; font-size: 13px; }"
        "QTreeWidget::item { padding: 4px 2px; }"
        "QTreeWidget::item:hover { background: #F0F0F0; border-radius: 4px; }"
    );

    connect(this, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item) {
        QString pid = item->data(0, Qt::UserRole).toString();
        if (!pid.isEmpty()) emit problemActivated(pid);
    });

    refresh();
}

void CurriculumTree::refresh() {
    clear();

    auto topics = ProblemRepository::instance().allTopics();
    for (const auto& topic : topics) {
        auto* topicItem = new QTreeWidgetItem(this);
        topicItem->setText(0, topic);
        topicItem->setExpanded(true);
        topicItem->setForeground(0, QColor("#333"));

        QFont f = topicItem->font(0);
        f.setBold(true);
        topicItem->setFont(0, f);

        auto problems = ProblemRepository::instance().byTopic(topic);
        int completed = 0;

        for (const auto& p : problems) {
            auto* probItem = new QTreeWidgetItem(topicItem);

            auto best = SubmissionRepository::bestOf(p.id);
            QString icon;
            if (best.id > 0 && best.score >= 60) {
                icon = "✓ ";
                completed++;
            } else if (best.id > 0) {
                icon = "▶ ";
            } else {
                icon = "○ ";
            }

            probItem->setText(0, icon + p.title);
            probItem->setData(0, Qt::UserRole, p.id);

            if (icon.startsWith("✓")) probItem->setForeground(0, QColor("#3B6D11"));
            else if (icon.startsWith("▶")) probItem->setForeground(0, QColor("#1A6FC2"));
            else probItem->setForeground(0, QColor("#999"));
        }

        topicItem->setText(0, QString("%1  %2/%3").arg(topic)
                           .arg(completed).arg(problems.size()));
    }
}
