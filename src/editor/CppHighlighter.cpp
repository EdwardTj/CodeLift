#include "CppHighlighter.h"

#include <QTextCharFormat>

CppHighlighter::CppHighlighter(QTextDocument* parent)
    : QSyntaxHighlighter(parent),
      m_commentStartExpr("/\\*"),
      m_commentEndExpr("\\*/")
{
    QTextCharFormat keywordFmt;
    keywordFmt.setForeground(QColor("#569CD6"));
    keywordFmt.setFontWeight(QFont::Bold);

    QTextCharFormat typeFmt;
    typeFmt.setForeground(QColor("#4EC9B0"));

    QTextCharFormat preprocFmt;
    preprocFmt.setForeground(QColor("#C586C0"));

    QTextCharFormat stringFmt;
    stringFmt.setForeground(QColor("#CE9178"));

    QTextCharFormat charFmt;
    charFmt.setForeground(QColor("#CE9178"));

    QTextCharFormat numberFmt;
    numberFmt.setForeground(QColor("#B5CEA8"));

    QTextCharFormat singleLineCommentFmt;
    singleLineCommentFmt.setForeground(QColor("#6A9955"));

    m_multiLineCommentFormat.setForeground(QColor("#6A9955"));

    QStringList keywords = {
        "alignas", "alignof", "auto", "bool", "break", "case", "catch",
        "char", "char8_t", "char16_t", "char32_t", "class", "concept",
        "const", "consteval", "constexpr", "constinit", "const_cast",
        "continue", "co_await", "co_return", "co_yield", "decltype",
        "default", "delete", "do", "double", "dynamic_cast", "else",
        "enum", "explicit", "export", "extern", "false", "float",
        "for", "friend", "goto", "if", "inline", "int", "long",
        "mutable", "namespace", "new", "noexcept", "nullptr", "operator",
        "private", "protected", "public", "register", "reinterpret_cast",
        "requires", "return", "short", "signed", "sizeof", "static",
        "static_assert", "static_cast", "struct", "switch", "template",
        "this", "thread_local", "throw", "true", "try", "typedef",
        "typeid", "typename", "union", "unsigned", "using", "virtual",
        "void", "volatile", "while"
    };

    for (const auto& kw : keywords)
        m_rules.append({QRegularExpression("\\b" + kw + "\\b"), keywordFmt});

    QStringList types = {
        "std", "string", "vector", "map", "set", "unordered_map",
        "unordered_set", "array", "deque", "list", "forward_list",
        "queue", "stack", "pair", "tuple", "optional", "variant",
        "any", "unique_ptr", "shared_ptr", "weak_ptr", "size_t",
        "int8_t", "int16_t", "int32_t", "int64_t",
        "uint8_t", "uint16_t", "uint32_t", "uint64_t",
        "string_view", "filesystem"
    };

    for (const auto& t : types)
        m_rules.append({QRegularExpression("\\b" + t + "\\b"), typeFmt});

    m_rules.append({QRegularExpression("#\\s*\\b[a-zA-Z_]+\\b"), preprocFmt});
    m_rules.append({QRegularExpression("\"([^\"\\\\]|\\\\.)*\""), stringFmt});
    m_rules.append({QRegularExpression("'([^'\\\\]|\\\\.)*'"), charFmt});
    m_rules.append({QRegularExpression("\\b[0-9]+\\.?[0-9]*([eE][+-]?[0-9]+)?[fFlLuU]*\\b"), numberFmt});
    m_rules.append({QRegularExpression("\\b0[xX][0-9a-fA-F]+[uUlL]*\\b"), numberFmt});
    m_rules.append({QRegularExpression("//[^\n]*"), singleLineCommentFmt});
}

void CppHighlighter::highlightBlock(const QString& text) {
    for (const auto& rule : m_rules) {
        auto it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            auto match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    setCurrentBlockState(0);

    int startIndex = 0;
    if (previousBlockState() != 1)
        startIndex = text.indexOf(m_commentStartExpr);

    while (startIndex >= 0) {
        auto match = m_commentEndExpr.match(text, startIndex);
        int endIndex = match.capturedStart();
        int commentLen = 0;

        if (endIndex == -1) {
            setCurrentBlockState(1);
            commentLen = text.length() - startIndex;
        } else {
            commentLen = endIndex - startIndex + match.capturedLength();
        }

        setFormat(startIndex, commentLen, m_multiLineCommentFormat);
        startIndex = text.indexOf(m_commentStartExpr, startIndex + commentLen);
    }
}
