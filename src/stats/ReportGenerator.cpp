#include "ReportGenerator.h"
#include "core/Database.h"

#include <QApplication>
#include <QSqlQuery>
#include <QSqlError>
#include <QStringList>

QString ReportGenerator::escapeMd(const QString& s) {
    QString escaped = s;
    escaped.replace("\\", "\\\\");
    escaped.replace("|", "\\|");
    escaped.replace("*", "\\*");
    escaped.replace("_", "\\_");
    escaped.replace("#", "\\#");
    escaped.replace("`", "\\`");
    return escaped;
}

QString ReportGenerator::generateWeeklyReport() {
    QDate today = QDate::currentDate();
    QDate weekStart = today.addDays(-(today.dayOfWeek() - 1));
    QDate weekEnd = weekStart.addDays(6);
    return generateWeeklyReport(weekStart, weekEnd);
}

QString ReportGenerator::generateWeeklyReport(const QDate& weekStart, const QDate& weekEnd) {
    QSqlDatabase db = Database::instance().db();
    QString md;

    md += QString("# CodeLift ") + "学习周报" + "\n\n";
    md += QString("## %1 ~ %2\n\n").arg(weekStart.toString("yyyy-MM-dd"), weekEnd.toString("yyyy-MM-dd"));

    QSqlQuery q(db);

    q.prepare(R"SQL(
        SELECT COALESCE(SUM(duration_sec), 0) DIV 60,
               COUNT(DISTINCT problem_id),
               COUNT(DISTINCT DATE(started_at))
        FROM session
        WHERE started_at >= :start AND started_at < :end2
    )SQL");
    q.bindValue(":start", weekStart.toString("yyyy-MM-dd"));
    q.bindValue(":end2", weekEnd.addDays(1).toString("yyyy-MM-dd"));
    q.exec();
    q.next();
    int totalMin    = q.value(0).toInt();
    int problemsCnt = q.value(1).toInt();
    int activeDays  = q.value(2).toInt();

    q.prepare(R"SQL(
        SELECT COUNT(*) FROM submission
        WHERE created_at >= :start AND created_at < :end2
          AND kind IN ('submit', 'manual', 'run')
    )SQL");
    q.bindValue(":start", weekStart.toString("yyyy-MM-dd"));
    q.bindValue(":end2", weekEnd.addDays(1).toString("yyyy-MM-dd"));
    q.exec();
    q.next();
    int totalSub = q.value(0).toInt();

    int hours = totalMin / 60;
    int mins  = totalMin % 60;

    md += QString("### ") + "📊 学习概览" + "\n\n";
    md += QString("- %3 %4\n").arg("总学习时长",
                                    QString("%1 %2 %3 %4").arg(hours).arg("小时").arg(mins).arg("分钟"));
    md += QString("- %3 %4\n").arg("练习题目数",
                                    QString::number(problemsCnt));
    md += QString("- %3 %4\n").arg("提交次数",
                                    QString::number(totalSub));
    md += QString("- %3 %4\n\n").arg("活跃天数",
                                      QString("%1/%2").arg(activeDays).arg(7));

    md += QString("### ") + "🏆 本周完成题目" + "\n\n";

    q.prepare(R"SQL(
        SELECT s.problem_id, p.title, p.topic, p.difficulty,
               s.score, s.test_passed, s.test_total
        FROM submission s
        JOIN problem p ON s.problem_id = p.id
        WHERE s.created_at >= :start AND s.created_at < :end2
          AND s.kind = 'submit' AND s.is_best = 1
        ORDER BY s.created_at DESC
    )SQL");
    q.bindValue(":start", weekStart.toString("yyyy-MM-dd"));
    q.bindValue(":end2", weekEnd.addDays(1).toString("yyyy-MM-dd"));
    q.exec();

    bool hasCompleted = false;
    md += QString("| ") + "题目" + " | "
        + "章节" + " | "
        + "难度" + " | "
        + "分数" + " | "
        + "用例" + " |\n";
    md += "|------|------|------|------|------|\n";

    while (q.next()) {
        hasCompleted = true;
        QString title = escapeMd(q.value(1).toString());
        QString topic = escapeMd(q.value(2).toString());
        QString diff  = escapeMd(q.value(3).toString());
        int score = q.value(4).toInt();
        int passed = q.value(5).toInt();
        int total = q.value(6).toInt();

        md += QString("| %1 | %2 | %3 | %4 %5 | %6/%7 |\n")
                  .arg(title, topic, diff,
                       QString::number(score), "分",
                       QString::number(passed), QString::number(total));
    }

    if (!hasCompleted)
        md += "| (无) | | | | |\n";
    md += "\n";

    md += QString("### ") + "🔄 待复习题目" + "\n\n";

    q.prepare(R"SQL(
        SELECT s.problem_id, p.title, p.topic, s.score
        FROM submission s
        JOIN problem p ON s.problem_id = p.id
        WHERE s.created_at >= :start AND s.created_at < :end2
          AND s.kind = 'submit' AND s.is_best = 1 AND s.score < 60
        ORDER BY s.score ASC
    )SQL");
    q.bindValue(":start", weekStart.toString("yyyy-MM-dd"));
    q.bindValue(":end2", weekEnd.addDays(1).toString("yyyy-MM-dd"));
    q.exec();

    bool hasReview = false;
    while (q.next()) {
        hasReview = true;
        md += QString("- **%1** (%2) — %3 %4\n")
                  .arg(escapeMd(q.value(1).toString()),
                       escapeMd(q.value(2).toString()),
                       QString::number(q.value(3).toInt()),
                       "分");
    }
    if (!hasReview)
        md += "🎉 本周所有题目均已达标！\n";
    md += "\n";

    md += QString("### ") + "📈 每日学习时长" + "\n\n";
    md += QString("| ") + "日期" + " | "
        + "时长（分钟）" + " | "
        + "题目数" + " |\n";
    md += "|------|------|------|\n";

    for (QDate d = weekStart; d <= weekEnd; d = d.addDays(1)) {
        QSqlQuery dq(db);
        dq.prepare(R"SQL(
            SELECT COALESCE(SUM(duration_sec), 0) DIV 60,
                   COUNT(DISTINCT problem_id)
            FROM session
            WHERE DATE(started_at) = :day
        )SQL");
        dq.bindValue(":day", d.toString("yyyy-MM-dd"));
        dq.exec();
        dq.next();
        int dayMin = dq.value(0).toInt();
        int dayProblems = dq.value(1).toInt();

        QString bar;
        int blocks = qMin(dayMin / 5, 20);
        for (int i = 0; i < blocks; ++i) bar += "#";
        if (blocks < 20 && dayMin % 5 >= 2) bar += "-";

        md += QString("| %1 | %2 %3 | %4 |\n")
                  .arg(d.toString("MM-dd"),
                       QString::number(dayMin),
                       bar.isEmpty() ? "" : bar,
                       QString::number(dayProblems));
    }
    md += "\n";

    md += QString("### ") + "📚 涉及的章节" + "\n\n";

    q.prepare(R"SQL(
        SELECT DISTINCT p.topic
        FROM session s
        JOIN problem p ON s.problem_id = p.id
        WHERE s.started_at >= :start AND s.started_at < :end2
          AND s.problem_id IS NOT NULL
        ORDER BY p.topic
    )SQL");
    q.bindValue(":start", weekStart.toString("yyyy-MM-dd"));
    q.bindValue(":end2", weekEnd.addDays(1).toString("yyyy-MM-dd"));
    q.exec();

    bool hasTopics = false;
    while (q.next()) {
        hasTopics = true;
        md += QString("- %1\n").arg(escapeMd(q.value(0).toString()));
    }
    if (!hasTopics)
        md += "(本周无练习记录)\n";
    md += "\n---\n";
    md += QString("*%1*\n").arg(
        QString("由 CodeLift v%1 自动生成").arg(QApplication::applicationVersion()));

    return md;
}