#pragma once

#include <QWidget>
#include <QMap>
#include <QDate>

class HeatmapWidget : public QWidget {
    Q_OBJECT

public:
    explicit HeatmapWidget(QWidget* parent = nullptr);

    void setData(const QMap<QDate, int>& dailyMinutes);
    void setWeeks(int weeks);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

signals:
    void dateClicked(const QDate& date);

private:
    QMap<QDate, int> m_data;
    int m_weeks = 8;
    int m_cellSize = 14;
    int m_cellGap = 3;

    QColor levelColor(int minutes) const;
    QDate dateAt(const QPoint& pos) const;
};
