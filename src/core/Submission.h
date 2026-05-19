#pragma once

#include <QString>
#include <QDateTime>

struct Submission {
    int       id = -1;
    QString   problemId;
    QString   title;
    QString   code;
    QDateTime createdAt;
    QString   kind;
    QString   runStatus;
    int       testPassed = 0;
    int       testTotal  = 0;
    int       score      = 0;
    QString   note;
    bool      isBest = false;
};
