#pragma once

#include "Problem.h"
#include <QList>
#include <QPair>

class ProblemRepository {
public:
    static ProblemRepository& instance();

    int loadAll(const QString& dirPath);
    void syncToDatabase();
    Problem problem(const QString& id) const;
    QList<Problem> all() const;
    QList<Problem> byTopic(const QString& topic) const;
    QStringList allTopics() const;
    int count() const;

    QList<QPair<QString, QString>> problemsByManualAnchor(const QString& anchorPrefix) const;

    static QString loadNote(const QString& problemId);
    static void saveNote(const QString& problemId, const QString& contentMd);
    static void upsertReview(const QString& problemId, int errors);

private:
    ProblemRepository() = default;
    ~ProblemRepository() = default;
    ProblemRepository(const ProblemRepository&) = delete;
    ProblemRepository& operator=(const ProblemRepository&) = delete;

    QList<Problem> m_problems;
};
