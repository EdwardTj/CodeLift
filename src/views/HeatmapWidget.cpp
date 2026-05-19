#include "HeatmapWidget.h"

#include <QPainter>
#include <QToolTip>
#include <QDate>
#include <QMouseEvent>

HeatmapWidget::HeatmapWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setFixedHeight(7 * (m_cellSize + m_cellGap) + m_cellGap + 20);
}

void HeatmapWidget::setData(const QMap<QDate, int>& dailyMinutes) {
    m_data = dailyMinutes;
    update();
}

void HeatmapWidget::setWeeks(int weeks) {
    m_weeks = weeks;
    update();
}

QSize HeatmapWidget::sizeHint() const {
    int w = m_weeks * (m_cellSize + m_cellGap) + m_cellGap;
    int h = 7 * (m_cellSize + m_cellGap) + m_cellGap + 20;
    return QSize(w, h);
}

void HeatmapWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QDate today = QDate::currentDate();
    QDate monday = today.addDays(1 - today.dayOfWeek());
    QDate startDate = monday.addDays(-(m_weeks - 1) * 7);

    for (int week = 0; week < m_weeks; ++week) {
        for (int day = 0; day < 7; ++day) {
            QDate d = startDate.addDays(week * 7 + day);
            if (d > today) continue;

            int x = week * (m_cellSize + m_cellGap) + m_cellGap;
            int y = day * (m_cellSize + m_cellGap) + m_cellGap;

            int minutes = m_data.value(d, 0);
            p.setBrush(levelColor(minutes));
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(x, y, m_cellSize, m_cellSize, 2, 2);
        }
    }

    int legendY = 7 * (m_cellSize + m_cellGap) + m_cellGap + 4;
    int legendX = width() - 5 * (m_cellSize + m_cellGap);
    p.setPen(QColor("#6E6D68"));
    p.setFont(QFont("Segoe UI", 9));
    p.drawText(legendX - 40, legendY + m_cellSize - 2, "少");

    for (int i = 0; i < 5; ++i) {
        int x = legendX + i * (m_cellSize + m_cellGap);
        p.setBrush(levelColor(i * 30));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(x, legendY, m_cellSize, m_cellSize, 2, 2);
    }

    p.setPen(QColor("#6E6D68"));
    p.drawText(legendX + 5 * (m_cellSize + m_cellGap) + 4, legendY + m_cellSize - 2, "多");
}

void HeatmapWidget::mouseMoveEvent(QMouseEvent* event) {
    QDate d = dateAt(event->pos());
    if (d.isValid()) {
        int minutes = m_data.value(d, 0);
        QToolTip::showText(event->globalPosition().toPoint(),
                           QString("%1：%2 分钟").arg(d.toString("yyyy-MM-dd")).arg(minutes));
    } else {
        QToolTip::hideText();
    }
}

void HeatmapWidget::mousePressEvent(QMouseEvent* event) {
    QDate d = dateAt(event->pos());
    if (d.isValid())
        emit dateClicked(d);
    QWidget::mousePressEvent(event);
}

QColor HeatmapWidget::levelColor(int minutes) const {
    if (minutes == 0) return QColor("#EBEDF0");
    if (minutes < 15) return QColor("#9BE9A8");
    if (minutes < 30) return QColor("#40C463");
    if (minutes < 60) return QColor("#30A14E");
    return QColor("#216E39");
}

QDate HeatmapWidget::dateAt(const QPoint& pos) const {
    int week = (pos.x() - m_cellGap) / (m_cellSize + m_cellGap);
    int day  = (pos.y() - m_cellGap) / (m_cellSize + m_cellGap);

    if (week < 0 || week >= m_weeks || day < 0 || day >= 7) return QDate();

    QDate today = QDate::currentDate();
    QDate monday = today.addDays(1 - today.dayOfWeek());
    QDate startDate = monday.addDays(-(m_weeks - 1) * 7);
    QDate d = startDate.addDays(week * 7 + day);
    return (d <= today) ? d : QDate();
}
