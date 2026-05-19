#include "StyleChecker.h"
#include <QRegularExpression>
#include <QChar>

QList<StyleIssue> StyleChecker::check(const QString& code) {
    QList<StyleIssue> issues;
    if (code.trimmed().isEmpty()) return issues;

    QStringList lines = code.split('\n');

    checkIndentation(lines, issues);
    checkTrailingWhitespace(lines, issues);
    checkBraceStyle(lines, issues);
    checkSpacing(lines, issues);
    checkNaming(lines, issues);
    checkLineLength(lines, issues);
    checkUsingNamespaceStd(lines, issues);
    checkMagicNumbers(lines, issues);
    checkBlankLines(lines, issues);

    return issues;
}

void StyleChecker::checkIndentation(const QStringList& lines, QList<StyleIssue>& issues) {
    int tabCount = 0, spaceCount = 0;
    for (int i = 0; i < lines.size(); ++i) {
        const QString& line = lines[i];
        if (line.trimmed().isEmpty()) continue;
        for (const QChar& ch : line) {
            if (ch == '\t') { tabCount++; break; }
            if (ch == ' ') { spaceCount++; break; }
            break;
        }
    }
    if (tabCount > 0 && spaceCount > 0) {
        issues.append({1, StyleIssue::Hint,
            "检测到 Tab 和空格混用，建议统一使用空格缩进"});
    }
}

void StyleChecker::checkTrailingWhitespace(const QStringList& lines, QList<StyleIssue>& issues) {
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].endsWith(' ') || lines[i].endsWith('\t')) {
            issues.append({i + 1, StyleIssue::Hint,
                "行尾有多余空白字符，建议删除"});
        }
    }
}

void StyleChecker::checkBraceStyle(const QStringList& lines, QList<StyleIssue>& issues) {
    for (int i = 0; i < lines.size(); ++i) {
        QString trimmed = lines[i].trimmed();
        static QRegularExpression openBrace(
            R"(^\s*(class|struct|namespace|if|else|for|while|switch)\s*(\(.*\))?\s*$)");
        QRegularExpressionMatch m = openBrace.match(lines[i]);
        if (m.hasMatch() && i + 1 < lines.size()
            && lines[i + 1].trimmed() != "{"
            && !trimmed.endsWith('{')) {
            issues.append({i + 1, StyleIssue::Hint,
                "建议 '{' 放在函数/控制流语句的同一行，而非另起一行（如 void f() {）"});
        }
    }
}

void StyleChecker::checkSpacing(const QStringList& lines, QList<StyleIssue>& issues) {
    static QRegularExpression spaceBeforeBrace(R"(([^\s\{])\{)");
    static QRegularExpression spaceAfterComma(R"(,([^\s]))");
    static QRegularExpression commentSpace(R"(^\s*//([^\s/]))");

    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines[i];

        QRegularExpressionMatch mBrace = spaceBeforeBrace.match(line);
        if (mBrace.hasMatch()) {
            issues.append({i + 1, StyleIssue::Hint,
                "'{' 前建议添加一个空格（如 if () {）"});
        }

        QRegularExpressionMatch mComma = spaceAfterComma.match(line);
        if (mComma.hasMatch()) {
            issues.append({i + 1, StyleIssue::Hint,
                "逗号后建议添加空格（如 func(a, b)）"});
        }

        QRegularExpressionMatch mComment = commentSpace.match(line);
        if (mComment.hasMatch()) {
            issues.append({i + 1, StyleIssue::Hint,
                "'//' 后建议添加一个空格（如 // 注释）"});
        }
    }
}

void StyleChecker::checkNaming(const QStringList& lines, QList<StyleIssue>& issues) {
    static QRegularExpression varDecl(R"(\s+([A-Z][a-zA-Z0-9_]*)\s*[=;])");
    static QRegularExpression funcDecl(R"(([A-Z][a-zA-Z0-9_]*)\s*\()");
    static QRegularExpression keywords(R"(^(int|double|float|char|bool|long|short|void|unsigned|auto|const)\b)");
    static QRegularExpression stdTypes(R"(^(std::|string|vector|map|set|list|queue|stack|array|pair|tuple|shared_ptr|unique_ptr|weak_ptr|optional|variant|string_view|span)\b)");
    static const QStringList validPascalNames = {
        "T", "U", "V", "E", "K", "N", "Key", "Value", "Tp", "T1", "T2", "Str", "Ptr"
    };

    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines[i];
        if (line.trimmed().startsWith("//") || line.trimmed().startsWith("*")) continue;

        QRegularExpressionMatch m = keywords.match(line);
        if (m.hasMatch()) {
            QRegularExpressionMatch v = varDecl.match(line);
            if (v.hasMatch() && !v.captured(0).contains("::")) {
                QString name = v.captured(1);
                if (name.length() > 1 && !validPascalNames.contains(name)) {
                    int nameEnd = v.capturedEnd(1);
                    QString afterName = line.mid(nameEnd).trimmed();
                    if (!afterName.startsWith('&') && !afterName.startsWith('*')) {
                        issues.append({i + 1, StyleIssue::Hint,
                            "变量 '" + name + "' 建议使用 snake_case 命名（小写+下划线）"});
                    }
                }
            }
        }
    }
}

void StyleChecker::checkLineLength(const QStringList& lines, QList<StyleIssue>& issues) {
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].length() > 120) {
            issues.append({i + 1, StyleIssue::Hint,
                "代码行超过 120 字符，建议换行以提高可读性"});
        }
    }
}

void StyleChecker::checkUsingNamespaceStd(const QStringList& lines, QList<StyleIssue>& issues) {
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].trimmed().contains("using namespace std")) {
            issues.append({i + 1, StyleIssue::Warning,
                "不建议使用 'using namespace std;'，推荐显式使用 std:: 前缀"});
        }
    }
}

void StyleChecker::checkMagicNumbers(const QStringList& lines, QList<StyleIssue>& issues) {
    static QRegularExpression magic(R"((?<!["'a-zA-Z0-9_\.])([-]?\d{2,})(?!["'a-zA-Z0-9_\.]))");

    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].trimmed().startsWith("//") || lines[i].trimmed().startsWith("*")) continue;
        if (lines[i].contains("return 0") || lines[i].contains("return -1")
            || lines[i].contains("= 0") || lines[i].contains("= 1")
            || lines[i].contains("i = 0") || lines[i].contains("j = 0")) continue;

        QRegularExpressionMatch m = magic.match(lines[i]);
        if (m.hasMatch()) {
            issues.append({i + 1, StyleIssue::Hint,
                QString("魔法数字 '%1%2").arg(m.captured(1)).arg("' 建议用 const 常量或宏命名")});
        }
    }
}

void StyleChecker::checkBlankLines(const QStringList& lines, QList<StyleIssue>& issues) {
    int consecutive = 0;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].trimmed().isEmpty()) {
            consecutive++;
            if (consecutive >= 3) {
                issues.append({i + 1, StyleIssue::Hint,
                    "连续 3 行以上空白，建议最多保留两行空白"});
                consecutive = 0;
            }
        } else {
            consecutive = 0;
        }
    }
}