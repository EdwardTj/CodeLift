#include "CppTimelineWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QPainter>
#include <QMouseEvent>
#include <QToolTip>
#include <QLinearGradient>
#include <QFont>
#include <QScrollArea>
#include <QScrollBar>

CppTimelineWidget::CppTimelineWidget(QWidget* parent) : QWidget(parent) {
    setupData();

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* bar = new QHBoxLayout;
    bar->setContentsMargins(12, 8, 12, 8);

    auto* backBtn = new QPushButton("← 仪表盘");
    backBtn->setFlat(true);
    backBtn->setStyleSheet("QPushButton { color: #185FA5; border: none; font-size: 13px; padding: 4px 12px; }"
                           "QPushButton:hover { background: #EBF5FF; border-radius: 4px; }");
    connect(backBtn, &QPushButton::clicked, this, &CppTimelineWidget::backRequested);

    auto* title = new QLabel("🕐 C++ 特性时间线");
    title->setStyleSheet("font-size: 14px; font-weight: bold; color: #1F1E1B;");

    bar->addWidget(backBtn);
    bar->addWidget(title);
    bar->addStretch();

    auto* tip = new QLabel("点击特性可跳转到手册");
    tip->setStyleSheet("font-size: 11px; color: #9E9E9E; margin-right: 8px;");
    bar->addWidget(tip);

    root->addLayout(bar);

    auto* sep = new QFrame;
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("QFrame { color: rgba(0,0,0,0.08); }");
    root->addWidget(sep);

    setMinimumHeight(560);
    setMouseTracking(true);
}

QSize CppTimelineWidget::sizeHint() const {
    int totalW = kMarginLeft * 2 + m_versions.size() * kColumnWidth
               + (m_versions.size() - 1) * kColumnGap;
    return QSize(totalW + 30, 580);
}

void CppTimelineWidget::setupData() {
    m_versions = {
        {"C++11", 2011, QColor("#E65100"), {
            {"auto",            "类型自动推导", "ch12.md"},
            {"nullptr",         "空指针字面量", "ch12.md"},
            {"lambda",          "匿名函数对象", "ch12.md"},
            {"override/final",  "虚函数覆盖控制", "ch08.md"},
            {"range-for",       "基于范围的 for 循环", "ch01.md"},
            {"智能指针",
                                "unique_ptr/shared_ptr", "ch09.md"},
            {"移动语义",
                                "std::move/右值引用", "ch12.md"},
            {"enum class",      "强类型枚举", "ch02.md"},
            {"constexpr",       "编译期计算", "ch03.md"},
            {"thread",          "标准线程库", "ch14.md"}
        }},
        {"C++14", 2014, QColor("#6A1B9A"), {
            {"泛型 lambda",
                                "lambda 参数可 auto", "ch12.md"},
            {"decltype(auto)",  "精确返回类型推导", "ch12.md"},
            {"make_unique",     "构造 unique_ptr 的安全工厂", "ch09.md"},
            {"二进制字面量",
                                "0b1101/0xFF'A'F'F", "ch01.md"},
            {"变量模板",
                                "template<变量>", "ch03.md"}
        }},
        {"C++17", 2017, QColor("#2E7D32"), {
            {"if constexpr",    "编译期条件分支", "ch12.md"},
            {"结构化绑定",
                                "auto [a,b] = pair", "ch12.md"},
            {"string_view",     "零拷贝字符串视图", "ch06.md"},
            {"optional",        "可空值类型", "ch12.md"},
            {"variant",         "类型安全的 union", "ch12.md"},
            {"并行算法",
                                "std::execution::par", "ch11.md"},
            {"filesystem",      "标准文件系统库", "ch11.md"},
            {"折叠表达式",
                                "(... + args)", "ch03.md"},
            {"内联变量",
                                "inline static", "ch02.md"}
        }},
        {"C++20", 2020, QColor("#0277BD"), {
            {"concepts",        "模板约束", "ch12.md"},
            {"ranges",          "管道式范围操作", "ch11.md"},
            {"coroutines",      "co_await/co_yield", "ch12.md"},
            {"modules",         "import 代替 #include", "ch12.md"},
            {"<=>",             "三路比较运算符", "ch05.md"},
            {"span",            "不拥有的连续视图", "ch06.md"},
            {"format",          "std::format 类型安全格式化", "ch07.md"},
            {"三路比较",
                                "operator<=>", "ch12.md"},
            {"jthread",         "自动 join 的线程", "ch14.md"}
        }},
        {"C++23", 2023, QColor("#C62828"), {
            {"expected",        "std::expected 错误处理", "ch13.md"},
            {"print",           "std::print 格式化输出", "ch07.md"},
            {"mdspan",          "多维数组视图", "ch06.md"},
            {"flat_map/set",    "连续存储关联容器", "ch10.md"},
            {"范围适配",
                                "range 适配器增强", "ch12.md"},
            {"deducing this",   "显式对象参数", "ch08.md"},
            {"monadic optional", "optional::and_then/or_else", "ch12.md"}
        }}
    };
}

void CppTimelineWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    m_layouts.clear();

    QRect cr = rect().adjusted(12, 50, -12, -12);
    int totalW = m_versions.size() * kColumnWidth + (m_versions.size() - 1) * kColumnGap;
    int startX = cr.center().x() - totalW / 2;

    p.fillRect(cr, QColor("#FAFAF9"));
    p.setPen(QPen(QColor("#E8E8E4"), 1));
    p.drawRoundedRect(cr, 8, 8);

    QPen timelinePen(QColor("#BDBDBD"), 3);
    p.setPen(timelinePen);
    int tlY = kMarginTop - 20;
    p.drawLine(startX - 30, tlY, startX + totalW + 30, tlY);

    for (int vi = 0; vi < m_versions.size(); ++vi) {
        const auto& ver = m_versions[vi];
        int colX = startX + vi * (kColumnWidth + kColumnGap);

        int cx = colX + 10;
        p.setPen(QPen(QColor("#E0E0E0"), 1));
        p.setBrush(Qt::white);
        QRect colBg(cx - 6, tlY + 12, kColumnWidth - 8, 0);

        p.setPen(Qt::NoPen);
        p.setBrush(ver.color);
        p.drawEllipse(QPointF(colX + kColumnWidth / 2, tlY), 6, 6);

        QRect headerRect(colX, kMarginTop, kColumnWidth - 20, 50);
        QLinearGradient hdrGrad(headerRect.topLeft(), headerRect.bottomLeft());
        QColor baseColor = ver.color;
        hdrGrad.setColorAt(0, baseColor);
        hdrGrad.setColorAt(1, baseColor.darker(120));

        p.setPen(Qt::NoPen);
        p.setBrush(hdrGrad);
        p.drawRoundedRect(headerRect, 6, 6);

        QFont verFont("Segoe UI", 16, QFont::Bold);
        p.setFont(verFont);
        p.setPen(Qt::white);
        p.drawText(headerRect, Qt::AlignCenter, ver.name);

        QFont yearFont("Segoe UI", 9);
        p.setFont(yearFont);
        p.setPen(QColor(255, 255, 255, 180));
        p.drawText(headerRect.adjusted(0, 28, 0, 0), Qt::AlignHCenter,
                   QString::number(ver.year));

        LayoutInfo layout;
        layout.rect = QRect(colX, kMarginTop, kColumnWidth - 20,
                           kFeatureHeight * ver.features.size() + kFeatureGap * (ver.features.size() - 1) + 60);
        layout.headerRect = headerRect;

        int fy = kMarginTop + 62;

        for (int fi = 0; fi < ver.features.size(); ++fi) {
            const auto& feat = ver.features[fi];
            QRect featRect(colX, fy, kColumnWidth - 20, kFeatureHeight);

            bool hovered = (m_hoverVersion == vi && m_hoverFeature == fi);
            QColor bg = ver.color;
            bg.setAlpha(hovered ? 50 : 20);
            p.setPen(QPen(ver.color.lighter(130), 1));
            p.setBrush(bg);
            p.drawRoundedRect(featRect, 4, 4);

            QColor textColor = ver.color.darker(110);
            if (hovered) textColor = ver.color;

            QFont nameFont("Microsoft YaHei", 11, QFont::Bold);
            p.setFont(nameFont);
            p.setPen(textColor);
            p.drawText(featRect.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, feat.name);

            QFont descFont("Microsoft YaHei", 9);
            p.setFont(descFont);
            p.setPen(QColor("#6E6D68"));
            p.drawText(featRect.adjusted(8, 22, -8, -2), Qt::AlignLeft | Qt::AlignBottom, feat.description);

            layout.featureRects.append(featRect);
            fy += kFeatureHeight + kFeatureGap;
        }

        m_layouts.append(layout);
    }
}

int CppTimelineWidget::featureAt(const QPoint& pos) const {
    for (int vi = 0; vi < m_layouts.size(); ++vi) {
        for (int fi = 0; fi < m_layouts[vi].featureRects.size(); ++fi) {
            if (m_layouts[vi].featureRects[fi].contains(pos))
                return vi * 100 + fi;
        }
    }
    return -1;
}

void CppTimelineWidget::mouseMoveEvent(QMouseEvent* event) {
    int idx = featureAt(event->pos());
    int oldVer = m_hoverVersion;
    int oldFeat = m_hoverFeature;

    if (idx >= 0) {
        m_hoverVersion = idx / 100;
        m_hoverFeature = idx % 100;
        const auto& feat = m_versions[m_hoverVersion].features[m_hoverFeature];
        QPoint globalPos = mapToGlobal(event->pos());
        QToolTip::showText(globalPos, feat.name + "\n" + feat.description, this);

        if (m_hoverVersion != oldVer || m_hoverFeature != oldFeat)
            update();
    } else {
        m_hoverVersion = -1;
        m_hoverFeature = -1;
        QToolTip::hideText();
        if (oldVer != -1 || oldFeat != -1)
            update();
    }
}

void CppTimelineWidget::mousePressEvent(QMouseEvent* event) {
    int idx = featureAt(event->pos());
    if (idx >= 0) {
        int vi = idx / 100;
        int fi = idx % 100;
        const QString& anchor = m_versions[vi].features[fi].manualAnchor;
        emit featureClicked(anchor);
    }
}

void CppTimelineWidget::leaveEvent(QEvent*) {
    m_hoverVersion = -1;
    m_hoverFeature = -1;
    QToolTip::hideText();
    update();
}