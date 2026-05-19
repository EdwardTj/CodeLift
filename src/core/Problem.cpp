#include "Problem.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

Problem Problem::fromJsonFile(const QString& filePath) {
    Problem p;

    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "无法打开题目文件:" << filePath;
        return p;
    }

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "JSON 解析错误:" << err.errorString() << "in" << filePath;
        return p;
    }

    QJsonObject o = doc.object();

    p.id = o["id"].toString();
    if (p.id.isEmpty()) {
        qWarning() << "题目缺少 id 字段:" << filePath;
        return p;
    }

    p.title = o["title"].toString();
    if (p.title.isEmpty()) {
        qWarning() << "题目缺少 title 字段:" << filePath;
        return p;
    }

    p.topic = o["topic"].toString();
    if (p.topic.isEmpty()) {
        qWarning() << "题目缺少 topic 字段:" << filePath;
        return p;
    }

    p.difficulty     = o["difficulty"].toString();
    p.manualAnchor   = o["manual_anchor"].toString();
    p.descriptionMd  = o["description_md"].toString();
    p.starterCode    = o["starter_code"].toString();
    p.referenceCode  = o["reference_code"].toString();

    for (const auto& v : o["tags"].toArray())
        p.tags.append(v.toString());

    for (const auto& v : o["hints"].toArray())
        p.hints.append(v.toString());

    for (const auto& v : o["test_cases"].toArray()) {
        QJsonObject tc = v.toObject();
        p.testCases.append({tc["stdin"].toString(), tc["stdout"].toString()});
    }

    QJsonArray range = o["expected_lines_range"].toArray();
    if (range.size() == 2) {
        p.expectedLinesMin = range[0].toInt();
        p.expectedLinesMax = range[1].toInt();
    }

    return p;
}
