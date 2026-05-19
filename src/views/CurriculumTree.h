#pragma once

#include <QTreeWidget>

class CurriculumTree : public QTreeWidget {
    Q_OBJECT

public:
    explicit CurriculumTree(QWidget* parent = nullptr);

    void refresh();

signals:
    void problemActivated(const QString& problemId);
};
