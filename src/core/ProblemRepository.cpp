#include "ProblemRepository.h"
#include "Database.h"

#include <QDir>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVariant>

ProblemRepository& ProblemRepository::instance() {
    static ProblemRepository inst;
    return inst;
}

int ProblemRepository::loadAll(const QString& dirPath) {
    m_problems.clear();
    QDir dir(dirPath);
    if (!dir.exists()) {
        qWarning() << "题目目录不存在:" << dirPath;
        return 0;
    }

    const auto files = dir.entryList({"*.json"}, QDir::Files, QDir::Name);
    for (const auto& fileName : files) {
        Problem p = Problem::fromJsonFile(dir.absoluteFilePath(fileName));
        if (p.isValid()) {
            m_problems.append(p);
        } else {
            qWarning() << "题目无效，跳过:" << fileName;
        }
    }

    qInfo() << "已加载" << m_problems.size() << "道题目";
    return m_problems.size();
}

void ProblemRepository::syncToDatabase() {
    QSqlQuery q(Database::instance().db());
    for (const auto& p : m_problems) {
        q.prepare(R"SQL(
            INSERT INTO problem (id, title, difficulty, topic, tags, manualAnchor,
                                 descriptionMd, starterCode, referenceCode, hints,
                                 testCases, expectedLinesRange)
            VALUES (:id, :title, :diff, :topic, :tags, :anchor,
                    :descMd, :starter, :refCode, :hints,
                    :testCases, :linesRange)
            ON DUPLICATE KEY UPDATE
                title               = VALUES(title),
                difficulty           = VALUES(difficulty),
                topic                = VALUES(topic),
                tags                 = VALUES(tags),
                manualAnchor         = VALUES(manualAnchor),
                descriptionMd        = VALUES(descriptionMd),
                starterCode          = VALUES(starterCode),
                referenceCode        = VALUES(referenceCode),
                hints                = VALUES(hints),
                testCases            = VALUES(testCases),
                expectedLinesRange   = VALUES(expectedLinesRange)
        )SQL");
        q.bindValue(":id",         p.id);
        q.bindValue(":title",      p.title);
        q.bindValue(":diff",       p.difficulty);
        q.bindValue(":topic",      p.topic);
        q.bindValue(":tags",       p.tags.join(","));
        q.bindValue(":anchor",     p.manualAnchor);
        q.bindValue(":descMd",     p.descriptionMd);
        q.bindValue(":starter",    p.starterCode);
        q.bindValue(":refCode",    p.referenceCode);

        QStringList hintList;
        for (const auto& h : p.hints)
            hintList << h;
        q.bindValue(":hints",      hintList.join("\n---\n"));

        QStringList tcParts;
        for (const auto& tc : p.testCases)
            tcParts << tc.stdinData + "|||" + tc.expectedStdout;
        q.bindValue(":testCases",  tcParts.join("\n===\n"));

        q.bindValue(":linesRange", QString("%1-%2").arg(p.expectedLinesMin).arg(p.expectedLinesMax));

        if (!q.exec())
            qWarning() << "同步 problem 失败:" << p.id << q.lastError().text();
    }
}

Problem ProblemRepository::problem(const QString& id) const {
    for (const auto& p : m_problems)
        if (p.id == id) return p;
    return Problem{};
}

QList<Problem> ProblemRepository::all() const {
    return m_problems;
}

QList<Problem> ProblemRepository::byTopic(const QString& topic) const {
    QList<Problem> result;
    for (const auto& p : m_problems)
        if (p.topic == topic) result.append(p);
    return result;
}

QStringList ProblemRepository::allTopics() const {
    QStringList topics;
    for (const auto& p : m_problems)
        if (!topics.contains(p.topic)) topics.append(p.topic);
    return topics;
}

int ProblemRepository::count() const {
    return m_problems.size();
}

QList<QPair<QString, QString>> ProblemRepository::problemsByManualAnchor(const QString& anchorPrefix) const {
    QList<QPair<QString, QString>> result;
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT p.id, p.title FROM problem p "
              "WHERE p.manualAnchor LIKE :anchor "
              "ORDER BY p.id LIMIT 5");
    q.bindValue(":anchor", anchorPrefix + "%");
    if (q.exec()) {
        while (q.next())
            result.append({q.value(0).toString(), q.value(1).toString()});
    }
    return result;
}

QString ProblemRepository::loadNote(const QString& problemId) {
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT content_md FROM note WHERE problem_id = :pid ORDER BY updated_at DESC LIMIT 1");
    q.bindValue(":pid", problemId);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return QString();
}

void ProblemRepository::saveNote(const QString& problemId, const QString& contentMd) {
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        INSERT INTO note (problem_id, content_md)
        VALUES (:pid, :content)
        ON DUPLICATE KEY UPDATE content_md = VALUES(content_md)
    )SQL");
    q.bindValue(":pid", problemId);
    q.bindValue(":content", contentMd);
    q.exec();
}

void ProblemRepository::upsertReview(const QString& problemId, int errors) {
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        INSERT INTO review (problem_id, last_solved, error_count, next_due)
        VALUES (:pid, NOW(), :errors,
                DATE_ADD(NOW(), INTERVAL CASE WHEN :errors2 = 0 THEN 7 ELSE 1 END DAY))
        ON DUPLICATE KEY UPDATE
            last_solved = VALUES(last_solved),
            error_count = VALUES(error_count),
            next_due    = VALUES(next_due)
    )SQL");
    q.bindValue(":pid",     problemId);
    q.bindValue(":errors",  errors);
    q.bindValue(":errors2", errors);
    q.exec();
}
