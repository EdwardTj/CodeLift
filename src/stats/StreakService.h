#pragma once

#include <QString>
#include <QList>

struct Badge {
    QString id;
    QString name;
    QString description;
    QString icon;
    bool unlocked = false;
    QString unlockedAt;
};

class StreakService {
public:
    static int currentStreak();
    static int longestStreak();
    static int totalDays();
    static int totalProblems();
    static int totalPerfectScores();
    static QList<Badge> allBadges();

private:
    StreakService() = delete;
};