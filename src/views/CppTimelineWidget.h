#pragma once

#include <QWidget>
#include <QList>
#include <QString>

class CppTimelineWidget : public QWidget {
    Q_OBJECT

public:
    struct Feature {
        QString name;
        QString description;
        QString manualAnchor;
    };

    struct Version {
        QString name;
        int year;
        QColor color;
        QList<Feature> features;
    };

    explicit CppTimelineWidget(QWidget* parent = nullptr);

    QSize sizeHint() const override;

signals:
    void backRequested();
    void featureClicked(const QString& manualAnchor);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void setupData();
    int featureAt(const QPoint& pos) const;

    QList<Version> m_versions;

    struct LayoutInfo {
        QRect rect;
        QRect headerRect;
        QList<QRect> featureRects;
    };
    QList<LayoutInfo> m_layouts;
    int m_hoverVersion = -1;
    int m_hoverFeature = -1;

    static constexpr int kColumnWidth   = 210;
    static constexpr int kColumnGap     = 16;
    static constexpr int kFeatureHeight = 46;
    static constexpr int kFeatureGap    = 6;
    static constexpr int kMarginLeft    = 20;
    static constexpr int kMarginTop     = 70;
};