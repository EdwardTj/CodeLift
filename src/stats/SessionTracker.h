#pragma once

#include <QObject>
#include <QDateTime>
#include <QTimer>

class SessionTracker : public QObject {
    Q_OBJECT

public:
    explicit SessionTracker(QObject* parent = nullptr);

    void setActiveProblem(const QString& problemId);
    QString activeProblem() const;

private slots:
    void onApplicationFocusChanged(QWidget* old, QWidget* now);

private:
    void startSession();
    void endSession();

    QString m_activeProblem;
    QDateTime m_sessionStart;
    bool m_active = false;

    static constexpr int IDLE_TIMEOUT_MS = 180000;
    QTimer* m_idleTimer = nullptr;
};
