#pragma once

#include <QString>

class QSettings;

class AppConfig {
public:
    static AppConfig& instance();

    bool load(const QString& configPath = QString());
    void save();

    QString dbHost() const;
    int dbPort() const;
    QString dbName() const;
    QString dbUser() const;
    QString dbPassword() const;

    QString compilerPath() const;
    QString cppStandard() const;
    int runTimeoutMs() const;
    int outputMaxBytes() const;

    int autosaveDebounceMs() const;
    int maxAutosaves() const;

    QString themeName() const;
    void setThemeName(const QString& name);

    void setDbHost(const QString& v);
    void setDbPort(int v);
    void setDbName(const QString& v);
    void setDbUser(const QString& v);
    void setDbPassword(const QString& v);
    void setCompilerPath(const QString& v);
    void setCppStandard(const QString& v);
    void setRunTimeoutMs(int v);
    void setOutputMaxBytes(int v);

    QString configFilePath() const;

private:
    AppConfig() = default;
    ~AppConfig() = default;
    AppConfig(const AppConfig&) = delete;
    AppConfig& operator=(const AppConfig&) = delete;

    QSettings* m_settings = nullptr;
    QString m_configPath;
};
