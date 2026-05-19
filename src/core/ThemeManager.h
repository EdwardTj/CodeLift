#pragma once

#include <QObject>
#include <QString>

class QApplication;

class ThemeManager : public QObject {
    Q_OBJECT

public:
    static ThemeManager& instance();

    enum Theme { Light, Dark };
    Q_ENUM(Theme)

    Theme currentTheme() const;
    bool isDark() const;
    void setTheme(Theme theme);
    void applyToApplication(QApplication* app);
    QString themeName() const;

signals:
    void themeChanged(ThemeManager::Theme theme);

private:
    ThemeManager() = default;
    ~ThemeManager() = default;
    ThemeManager(const ThemeManager&) = delete;
    ThemeManager& operator=(const ThemeManager&) = delete;

    QString lightStyleSheet() const;
    QString darkStyleSheet() const;

    Theme m_current = Light;
};