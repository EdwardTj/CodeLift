#include "SubmissionRepository.h"
#include "Database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDate>
#include <QDebug>
#include <QPair>

int SubmissionRepository::save(const Submission& s) {
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        INSERT INTO submission (problem_id, code, kind, run_status,
                               test_passed, test_total, score, note, is_best)
        VALUES (:pid, :code, :kind, :status, :tp, :tt, :score, :note, :best)
    )SQL");
    q.bindValue(":pid",   s.problemId);
    q.bindValue(":code",  s.code);
    q.bindValue(":kind",  s.kind);
    q.bindValue(":status", s.runStatus);
    q.bindValue(":tp",    s.testPassed);
    q.bindValue(":tt",    s.testTotal);
    q.bindValue(":score", s.score);
    q.bindValue(":note",  s.note);
    q.bindValue(":best",  s.isBest ? 1 : 0);

    if (!q.exec()) {
        qWarning() << "保存 submission 失败:" << q.lastError().text();
        return -1;
    }

    int newId = q.lastInsertId().toInt();

    if (s.kind == "submit")
        updateBestFlag(s.problemId);
    else if (s.kind == "autosave")
        trimAutosaves(s.problemId);

    return newId;
}

QList<Submission> SubmissionRepository::byProblem(const QString& problemId) {
    QList<Submission> list;
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT * FROM submission WHERE problem_id = :pid ORDER BY created_at DESC");
    q.bindValue(":pid", problemId);
    if (!q.exec()) return list;

    while (q.next()) {
        Submission s;
        s.id          = q.value("id").toInt();
        s.problemId   = q.value("problem_id").toString();
        s.code        = q.value("code").toString();
        s.createdAt   = q.value("created_at").toDateTime();
        s.kind        = q.value("kind").toString();
        s.runStatus   = q.value("run_status").toString();
        s.testPassed  = q.value("test_passed").toInt();
        s.testTotal   = q.value("test_total").toInt();
        s.score       = q.value("score").toInt();
        s.note        = q.value("note").toString();
        s.isBest      = q.value("is_best").toInt() == 1;
        list.append(s);
    }
    return list;
}

QList<Submission> SubmissionRepository::byDate(const QDate& date) {
    QList<Submission> list;
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT s.problem_id, p.title, s.kind, s.score, s.run_status, s.created_at "
              "FROM submission s LEFT JOIN problem p ON s.problem_id = p.id "
              "WHERE DATE(s.created_at) = :day ORDER BY s.created_at DESC");
    q.bindValue(":day", date.toString("yyyy-MM-dd"));
    if (!q.exec()) return list;

    while (q.next()) {
        Submission s;
        s.problemId   = q.value("problem_id").toString();
        s.code.clear();
        s.createdAt   = q.value("created_at").toDateTime();
        s.kind        = q.value("kind").toString();
        s.runStatus   = q.value("run_status").toString();
        s.score       = q.value("score").toInt();
        s.title       = q.value("title").toString();
        list.append(s);
    }
    return list;
}

Submission SubmissionRepository::bestOf(const QString& problemId) {
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT * FROM submission WHERE problem_id = :pid AND is_best = 1 "
              "ORDER BY score DESC LIMIT 1");
    q.bindValue(":pid", problemId);
    if (!q.exec() || !q.next()) return Submission{};

    Submission s;
    s.id          = q.value("id").toInt();
    s.problemId   = q.value("problem_id").toString();
    s.code        = q.value("code").toString();
    s.createdAt   = q.value("created_at").toDateTime();
    s.kind        = q.value("kind").toString();
    s.runStatus   = q.value("run_status").toString();
    s.testPassed  = q.value("test_passed").toInt();
    s.testTotal   = q.value("test_total").toInt();
    s.score       = q.value("score").toInt();
    s.note        = q.value("note").toString();
    s.isBest      = true;
    return s;
}

void SubmissionRepository::updateBestFlag(const QString& problemId) {
    QSqlQuery q(Database::instance().db());
    q.prepare("UPDATE submission SET is_best = 0 WHERE problem_id = :pid");
    q.bindValue(":pid", problemId);
    q.exec();

    q.prepare(R"SQL(
        UPDATE submission SET is_best = 1
        WHERE problem_id = :pid
        ORDER BY score DESC, created_at DESC
        LIMIT 1
    )SQL");
    q.bindValue(":pid", problemId);
    q.exec();
}

void SubmissionRepository::trimAutosaves(const QString& problemId, int maxKeep) {
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        DELETE FROM submission
        WHERE kind = 'autosave' AND problem_id = :pid
        AND id <= (
            SELECT COALESCE(MIN(keep_id), -1) FROM (
                SELECT id AS keep_id FROM submission
                WHERE kind = 'autosave' AND problem_id = :pid2
                ORDER BY created_at DESC
                LIMIT 1 OFFSET :lim
            ) AS keep
        )
    )SQL");
    q.bindValue(":pid",  problemId);
    q.bindValue(":pid2", problemId);
    q.bindValue(":lim",  maxKeep);
    q.exec();
}

Submission SubmissionRepository::byId(int id) {
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT code, is_best, kind FROM submission WHERE id = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        Submission s;
        s.id     = id;
        s.code   = q.value(0).toString();
        s.isBest = q.value(1).toBool();
        s.kind   = q.value(2).toString();
        return s;
    }
    return Submission{};
}

QMap<QString, int> SubmissionRepository::countByKind(const QString& problemId) {
    QMap<QString, int> counts;
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT kind, COUNT(*) FROM submission WHERE problem_id = :pid GROUP BY kind");
    q.bindValue(":pid", problemId);
    if (q.exec()) {
        while (q.next())
            counts[q.value(0).toString()] = q.value(1).toInt();
    }
    return counts;
}

bool SubmissionRepository::updateKind(int id, const QString& kind) {
    QSqlQuery q(Database::instance().db());
    q.prepare("UPDATE submission SET kind = :kind, note = COALESCE(note, '') WHERE id = :id");
    q.bindValue(":kind", kind);
    q.bindValue(":id", id);
    return q.exec();
}

bool SubmissionRepository::updateNote(int id, const QString& note) {
    QSqlQuery q(Database::instance().db());
    q.prepare("UPDATE submission SET note = :note WHERE id = :id");
    q.bindValue(":note", note);
    q.bindValue(":id", id);
    return q.exec();
}

bool SubmissionRepository::deleteIfSafe(int id) {
    QSqlQuery q(Database::instance().db());
    q.prepare("DELETE FROM submission WHERE id = :id AND is_best = 0 AND kind != 'manual'");
    q.bindValue(":id", id);
    return q.exec();
}

QList<Submission> SubmissionRepository::byTopic(const QString& topic) {
    QList<Submission> list;
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        SELECT s.id, s.problem_id, p.title, s.kind,
               s.score, s.test_passed, s.test_total,
               s.run_status, s.created_at, s.code
        FROM submission s
        JOIN problem p ON s.problem_id = p.id
        WHERE p.topic = :topic AND s.kind IN ('submit', 'manual', 'run')
        ORDER BY s.created_at DESC
    )SQL");
    q.bindValue(":topic", topic);
    if (!q.exec()) return list;

    while (q.next()) {
        Submission s;
        s.id          = q.value(0).toInt();
        s.problemId   = q.value(1).toString();
        s.title       = q.value(2).toString();
        s.kind        = q.value(3).toString();
        s.score       = q.value(4).toInt();
        s.testPassed  = q.value(5).toInt();
        s.testTotal   = q.value(6).toInt();
        s.runStatus   = q.value(7).toString();
        s.createdAt   = q.value(8).toDateTime();
        s.code        = q.value(9).toString();
        list.append(s);
    }
    return list;
}

QList<QPair<QString, int>> SubmissionRepository::topicCounts() {
    QList<QPair<QString, int>> result;
    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        SELECT p.topic, COUNT(DISTINCT s.problem_id) AS cnt
        FROM submission s
        JOIN problem p ON s.problem_id = p.id
        WHERE s.kind IN ('submit', 'manual', 'run')
        GROUP BY p.topic
        ORDER BY p.topic
    )SQL");
    if (q.exec()) {
        while (q.next())
            result.append({q.value(0).toString(), q.value(1).toInt()});
    }
    return result;
}
