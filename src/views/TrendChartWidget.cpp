#include "TrendChartWidget.h"

#include <QPainter>
#include <QToolTip>
#include <QMouseEvent>
#include <QLinearGradient>
#include <QPen>
#include <QtMath>
#include <QFontMetrics>
#include <QPainterPath>

TrendChartWidget::TrendChartWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(220);
}

void TrendChartWidget::setData(const QMap<QDate, int>& dailyMinutes) {
    m_data = dailyMinutes;
    if (!m_data.isEmpty()) {
        m_maxMinutes = 120;
        for (int v : m_data.values()) {
            if (v > m_maxMinutes) m_maxMinutes = v;
        }
        m_maxMinutes = qMax(m_maxMinutes * 1.2, 30.0);
    }
    update();
}

void TrendChartWidget::setDays(int days) {
    m_days = days;
    update();
}

void TrendChartWidget::setMaxMinutes(int maxMin) {
    m_maxMinutes = maxMin;
    update();
}

QSize TrendChartWidget::sizeHint() const {
    return QSize(600, 250);
}

QRect TrendChartWidget::chartRect() const {
    return QRect(m_marginLeft, m_marginTop,
                 width() - m_marginLeft - m_marginRight,
                 height() - m_marginTop - m_marginBottom);
}

int TrendChartWidget::dateToX(const QDate& d) const {
    QDate today = QDate::currentDate();
    QDate start = today.addDays(-m_days + 1);
    int totalDays = start.daysTo(today) + 1;
    if (totalDays < 1) totalDays = 1;
    int offset = start.daysTo(d);
    auto r = chartRect();
    return r.left() + (offset * r.width()) / qMax(totalDays - 1, 1);
}

int TrendChartWidget::valueToY(int v) const {
    auto r = chartRect();
    double ratio = static_cast<double>(v) / m_maxMinutes;
    if (m_maxMinutes == 0) ratio = 0;
    return r.bottom() - static_cast<int>(ratio * r.height());
}

void TrendChartWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    auto cr = chartRect();
    QDate today = QDate::currentDate();
    QDate start = today.addDays(-m_days + 1);

    p.fillRect(this->rect(), QColor("#FAFAF9"));

    p.setPen(QPen(QColor("#E0E0E0"), 1));
    p.drawRect(cr);

    int gridLines = 4;
    for (int i = 0; i <= gridLines; ++i) {
        int v = (m_maxMinutes * i) / gridLines;
        int y = valueToY(v);
        p.setPen(QPen(QColor("#F0F0F0"), 1, Qt::DashLine));
        p.drawLine(cr.left(), y, cr.right(), y);
        p.setPen(QColor("#9E9E9E"));
        p.setFont(QFont("Segoe UI", 9));
        QString label = QString::number(v) + "m";
        QRect labelRect(cr.left() - 45, y - 8, 40, 16);
        p.drawText(labelRect, Qt::AlignRight | Qt::AlignVCenter, label);
    }

    QFontMetrics fm(QFont("Segoe UI", 8));
    std::vector<QPair<int, QString>> xLabels;
    for (int i = 0; i < m_days; i += qMax(1, m_days / 8)) {
        QDate d = start.addDays(i);
        if (d > today) continue;
        xLabels.push_back({dateToX(d), d.toString("MM/dd")});
    }
    if (!xLabels.empty()) {
        QDate last = today;
        int lastX = dateToX(last);
        if (lastX - xLabels.back().first > 30)
            xLabels.push_back({lastX, last.toString("MM/dd")});
    }

    for (const auto& [xPos, labelStr] : xLabels) {
        p.setPen(QColor("#9E9E9E"));
        p.setFont(QFont("Segoe UI", 8));
        p.drawText(QRect(xPos - 25, cr.bottom() + 4, 50, 16),
                   Qt::AlignHCenter | Qt::AlignTop, labelStr);
    }

    QVector<QPointF> points;
    QDate d = start;
    while (d <= today) {
        int v = m_data.value(d, 0);
        if (v > 0 || !points.isEmpty()) {
            points.append(QPointF(dateToX(d), valueToY(v)));
        }
        d = d.addDays(1);
    }

    if (points.size() >= 2) {
        QPainterPath areaPath;
        areaPath.moveTo(points.first().x(), cr.bottom());
        for (const auto& pt : points)
            areaPath.lineTo(pt);
        areaPath.lineTo(points.last().x(), cr.bottom());
        areaPath.closeSubpath();

        QLinearGradient grad(0, cr.top(), 0, cr.bottom());
        grad.setColorAt(0, QColor(26, 111, 194, 50));
        grad.setColorAt(1, QColor(26, 111, 194, 5));
        p.setBrush(grad);
        p.setPen(Qt::NoPen);
        p.drawPath(areaPath);

        QPen linePen(QColor("#1A6FC2"), 2);
        linePen.setJoinStyle(Qt::RoundJoin);
        p.setPen(linePen);
        p.setBrush(Qt::NoBrush);
        QPainterPath linePath;
        linePath.moveTo(points.first());
        for (int i = 1; i < points.size(); ++i)
            linePath.lineTo(points[i]);
        p.drawPath(linePath);

        for (const auto& pt : points) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#1A6FC2"));
            p.drawEllipse(pt, 3, 3);
        }
    }

    if (m_hoverDate.isValid()) {
        int hx = dateToX(m_hoverDate);
        p.setPen(QPen(QColor("#6E6D68"), 1, Qt::DashLine));
        p.drawLine(hx, cr.top(), hx, cr.bottom());

        int v = m_data.value(m_hoverDate, 0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#1F1E1B"));
        int dotY = valueToY(v);
        p.drawEllipse(QPointF(hx, dotY), 5, 5);
    }

    p.setPen(QColor("#9E9E9E"));
    p.setFont(QFont("Segoe UI", 9));
    p.drawText(QRect(cr.right() - 20, cr.top() - 12, 20, 12), Qt::AlignCenter, "min");

    QDate midDate = start.addDays(m_days / 2);
    p.drawText(QRect(cr.left() + cr.width() / 2 - 30, cr.bottom() + 18, 60, 12),
               Qt::AlignHCenter,
               midDate.toString("MM/dd") + " ~ " + today.toString("MM/dd"));
}

QDate TrendChartWidget::dateAt(const QPoint& pos) const {
    auto cr = chartRect();
    if (!cr.contains(pos)) return QDate();

    int totalDays = qMax(m_days, 1);
    int offset = ((pos.x() - cr.left()) * totalDays) / cr.width();
    QDate today = QDate::currentDate();
    QDate start = today.addDays(-m_days + 1);
    QDate d = start.addDays(offset);
    if (d > today) d = today;
    return d;
}

void TrendChartWidget::mouseMoveEvent(QMouseEvent* event) {
    QDate d = dateAt(event->pos());
    m_hoverDate = d;
    if (d.isValid()) {
        int v = m_data.value(d, 0);
        QToolTip::showText(event->globalPosition().toPoint(),
                           QString("%1: %2 分钟").arg(d.toString("yyyy-MM-dd")).arg(v));
    } else {
        QToolTip::hideText();
    }
    update();
}

void TrendChartWidget::leaveEvent(QEvent*) {
    m_hoverDate = QDate();
    QToolTip::hideText();
    update();
}