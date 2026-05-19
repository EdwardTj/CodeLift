#include <QApplication>
#include <QDir>
#include <QCoreApplication>
#include <QMessageBox>

#include "app/MainWindow.h"
#include "core/AppConfig.h"
#include "core/Database.h"
#include "core/ProblemRepository.h"
#include "core/ThemeManager.h"
#include "stats/SessionTracker.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QApplication::setApplicationName("CodeLift");
    QApplication::setApplicationVersion("1.4");
    QApplication::setOrganizationName("CodeLift");

    QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    if (!AppConfig::instance().load(configPath)) {
        QMessageBox::critical(nullptr, "启动失败",
            "无法加载配置文件，请检查 config.ini 是否存在。");
        return 1;
    }

    if (!Database::instance().open()) {
        QMessageBox::critical(nullptr, "启动失败",
            "无法连接 MySQL 数据库，请检查 MySQL 服务和 config.ini 中的连接信息。");
        return 1;
    }

    QString problemDir = QCoreApplication::applicationDirPath() + "/data/problems";
    int loaded = ProblemRepository::instance().loadAll(problemDir);
    qInfo("Loaded %d problems from %s", loaded, qUtf8Printable(problemDir));
    ProblemRepository::instance().syncToDatabase();

    auto& theme = ThemeManager::instance();
    auto& cfg = AppConfig::instance();
    QString themeStr = cfg.themeName();
    theme.setTheme(themeStr == "dark" ? ThemeManager::Dark : ThemeManager::Light);
    theme.applyToApplication(&app);

    auto* sessionTracker = new SessionTracker(&app);

    MainWindow w;
    w.setSessionTracker(sessionTracker);
    w.show();

    return app.exec();
}
