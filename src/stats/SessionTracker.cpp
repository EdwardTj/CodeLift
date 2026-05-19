#include "SessionTracker.h"
#include "core/Database.h"

#include <QApplication>
#include <QSqlQuery>
#include <QTimer>
#include <QDebug>

SessionTracker::SessionTracker(QObject* parent) : QObject(parent) {
    m_idleTimer = new QTimer(this);
    m_idleTimer->setSingleShot(true);
    connect(m_idleTimer, &QTimer::timeout, this, [this]() {
        if (m_active) endSession();
    });

    connect(qApp, &QApplication::focusChanged,
            this, &SessionTracker::onApplicationFocusChanged);
}

void SessionTracker::setActiveProblem(const QString& problemId) {
    if (m_activeProblem == problemId) return;
    if (m_active) endSession();
    m_activeProblem = problemId;
    startSession();
}

QString SessionTracker::activeProblem() const {
    return m_activeProblem;
}

void SessionTracker::onApplicationFocusChanged(QWidget* old, QWidget* now) {
    Q_UNUSED(old)
    if (now) {
        if (!m_active) startSession();
        m_idleTimer->start(IDLE_TIMEOUT_MS);
    } else {
        m_idleTimer->start(IDLE_TIMEOUT_MS);
    }
}

void SessionTracker::startSession() {
    m_sessionStart = QDateTime::currentDateTime();
    m_active = true;
}

void SessionTracker::endSession() {
    if (!m_active) return;
    m_active = false;

    int durationSec = m_sessionStart.secsTo(QDateTime::currentDateTime());
    if (durationSec < 5) return;

    if (!Database::instance().isConnected()) {
        qWarning() << "SessionTracker: 数据库未连接，会话时长" << durationSec << "秒未被记录";
        return;
    }

    QSqlQuery q(Database::instance().db());
    q.prepare(R"SQL(
        INSERT INTO session (started_at, ended_at, problem_id, duration_sec)
        VALUES (:start, :end, :pid, :dur)
    )SQL");
    q.bindValue(":start", m_sessionStart.toString("yyyy-MM-dd HH:mm:ss"));
    q.bindValue(":end",   QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    q.bindValue(":pid",   m_activeProblem.isEmpty() ? QVariant() : m_activeProblem);
    q.bindValue(":dur",   durationSec);
    q.exec();
}
