#pragma once

#include <QWidget>
#include <QMap>
#include <QDate>

class TrendChartWidget : public QWidget {
    Q_OBJECT

public:
    explicit TrendChartWidget(QWidget* parent = nullptr);

    void setData(const QMap<QDate, int>& dailyMinutes);
    void setDays(int days);
    void setMaxMinutes(int maxMin);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QDate dateAt(const QPoint& pos) const;
    QRect chartRect() const;
    int dateToX(const QDate& d) const;
    int valueToY(int v) const;

    QMap<QDate, int> m_data;
    int m_days          = 30;
    int m_maxMinutes    = 120;
    int m_marginLeft    = 50;
    int m_marginRight   = 40;
    int m_marginTop     = 16;
    int m_marginBottom  = 36;
    QDate m_hoverDate;
};