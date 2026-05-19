#include "StreakService.h"
#include "core/Database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDate>
#include <QMap>

int StreakService::currentStreak() {
    QSqlDatabase db = Database::instance().db();
    QSqlQuery q(db);
    q.prepare(R"SQL(
        SELECT DISTINCT DATE(started_at) as day
        FROM session
        ORDER BY day DESC
    )SQL");
    q.exec();

    QDate today = QDate::currentDate();
    QDate expected = today;
    int streak = 0;
    bool foundToday = false;

    while (q.next()) {
        QDate d = q.value(0).toDate();
        if (!foundToday) {
            if (d == today) foundToday = true;
            else if (d == today.addDays(-1)) { foundToday = true; expected = today.addDays(-1); }
            else break;
        }
        if (d == expected) {
            streak++;
            expected = expected.addDays(-1);
        } else if (d < expected) {
            break;
        }
    }
    return streak;
}

int StreakService::longestStreak() {
    QSqlDatabase db = Database::instance().db();
    QSqlQuery q(db);
    q.prepare(R"SQL(
        SELECT DISTINCT DATE(started_at) as day
        FROM session
        ORDER BY day ASC
    )SQL");
    q.exec();

    QList<QDate> days;
    while (q.next()) days.append(q.value(0).toDate());

    if (days.isEmpty()) return 0;

    int longest = 1, current = 1;
    for (int i = 1; i < days.size(); ++i) {
        if (days[i] == days[i - 1].addDays(1)) {
            current++;
            longest = qMax(longest, current);
        } else {
            current = 1;
        }
    }
    return longest;
}

int StreakService::totalDays() {
    QSqlDatabase db = Database::instance().db();
    QSqlQuery q(db);
    q.exec("SELECT COUNT(DISTINCT DATE(started_at)) FROM session");
    q.next();
    return q.value(0).toInt();
}

int StreakService::totalProblems() {
    QSqlDatabase db = Database::instance().db();
    QSqlQuery q(db);
    q.exec("SELECT COUNT(DISTINCT problem_id) FROM session WHERE problem_id IS NOT NULL");
    q.next();
    return q.value(0).toInt();
}

int StreakService::totalPerfectScores() {
    QSqlDatabase db = Database::instance().db();
    QSqlQuery q(db);
    q.exec("SELECT COUNT(*) FROM submission WHERE kind='submit' AND is_best=1 AND score=100");
    q.next();
    return q.value(0).toInt();
}

QList<Badge> StreakService::allBadges() {
    int streak = currentStreak();
    int longest = longestStreak();
    int totalD = totalDays();
    int totalP = totalProblems();
    int perfect = totalPerfectScores();

    QList<Badge> badges = {
        {"streak_3",  "初出茅庐",   "连续学习 3 天",  "🌱",
         streak >= 3 || longest >= 3, ""},
        {"streak_7",  "持之以恒",   "连续学习 7 天",  "🔥",
         streak >= 7 || longest >= 7, ""},
        {"streak_30", "学习达人",   "累计学习 30 天", "⭐",
         totalD >= 30, ""},
        {"streak_100","百炼成钢",   "累计学习 100 天","💎",
         totalD >= 100, ""},
        {"problems_50", "题海无涯", "完成 50 道题目",  "📚",
         totalP >= 50, ""},
        {"perfect_10", "满分收割者","获得 10 次满分",  "🎯",
         perfect >= 10, ""},
        {"perfect_1",  "首战告捷",  "首次获得满分",    "🏆",
         perfect >= 1, ""},
    };

    return badges;
}