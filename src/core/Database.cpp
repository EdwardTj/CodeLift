#include "Database.h"
#include "AppConfig.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Database& Database::instance() {
    static Database inst;
    return inst;
}

bool Database::open() {
    if (!QSqlDatabase::isDriverAvailable("QMYSQL")) {
        qCritical() << "QMYSQL 驱动不可用，请确认 Qt MySQL 插件已安装";
        return false;
    }

    if (!ensureDatabaseExists())
        return false;

    if (m_db.isOpen())
        return true;

    if (QSqlDatabase::contains("codelift_main"))
        QSqlDatabase::removeDatabase("codelift_main");

    auto& cfg = AppConfig::instance();
    m_db = QSqlDatabase::addDatabase("QMYSQL", "codelift_main");
    m_db.setHostName(cfg.dbHost());
    m_db.setPort(cfg.dbPort());
    m_db.setDatabaseName(cfg.dbName());
    m_db.setUserName(cfg.dbUser());
    m_db.setPassword(cfg.dbPassword());

    if (!m_db.open()) {
        qCritical() << "数据库连接失败:" << m_db.lastError().text();
        return false;
    }

    qInfo().noquote() << "MySQL 已连接:" << connectionInfo();
    return initSchema();
}

void Database::close() {
    if (m_db.isOpen()) {
        m_db.close();
        QSqlDatabase::removeDatabase("codelift_main");
    }
}

QString Database::connectionInfo() const {
    auto& cfg = AppConfig::instance();
    return QString("%1:%2/%3").arg(cfg.dbHost()).arg(cfg.dbPort()).arg(cfg.dbName());
}

bool Database::ensureDatabaseExists() {
    auto& cfg = AppConfig::instance();

    if (QSqlDatabase::contains("_srv_init"))
        QSqlDatabase::removeDatabase("_srv_init");

    QSqlDatabase srv = QSqlDatabase::addDatabase("QMYSQL", "_srv_init");
    srv.setHostName(cfg.dbHost());
    srv.setPort(cfg.dbPort());
    srv.setUserName(cfg.dbUser());
    srv.setPassword(cfg.dbPassword());

    if (!srv.open()) {
        qCritical() << "MySQL 服务器连接失败:" << srv.lastError().text();
        QSqlDatabase::removeDatabase("_srv_init");
        return false;
    }

    QString dbName = cfg.dbName();
    dbName.remove('`');
    QSqlQuery q(srv);
    if (!q.exec(QString("CREATE DATABASE IF NOT EXISTS `%1` "
                        "DEFAULT CHARACTER SET utf8mb4 "
                        "COLLATE utf8mb4_unicode_ci").arg(dbName))) {
        qCritical() << "创建数据库失败:" << q.lastError().text();
        srv.close();
        QSqlDatabase::removeDatabase("_srv_init");
        return false;
    }

    srv.close();
    QSqlDatabase::removeDatabase("_srv_init");
    return true;
}

bool Database::initSchema() {
    QSqlQuery q(m_db);

    if (!q.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS problem (
            id                  VARCHAR(64) PRIMARY KEY,
            title               VARCHAR(255) NOT NULL,
            difficulty          VARCHAR(16),
            topic               VARCHAR(64),
            tags                TEXT,
            manualAnchor        VARCHAR(128),
            descriptionMd       MEDIUMTEXT,
            starterCode         MEDIUMTEXT,
            referenceCode       MEDIUMTEXT,
            hints               TEXT,
            testCases           TEXT,
            expectedLinesRange  VARCHAR(32),
            created_at          DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at          DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
    )SQL")) {
        qCritical() << "建表 problem 失败:" << q.lastError().text();
        return false;
    }

    if (!q.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS submission (
            id            INT PRIMARY KEY AUTO_INCREMENT,
            problem_id    VARCHAR(64) NOT NULL,
            code          MEDIUMTEXT NOT NULL,
            created_at    DATETIME DEFAULT CURRENT_TIMESTAMP,
            kind          VARCHAR(16),
            run_status    VARCHAR(16),
            test_passed   INT DEFAULT 0,
            test_total    INT DEFAULT 0,
            score         INT DEFAULT 0,
            note          TEXT,
            is_best       TINYINT DEFAULT 0,
            INDEX idx_submission_problem (problem_id, created_at),
            CONSTRAINT fk_submission_problem FOREIGN KEY (problem_id) REFERENCES problem(id) ON DELETE CASCADE
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
    )SQL")) {
        qCritical() << "建表 submission 失败:" << q.lastError().text();
        return false;
    }

    if (!q.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS session (
            id            INT PRIMARY KEY AUTO_INCREMENT,
            started_at    DATETIME NOT NULL,
            ended_at      DATETIME,
            problem_id    VARCHAR(64),
            duration_sec  INT DEFAULT 0
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
    )SQL")) {
        qCritical() << "建表 session 失败:" << q.lastError().text();
        return false;
    }

    if (!q.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS note (
            id            INT PRIMARY KEY AUTO_INCREMENT,
            problem_id    VARCHAR(64) UNIQUE,
            manual_anchor VARCHAR(128),
            content_md    MEDIUMTEXT,
            updated_at    DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            CONSTRAINT fk_note_problem FOREIGN KEY (problem_id) REFERENCES problem(id) ON DELETE CASCADE
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
    )SQL")) {
        qCritical() << "建表 note 失败:" << q.lastError().text();
        return false;
    }

    if (!q.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS review (
            problem_id    VARCHAR(64) PRIMARY KEY,
            last_solved   DATETIME,
            error_count   INT DEFAULT 0,
            next_due      DATETIME,
            CONSTRAINT fk_review_problem FOREIGN KEY (problem_id) REFERENCES problem(id) ON DELETE CASCADE
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
    )SQL")) {
        qCritical() << "建表 review 失败:" << q.lastError().text();
        return false;
    }

    q.exec(R"SQL(
        CREATE OR REPLACE VIEW v_daily_stats AS
        SELECT
            DATE(started_at) AS day,
            COALESCE(SUM(duration_sec), 0) DIV 60 AS minutes,
            COUNT(DISTINCT problem_id) AS problems
        FROM session
        GROUP BY DATE(started_at)
    )SQL");

    return true;
}
