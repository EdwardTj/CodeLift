#pragma once

#include <QString>
#include <QList>
#include <QDate>

struct RecentEntry {
    QString problemId;
    QString title;
    QString status;
    int     score = 0;
    QString lastTouched;
};

struct ReviewSuggestion {
    QString problemId;
    QString title;
    int     daysSinceLastSolved = 0;
};

struct ChapterProgress {
    QString topic;
    int     total     = 0;
    int     completed = 0;
};

struct TodayStats {
    int minutes    = 0;
    int problems   = 0;
    int submissions = 0;
};

class StatsService {
public:
    static StatsService& instance();

    int todayMinutes() const;
    int currentStreak() const;
    int completedCount() const;
    int totalCount() const;
    int totalLines() const;

    QMap<QDate, int> dailyMinutesInRange(const QDate& from, const QDate& to) const;
    QList<RecentEntry> recentEntries(int limit = 3) const;
    QList<ReviewSuggestion> reviewSuggestions(int limit = 3) const;
    QList<ChapterProgress> chapterProgress() const;
    TodayStats todayStats() const;

private:
    StatsService() = default;
    ~StatsService() = default;
    StatsService(const StatsService&) = delete;
    StatsService& operator=(const StatsService&) = delete;
};
