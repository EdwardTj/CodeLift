#pragma once

#include <QString>
#include <QList>

struct StyleIssue {
    int line = 0;
    enum Severity { Hint, Warning, Error };
    Severity severity = Hint;
    QString message;
};

class StyleChecker {
public:
    static QList<StyleIssue> check(const QString& code);

private:
    StyleChecker() = delete;

    static void checkIndentation(const QStringList& lines, QList<StyleIssue>& issues);
    static void checkTrailingWhitespace(const QStringList& lines, QList<StyleIssue>& issues);
    static void checkBraceStyle(const QStringList& lines, QList<StyleIssue>& issues);
    static void checkSpacing(const QStringList& lines, QList<StyleIssue>& issues);
    static void checkNaming(const QStringList& lines, QList<StyleIssue>& issues);
    static void checkLineLength(const QStringList& lines, QList<StyleIssue>& issues);
    static void checkUsingNamespaceStd(const QStringList& lines, QList<StyleIssue>& issues);
    static void checkMagicNumbers(const QStringList& lines, QList<StyleIssue>& issues);
    static void checkBlankLines(const QStringList& lines, QList<StyleIssue>& issues);
};