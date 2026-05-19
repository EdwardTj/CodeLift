#pragma once

#include "Submission.h"
#include <QList>
#include <QMap>
#include <QPair>

class SubmissionRepository {
public:
    static int save(const Submission& s);
    static QList<Submission> byProblem(const QString& problemId);
    static QList<Submission> byDate(const QDate& date);
    static Submission bestOf(const QString& problemId);
    static void updateBestFlag(const QString& problemId);
    static void trimAutosaves(const QString& problemId, int maxKeep = 50);

    static Submission byId(int id);
    static QMap<QString, int> countByKind(const QString& problemId);
    static bool updateKind(int id, const QString& kind);
    static bool updateNote(int id, const QString& note);
    static bool deleteIfSafe(int id);
    static QList<Submission> byTopic(const QString& topic);
    static QList<QPair<QString, int>> topicCounts();
};
