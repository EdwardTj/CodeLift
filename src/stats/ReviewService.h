#pragma once

#include <QString>
#include <QList>

struct Recommendation {
    QString problemId;
    QString title;
    QString topic;
    int bestScore = 0;
    QString reason;
    int priority = 0;
};

class ReviewService {
public:
    static QList<Recommendation> recommendations(int count = 5);

private:
    ReviewService() = delete;
    static QList<Recommendation> failedProblems();
    static QList<Recommendation> untouchedProblems(int days);
    static QList<Recommendation> weakTopicProblems();
    static QList<Recommendation> deduplicate(const QList<Recommendation>& list);
};