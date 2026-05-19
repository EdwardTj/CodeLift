#pragma once

#include <QSyntaxHighlighter>
#include <QVector>
#include <QRegularExpression>

class CppHighlighter : public QSyntaxHighlighter {
    Q_OBJECT

public:
    explicit CppHighlighter(QTextDocument* parent = nullptr);

protected:
    void highlightBlock(const QString& text) override;

private:
    struct Rule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };

    QVector<Rule> m_rules;
    QTextCharFormat m_multiLineCommentFormat;

    QRegularExpression m_commentStartExpr;
    QRegularExpression m_commentEndExpr;
};
