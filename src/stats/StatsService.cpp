#include "StatsService.h"
#include "core/Database.h"
#include "core/ProblemRepository.h"
#include "StreakService.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDate>

StatsService& StatsService::instance() {
    static StatsService inst;
    return inst;
}

int StatsService::todayMinutes() const {
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        SELECT COALESCE(SUM(duration_sec), 0) / 60
        FROM session
        WHERE DATE(started_at) = CURDATE()
    )SQL");
    if (q.exec() && q.next()) return q.value(0).toInt();
    return 0;
}

int StatsService::currentStreak() const {
    return StreakService::currentStreak();
}

int StatsService::completedCount() const {
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT COUNT(DISTINCT problem_id) FROM submission WHERE is_best = 1 AND score >= 60");
    if (q.exec() && q.next()) return q.value(0).toInt();
    return 0;
}

int StatsService::totalCount() const {
    return ProblemRepository::instance().count();
}

int StatsService::totalLines() const {
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT SUM(LENGTH(code) - LENGTH(REPLACE(code, CHAR(10), '')) + 1) "
              "FROM submission WHERE kind = 'submit'");
    if (q.exec() && q.next()) return q.value(0).toInt();
    return 0;
}

QMap<QDate, int> StatsService::dailyMinutesInRange(const QDate& from, const QDate& to) const {
    QMap<QDate, int> result;
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        SELECT DATE(started_at) AS day, SUM(duration_sec) / 60 AS minutes
        FROM session
        WHERE DATE(started_at) BETWEEN :from AND :to
        GROUP BY DATE(started_at)
    )SQL");
    q.bindValue(":from", from.toString(Qt::ISODate));
    q.bindValue(":to",   to.toString(Qt::ISODate));

    if (q.exec()) {
        while (q.next())
            result[q.value(0).toDate()] = q.value(1).toInt();
    }
    return result;
}

QList<RecentEntry> StatsService::recentEntries(int limit) const {
    QList<RecentEntry> list;
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        SELECT s.problem_id, p.title,
               CASE WHEN s.is_best = 1 AND s.score >= 60 THEN 'passed'
                    WHEN s.run_status = 'compile_error' THEN 'failed'
                    ELSE 'in_progress' END AS status,
               s.score, s.created_at AS last_touched
        FROM submission s
        LEFT JOIN problem p ON s.problem_id = p.id
        WHERE s.id IN (
            SELECT MAX(id) FROM submission GROUP BY problem_id
        )
        ORDER BY last_touched DESC
        LIMIT :lim
    )SQL");
    q.bindValue(":lim", limit);

    if (q.exec()) {
        while (q.next()) {
            RecentEntry e;
            e.problemId   = q.value(0).toString();
            e.title       = q.value(1).toString();
            e.status      = q.value(2).toString();
            e.score       = q.value(3).toInt();
            e.lastTouched = q.value(4).toDateTime().toString("MM/dd HH:mm");
            list.append(e);
        }
    }
    return list;
}

QList<ReviewSuggestion> StatsService::reviewSuggestions(int limit) const {
    QList<ReviewSuggestion> list;
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        SELECT r.problem_id, p.title, DATEDIFF(CURDATE(), r.last_solved) AS days
        FROM review r
        LEFT JOIN problem p ON r.problem_id = p.id
        WHERE r.next_due <= CURDATE() OR r.last_solved IS NULL
        ORDER BY (r.error_count * 2 + DATEDIFF(CURDATE(), COALESCE(r.last_solved, '2000-01-01'))) DESC
        LIMIT :lim
    )SQL");
    q.bindValue(":lim", limit);

    if (q.exec()) {
        while (q.next()) {
            ReviewSuggestion s;
            s.problemId            = q.value(0).toString();
            s.title                = q.value(1).toString();
            s.daysSinceLastSolved  = q.value(2).toInt();
            list.append(s);
        }
    }
    return list;
}

QList<ChapterProgress> StatsService::chapterProgress() const {
    QList<ChapterProgress> list;
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        SELECT p.topic,
               COUNT(*) AS total,
               COUNT(DISTINCT CASE WHEN s.is_best = 1 AND s.score >= 60 THEN s.problem_id END) AS completed
        FROM problem p
        LEFT JOIN submission s ON s.problem_id = p.id
        GROUP BY p.topic
        ORDER BY p.topic
    )SQL");

    if (q.exec()) {
        while (q.next()) {
            ChapterProgress c;
            c.topic     = q.value(0).toString();
            c.total     = q.value(1).toInt();
            c.completed = q.value(2).toInt();
            list.append(c);
        }
    }
    return list;
}

TodayStats StatsService::todayStats() const {
    TodayStats ts;
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        SELECT
            COALESCE(SUM(duration_sec), 0) / 60 AS minutes,
            COUNT(DISTINCT problem_id) AS problems,
            (SELECT COUNT(*) FROM submission WHERE DATE(created_at) = CURDATE()) AS submissions
        FROM session
        WHERE DATE(started_at) = CURDATE()
    )SQL");
    if (q.exec() && q.next()) {
        ts.minutes     = q.value(0).toInt();
        ts.problems    = q.value(1).toInt();
        ts.submissions = q.value(2).toInt();
    }

    return ts;
}
