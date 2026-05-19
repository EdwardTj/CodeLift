#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

struct TestCase {
    QString stdinData;
    QString expectedStdout;
};

struct Problem {
    QString          id;
    QString          title;
    QString          topic;
    QString          difficulty;
    QStringList      tags;
    QString          manualAnchor;
    QString          descriptionMd;
    QString          starterCode;
    QString          referenceCode;
    QStringList      hints;
    QVector<TestCase> testCases;
    int              expectedLinesMin = 0;
    int              expectedLinesMax = 0;

    bool isValid() const { return !id.isEmpty(); }

    static Problem fromJsonFile(const QString& filePath);
};
