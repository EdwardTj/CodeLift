#pragma once

#include <QSqlDatabase>
#include <QString>

class Database {
public:
    static Database& instance();

    bool open();
    void close();
    bool isConnected() const { return m_db.isOpen(); }

    QSqlDatabase& db() { return m_db; }
    QString connectionInfo() const;

private:
    Database() = default;
    ~Database() = default;
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool ensureDatabaseExists();
    bool initSchema();

    QSqlDatabase m_db;
};
