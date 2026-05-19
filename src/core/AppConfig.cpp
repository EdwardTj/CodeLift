#include "AppConfig.h"

#include <QSettings>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDebug>

AppConfig& AppConfig::instance() {
    static AppConfig inst;
    return inst;
}

bool AppConfig::load(const QString& configPath) {
    m_configPath = configPath.isEmpty()
        ? QCoreApplication::applicationDirPath() + "/config.ini"
        : configPath;

    if (!QFileInfo::exists(m_configPath)) {
        qWarning() << "配置文件不存在:" << m_configPath << "，使用默认值";
    }

    if (m_settings) {
        delete m_settings;
        m_settings = nullptr;
    }
    m_settings = new QSettings(m_configPath, QSettings::IniFormat);
    return true;
}

void AppConfig::save() {
    if (m_settings) m_settings->sync();
}

QString AppConfig::dbHost() const {
    return m_settings ? m_settings->value("Database/host", "localhost").toString() : "localhost";
}

int AppConfig::dbPort() const {
    return m_settings ? m_settings->value("Database/port", 3306).toInt() : 3306;
}

QString AppConfig::dbName() const {
    return m_settings ? m_settings->value("Database/database", "codeLift").toString() : "codeLift";
}

QString AppConfig::dbUser() const {
    return m_settings ? m_settings->value("Database/username", "root").toString() : "root";
}

QString AppConfig::dbPassword() const {
    return m_settings ? m_settings->value("Database/password", "").toString() : QString();
}

QString AppConfig::compilerPath() const {
    return m_settings ? m_settings->value("Compiler/path", "g++").toString() : "g++";
}

QString AppConfig::cppStandard() const {
    return m_settings ? m_settings->value("Compiler/standard", "c++17").toString() : "c++17";
}

int AppConfig::runTimeoutMs() const {
    return m_settings ? m_settings->value("Compiler/timeout", 3000).toInt() : 3000;
}

int AppConfig::outputMaxBytes() const {
    return m_settings ? m_settings->value("Compiler/max_output", 65536).toInt() : 65536;
}

int AppConfig::autosaveDebounceMs() const {
    return m_settings ? m_settings->value("General/autosave_debounce", 30000).toInt() : 30000;
}

int AppConfig::maxAutosaves() const {
    return m_settings ? m_settings->value("General/max_autosaves", 50).toInt() : 50;
}

QString AppConfig::themeName() const {
    return m_settings ? m_settings->value("General/theme", "light").toString() : "light";
}

void AppConfig::setThemeName(const QString& name) {
    if (m_settings) m_settings->setValue("General/theme", name);
}

void AppConfig::setDbHost(const QString& v)       { if (m_settings) m_settings->setValue("Database/host", v); }
void AppConfig::setDbPort(int v)                  { if (m_settings) m_settings->setValue("Database/port", v); }
void AppConfig::setDbName(const QString& v)       { if (m_settings) m_settings->setValue("Database/database", v); }
void AppConfig::setDbUser(const QString& v)       { if (m_settings) m_settings->setValue("Database/username", v); }
void AppConfig::setDbPassword(const QString& v)   { if (m_settings) m_settings->setValue("Database/password", v); }
void AppConfig::setCompilerPath(const QString& v) { if (m_settings) m_settings->setValue("Compiler/path", v); }
void AppConfig::setCppStandard(const QString& v)  { if (m_settings) m_settings->setValue("Compiler/standard", v); }
void AppConfig::setRunTimeoutMs(int v)             { if (m_settings) m_settings->setValue("Compiler/timeout", v); }
void AppConfig::setOutputMaxBytes(int v)           { if (m_settings) m_settings->setValue("Compiler/max_output", v); }

QString AppConfig::configFilePath() const { return m_configPath; }
