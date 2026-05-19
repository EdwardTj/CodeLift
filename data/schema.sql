CREATE DATABASE IF NOT EXISTS codelift
    DEFAULT CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE codelift;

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
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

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
    INDEX idx_submission_problem (problem_id, created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS session (
    id            INT PRIMARY KEY AUTO_INCREMENT,
    started_at    DATETIME NOT NULL,
    ended_at      DATETIME,
    problem_id    VARCHAR(64),
    duration_sec  INT DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS note (
    id            INT PRIMARY KEY AUTO_INCREMENT,
    problem_id    VARCHAR(64) UNIQUE,
    manual_anchor VARCHAR(128),
    content_md    MEDIUMTEXT,
    updated_at    DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS review (
    problem_id    VARCHAR(64) PRIMARY KEY,
    last_solved   DATETIME,
    error_count   INT DEFAULT 0,
    next_due      DATETIME
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE OR REPLACE VIEW v_daily_stats AS
SELECT
    DATE(started_at) AS day,
    COALESCE(SUM(duration_sec), 0) DIV 60 AS minutes,
    COUNT(DISTINCT problem_id) AS problems
FROM session
GROUP BY DATE(started_at);