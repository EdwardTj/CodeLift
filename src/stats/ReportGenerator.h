#pragma once

#include <QString>
#include <QDate>

class ReportGenerator {
public:
    static QString generateWeeklyReport(const QDate& weekStart, const QDate& weekEnd);
    static QString generateWeeklyReport();

private:
    ReportGenerator() = delete;

    static QString escapeMd(const QString& s);
};