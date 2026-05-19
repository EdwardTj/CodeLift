#pragma once

#include <QString>
#include <QPair>

class ErrorTranslator {
public:
    struct Hint {
        QString pattern;
        QString explanation;
        QString suggestion;
    };

    static QString translate(const QString& gccErrorLine);
    static QString translateAll(const QString& gccOutput);

private:
    static const QList<Hint>& hints();
    ErrorTranslator() = delete;
};