#include "ThemeManager.h"
#include "AppConfig.h"

#include <QApplication>
#include <QWidget>

ThemeManager& ThemeManager::instance() {
    static ThemeManager inst;
    return inst;
}

ThemeManager::Theme ThemeManager::currentTheme() const {
    return m_current;
}

bool ThemeManager::isDark() const {
    return m_current == Dark;
}

QString ThemeManager::themeName() const {
    return m_current == Dark ? "暗色" : "亮色";
}

void ThemeManager::setTheme(Theme theme) {
    if (m_current == theme) return;
    m_current = theme;
    AppConfig::instance().setThemeName(theme == Dark ? "dark" : "light");
    AppConfig::instance().save();
    emit themeChanged(theme);
}

void ThemeManager::applyToApplication(QApplication* app) {
    if (m_current == Dark)
        app->setStyleSheet(darkStyleSheet());
    else
        app->setStyleSheet(lightStyleSheet());
}

QString ThemeManager::lightStyleSheet() const {
    return QString();
}

QString ThemeManager::darkStyleSheet() const {
    return QString::fromUtf8(R"QSS(
        QMainWindow { background: #1E1E1E; }

        QWidget { background: #1E1E1E; color: #D4D4D4; }

        QMenuBar {
            background: #252526;
            border-bottom: 1px solid #3E3E3E;
            color: #D4D4D4;
            padding: 2px 6px;
        }
        QMenuBar::item:selected {
            background: #3E3E3E;
            border-radius: 4px;
        }

        QMenu {
            background: #252526;
            border: 1px solid #454545;
            color: #D4D4D4;
            padding: 4px 0;
        }
        QMenu::item {
            padding: 6px 24px;
            margin: 0 4px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background: #094771;
        }
        QMenu::separator {
            height: 1px;
            background: #3E3E3E;
            margin: 4px 8px;
        }

        QStatusBar {
            background: #007ACC;
            color: white;
            font-size: 12px;
        }

        QPushButton {
            background: #0E639C;
            color: white;
            border: none;
            border-radius: 4px;
            padding: 6px 16px;
            font-size: 13px;
        }
        QPushButton:hover {
            background: #1177BB;
        }
        QPushButton:pressed {
            background: #094771;
        }
        QPushButton:disabled {
            background: #3E3E3E;
            color: #6E6E6E;
        }
        QPushButton:flat {
            background: transparent;
            border: none;
        }

        QLabel { background: transparent; }

        QFrame[frameShape="5"] { color: #3E3E3E; }

        QLineEdit {
            background: #3C3C3C;
            color: #D4D4D4;
            border: 1px solid #3E3E3E;
            border-radius: 4px;
            padding: 6px 10px;
            selection-background-color: #264F78;
        }
        QLineEdit:focus { border-color: #007ACC; }

        QSpinBox {
            background: #3C3C3C;
            color: #D4D4D4;
            border: 1px solid #3E3E3E;
            border-radius: 4px;
            padding: 6px 10px;
        }

        QDialog { background: #252526; }

        QTabWidget::pane {
            border: 1px solid #3E3E3E;
            background: #1E1E1E;
            border-radius: 4px;
        }
        QTabBar::tab {
            background: #2D2D2D;
            color: #9E9E9E;
            border: none;
            padding: 8px 20px;
            margin-right: 2px;
            border-radius: 4px 4px 0 0;
        }
        QTabBar::tab:selected {
            background: #1E1E1E;
            color: #D4D4D4;
        }
        QTabBar::tab:hover:!selected { background: #3E3E3E; }

        QTableWidget {
            background: #1E1E1E;
            alternate-background-color: #252526;
            border: 1px solid #3E3E3E;
            gridline-color: #3E3E3E;
            color: #D4D4D4;
        }
        QTableWidget::item {
            border-bottom: 1px solid #3E3E3E;
            padding: 8px 12px;
        }
        QTableWidget::item:selected {
            background: #094771;
            color: #D4D4D4;
        }
        QHeaderView::section {
            background: #2D2D2D;
            color: #9E9E9E;
            border: none;
            border-bottom: 2px solid #007ACC;
            padding: 8px 12px;
        }

        QListWidget {
            background: transparent;
            border: none;
            color: #D4D4D4;
        }
        QListWidget::item {
            padding: 8px 12px;
            border-radius: 4px;
        }
        QListWidget::item:hover { background: #2A2D2E; }
        QListWidget::item:selected {
            background: #094771;
            color: #CCE5FF;
        }

        QTreeWidget {
            background: #1E1E1E;
            border: none;
            color: #D4D4D4;
        }
        QTreeWidget::item { padding: 4px 0; }
        QTreeWidget::item:selected { background: #094771; }

        QProgressBar {
            background: #3C3C3C;
            border: none;
            border-radius: 4px;
            text-align: center;
            color: white;
            font-size: 10px;
        }
        QProgressBar::chunk { border-radius: 4px; }

        QSplitter::handle { background: #3E3E3E; }
        QSplitter::handle:horizontal { width: 1px; }
        QSplitter::handle:vertical { height: 1px; }

        QTextBrowser {
            background: #1E1E1E;
            color: #D4D4D4;
            border: 1px solid #3E3E3E;
        }

        QPlainTextEdit {
            background: #1E1E1E;
            color: #D4D4D4;
            border: 1px solid #3E3E3E;
            selection-background-color: #264F78;
        }

        QToolTip {
            background: #383838;
            color: #D4D4D4;
            border: 1px solid #555555;
            padding: 4px 8px;
            border-radius: 4px;
        }

        QScrollBar:vertical {
            background: #1E1E1E;
            width: 12px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background: #424242;
            min-height: 30px;
            border-radius: 6px;
            margin: 2px;
        }
        QScrollBar::handle:vertical:hover { background: #555555; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar:horizontal {
            background: #1E1E1E;
            height: 12px;
            margin: 0;
        }
        QScrollBar::handle:horizontal {
            background: #424242;
            min-width: 30px;
            border-radius: 6px;
            margin: 2px;
        }
        QScrollBar::handle:horizontal:hover { background: #555555; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
    )QSS");
}