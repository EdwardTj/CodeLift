#include "ReviewService.h"
#include "core/Database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDate>
#include <QMap>
#include <QSet>

QList<Recommendation> ReviewService::recommendations(int count) {
    QList<Recommendation> all;
    all.append(failedProblems());
    all.append(untouchedProblems(7));
    all.append(weakTopicProblems());
    all = deduplicate(all);

    std::sort(all.begin(), all.end(),
              [](const Recommendation& a, const Recommendation& b) {
                  return a.priority > b.priority;
              });

    return all.mid(0, count);
}

QList<Recommendation> ReviewService::failedProblems() {
    QSqlDatabase db = Database::instance().db();
    QList<Recommendation> result;

    QSqlQuery q(db);
    q.prepare(R"SQL(
        SELECT s.problem_id, p.title, p.topic, s.score
        FROM submission s
        JOIN problem p ON s.problem_id = p.id
        WHERE s.kind = 'submit' AND s.is_best = 1 AND s.score < 60
        ORDER BY s.score ASC
        LIMIT 5
    )SQL");
    q.exec();

    while (q.next()) {
        Recommendation r;
        r.problemId = q.value(0).toString();
        r.title     = q.value(1).toString();
        r.topic     = q.value(2).toString();
        r.bestScore = q.value(3).toInt();
        r.reason    = QString("得分较低 (%1分)").arg(r.bestScore);
        r.priority  = 100 - r.bestScore;
        result.append(r);
    }
    return result;
}

QList<Recommendation> ReviewService::untouchedProblems(int days) {
    QSqlDatabase db = Database::instance().db();
    QList<Recommendation> result;
    QDate cutoff = QDate::currentDate().addDays(-days);

    QSqlQuery q(db);

    QSet<QString> recentlyDone;
    q.prepare(R"SQL(
        SELECT DISTINCT s.problem_id FROM submission s
        WHERE s.created_at >= :cutoff
    )SQL");
    q.bindValue(":cutoff", cutoff.toString("yyyy-MM-dd"));
    q.exec();
    while (q.next()) recentlyDone.insert(q.value(0).toString());

    q.prepare("SELECT p.id, p.title, p.topic FROM problem p ORDER BY p.id");
    q.exec();
    while (q.next()) {
        QString id = q.value(0).toString();
        if (!recentlyDone.contains(id)) {
            Recommendation r;
            r.problemId = id;
            r.title     = q.value(1).toString();
            r.topic     = q.value(2).toString();
            r.reason    = QString("已有 %1 天未练习").arg(days);
            r.priority  = 60;
            result.append(r);
        }
    }
    return result.mid(0, 5);
}

QList<Recommendation> ReviewService::weakTopicProblems() {
    QSqlDatabase db = Database::instance().db();
    QList<Recommendation> result;

    QSqlQuery q(db);
    q.prepare(R"SQL(
        SELECT p.topic, AVG(s.score) as avg_score, COUNT(DISTINCT s.problem_id) as cnt
        FROM submission s
        JOIN problem p ON s.problem_id = p.id
        WHERE s.kind = 'submit' AND s.is_best = 1
        GROUP BY p.topic
        HAVING avg_score < 80 AND cnt >= 2
        ORDER BY avg_score ASC
        LIMIT 3
    )SQL");
    q.exec();

    while (q.next()) {
        QString topic = q.value(0).toString();
        int avgScore = q.value(1).toInt();

        QSqlQuery pq(db);
        pq.prepare(R"SQL(
            SELECT p.id, p.title, s.score
            FROM submission s
            JOIN problem p ON s.problem_id = p.id
            WHERE p.topic = :topic AND s.kind = 'submit' AND s.is_best = 1
            ORDER BY s.score ASC
            LIMIT 2
        )SQL");
        pq.bindValue(":topic", topic);
        pq.exec();

        while (pq.next()) {
            Recommendation r;
            r.problemId = pq.value(0).toString();
            r.title     = pq.value(1).toString();
            r.topic     = topic;
            r.bestScore = pq.value(2).toInt();
            r.reason    = QString("章节平均分 %1%2").arg(avgScore).arg(" 分，需加强");
            r.priority  = 80 - avgScore;
            result.append(r);
        }
    }
    return result;
}

QList<Recommendation> ReviewService::deduplicate(const QList<Recommendation>& list) {
    QList<Recommendation> result;
    QSet<QString> seen;
    for (const auto& r : list) {
        if (!seen.contains(r.problemId)) {
            seen.insert(r.problemId);
            result.append(r);
        }
    }
    return result;
}