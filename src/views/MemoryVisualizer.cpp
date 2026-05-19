#include "MemoryVisualizer.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QPainter>
#include <QTimer>
#include <QPainterPath>
#include <QLinearGradient>
#include <QFont>
#include <QtMath>

MemoryVisualizer::MemoryVisualizer(QWidget* parent) : QWidget(parent) {
    setupUi();
    m_animTimer = new QTimer(this);
    m_animTimer->setInterval(35);
    connect(m_animTimer, &QTimer::timeout, this, &MemoryVisualizer::advanceAnimation);
}

void MemoryVisualizer::setupUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* bar = new QHBoxLayout;
    bar->setContentsMargins(12, 8, 12, 8);

    auto* backBtn = new QPushButton("← 仪表盘");
    backBtn->setFlat(true);
    backBtn->setStyleSheet("QPushButton { color: #185FA5; border: none; font-size: 13px; padding: 4px 12px; }"
                           "QPushButton:hover { background: #EBF5FF; border-radius: 4px; }");
    connect(backBtn, &QPushButton::clicked, this, &MemoryVisualizer::backRequested);

    auto* title = new QLabel("🧠 内存可视化");
    title->setStyleSheet("font-size: 14px; font-weight: bold; color: #1F1E1B;");

    m_sceneCombo = new QComboBox;
    m_sceneCombo->addItem("📦 栈变量",    StackVariables);
    m_sceneCombo->addItem("👉 指针与堆",   PointerToHeap);
    m_sceneCombo->addItem("🔗 引用别名",    ReferenceAlias);
    m_sceneCombo->addItem("📦➡️ 移动语义", MoveSemantics);
    m_sceneCombo->addItem("🔄 shared_ptr",  SharedPtr);
    m_sceneCombo->addItem("🔒 unique_ptr",  UniquePtr);
    m_sceneCombo->setStyleSheet(
        "QComboBox { padding: 4px 12px; border: 1px solid #E0E0E0; border-radius: 4px; background: white; font-size: 12px; }"
        "QComboBox:hover { border-color: #1A6FC2; }"
        "QComboBox QAbstractItemView { background: white; border: 1px solid #E0E0E0; selection-background-color: #EBF5FF; }");
    connect(m_sceneCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this] { setScene(static_cast<Scene>(m_sceneCombo->currentData().toInt())); });

    m_playBtn = new QPushButton("▶ 动画");
    m_playBtn->setFlat(true);
    m_playBtn->setStyleSheet("QPushButton { color: #3B6D11; border: none; font-size: 13px; padding: 4px 12px; }"
                             "QPushButton:hover { background: #EDF7E7; border-radius: 4px; }");
    connect(m_playBtn, &QPushButton::clicked, this, &MemoryVisualizer::startAnimation);

    bar->addWidget(backBtn);
    bar->addWidget(title);
    bar->addStretch();
    bar->addWidget(m_sceneCombo);
    bar->addWidget(m_playBtn);
    root->addLayout(bar);

    auto* sep = new QFrame;
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("QFrame { color: rgba(0,0,0,0.08); }");
    root->addWidget(sep);

    root->addStretch(1);
}

QSize MemoryVisualizer::sizeHint() const {
    return QSize(600, 500);
}

void MemoryVisualizer::setScene(Scene scene) {
    m_scene = scene;
    m_animStep = 0;
    m_animTotal = 0;
    m_animTimer->stop();
    update();
}

MemoryVisualizer::Scene MemoryVisualizer::currentScene() const {
    return m_scene;
}

void MemoryVisualizer::startAnimation() {
    m_animStep = 0;
    m_animTotal = 20;
    m_animTimer->start();
}

void MemoryVisualizer::advanceAnimation() {
    if (m_animStep >= m_animTotal) {
        m_animTimer->stop();
        return;
    }
    ++m_animStep;
    update();
}

void MemoryVisualizer::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRect cr = rect().adjusted(15, 60, -15, -15);

    p.fillRect(cr, QColor("#FAFAF9"));
    p.setPen(QPen(QColor("#E8E8E4"), 1));
    p.drawRoundedRect(cr, 8, 8);

    drawScene(p);
}

void MemoryVisualizer::drawArrow(QPainter& p, const QPointF& from, const QPointF& to,
                                  const QColor& color, const QString& label) {
    float t = qMin(1.0f, (float)m_animStep / qMax(1, m_animTotal));
    QPointF current = from + (to - from) * t;

    QPen pen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.drawLine(from, current);

    if (t >= 0.99) {
        double angle = qAtan2(to.y() - from.y(), to.x() - from.x());
        double arrowSize = 8;
        QPointF p1 = to - QPointF(qCos(angle - 0.6) * arrowSize, qSin(angle - 0.6) * arrowSize);
        QPointF p2 = to - QPointF(qCos(angle + 0.6) * arrowSize, qSin(angle + 0.6) * arrowSize);
        QPainterPath arrow;
        arrow.moveTo(to);
        arrow.lineTo(p1);
        arrow.lineTo(p2);
        arrow.closeSubpath();
        p.fillPath(arrow, color);

        if (!label.isEmpty()) {
            QPointF mid = (from + to) / 2.0;
            QFont f;
            f.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
            f.setPointSize(10);
            p.setFont(f);
            p.setPen(color.lighter(130));
            p.drawText(QRectF(mid.x() + 8, mid.y() - 12, 200, 20), Qt::AlignLeft, label);
        }
    }
}

void MemoryVisualizer::drawStack(QPainter& p) {
    int stackY = 70;
    int stackH = 180;

    QLinearGradient stackBg(0, stackY, 0, stackY + stackH);
    stackBg.setColorAt(0, QColor("#FFF8E1"));
    stackBg.setColorAt(1, QColor("#FFF3CD"));
    p.setPen(QPen(QColor("#D4A017"), 1.5, Qt::DashLine));
    p.setBrush(stackBg);
    p.drawRoundedRect(kStackX, stackY, kStackW, stackH, 6, 6);

    QFont lblFont;
    lblFont.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
    lblFont.setPointSize(11);
    lblFont.setBold(true);
    p.setFont(lblFont);
    p.setPen(QColor("#8B6914"));
    p.drawText(QRect(kStackX, stackY - 22, 100, 22), Qt::AlignLeft, "栈 Stack");
}

void MemoryVisualizer::drawHeap(QPainter& p) {
    int heapY = 290;
    int heapH = 140;

    QLinearGradient heapBg(0, heapY, 0, heapY + heapH);
    heapBg.setColorAt(0, QColor("#E3F2FD"));
    heapBg.setColorAt(1, QColor("#BBDEFB"));
    p.setPen(QPen(QColor("#1565C0"), 1.5, Qt::DashLine));
    p.setBrush(heapBg);
    p.drawRoundedRect(kHeapX, heapY, kHeapW, heapH, 6, 6);

    QFont lblFont;
    lblFont.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
    lblFont.setPointSize(11);
    lblFont.setBold(true);
    p.setFont(lblFont);
    p.setPen(QColor("#0D47A1"));
    p.drawText(QRect(kHeapX, heapY - 22, 100, 22), Qt::AlignLeft, "堆 Heap");
}

void MemoryVisualizer::drawScene(QPainter& p) {
    switch (m_scene) {
    case StackVariables:  drawStack(p); drawStackVars(p);   break;
    case PointerToHeap:  drawStack(p); drawHeap(p); drawPtrToHeap(p);   break;
    case ReferenceAlias:  drawStack(p); drawRefAlias(p);   break;
    case MoveSemantics:  drawStack(p); drawMoveSemantics(p);   break;
    case SharedPtr:  drawStack(p); drawHeap(p); drawSharedPtr(p);   break;
    case UniquePtr:  drawStack(p); drawHeap(p); drawUniquePtr(p);   break;
    }
}

void MemoryVisualizer::drawStackVars(QPainter& p) {
    int y = 90;
    QStringList names  = {"int a", "double b", "char c"};
    QStringList values = {"42", "3.14", "'X'"};
    QStringList addrs  = {"0x7fff1000", "0x7fff0ff8", "0x7fff0ff7"};
    QList<QColor> colors = {QColor("#E8F5E9"), QColor("#FCE4EC"), QColor("#E8EAF6")};

    for (int i = 0; i < 3; ++i) {
        int vy = y + i * (kVarH + 8);
        QRect varRect(kStackX + 20, vy, kVarW, kVarH);

        p.setPen(QPen(colors[i].darker(150), 1));
        p.setBrush(colors[i]);
        p.drawRoundedRect(varRect, 5, 5);

        QFont nameFont("Consolas", 11, QFont::Bold);
        p.setFont(nameFont);
        p.setPen(QColor("#1F1E1B"));
        p.drawText(varRect.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, names[i]);

        QFont valFont("Consolas", 14, QFont::Bold);
        p.setFont(valFont);
        p.setPen(QColor("#185FA5"));
        p.drawText(varRect, Qt::AlignCenter, values[i]);

        QFont addrFont("Consolas", 8);
        p.setFont(addrFont);
        p.setPen(QColor("#9E9E9E"));
        p.drawText(varRect.adjusted(8, 0, -8, -4), Qt::AlignRight | Qt::AlignBottom, addrs[i]);
    }

    QFont tipFont;
    tipFont.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
    tipFont.setPointSize(10);
    p.setFont(tipFont);
    p.setPen(QColor("#6E6D68"));
    p.drawText(QRect(kStackX + kVarW + 40, 100, 200, 60), Qt::AlignLeft,
               "局部变量分配在栈上\n函数返回后自动释放\n地址向下增长");
}

void MemoryVisualizer::drawPtrToHeap(QPainter& p) {
    int stackVarY = 110;
    QRect varRect(kStackX + 20, stackVarY, kVarW, kVarH);

    p.setPen(QPen(QColor("#BBDEFB").darker(150), 1));
    p.setBrush(QColor("#BBDEFB"));
    p.drawRoundedRect(varRect, 5, 5);

    QFont f("Consolas", 11, QFont::Bold);
    p.setFont(f);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(varRect.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, "int* p");

    p.setPen(QColor("#185FA5"));
    QFont vf("Consolas", 13, QFont::Bold);
    p.setFont(vf);
    p.drawText(varRect, Qt::AlignCenter, "0xA100");

    QFont af("Consolas", 8);
    p.setFont(af);
    p.setPen(QColor("#9E9E9E"));
    p.drawText(varRect.adjusted(8, 0, -8, -4), Qt::AlignRight | Qt::AlignBottom, "0x7fff1000");

    int heapVarY = 330;
    QRect heapVar(kHeapX + 40, heapVarY, kVarW - 30, kVarH);
    p.setPen(QPen(QColor("#A5D6A7").darker(140), 1));
    p.setBrush(QColor("#A5D6A7"));
    p.drawRoundedRect(heapVar, 5, 5);

    p.setPen(QColor("#1F1E1B"));
    QFont hf("Consolas", 11, QFont::Bold);
    p.setFont(hf);
    p.drawText(heapVar.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, "int");

    QFont hv("Consolas", 14, QFont::Bold);
    p.setFont(hv);
    p.setPen(QColor("#3B6D11"));
    p.drawText(heapVar, Qt::AlignCenter, "42");

    p.setFont(af);
    p.setPen(QColor("#9E9E9E"));
    p.drawText(heapVar.adjusted(8, 0, -8, -4), Qt::AlignRight | Qt::AlignBottom, "0xA100");

    drawArrow(p, QPointF(varRect.right(), varRect.center().y() + 6),
              QPointF(heapVar.left(), heapVar.center().y()),
              QColor("#D32F2F"), "p 指向堆上的 int");

    QFont tipFont;
    tipFont.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
    tipFont.setPointSize(10);
    p.setFont(tipFont);
    p.setPen(QColor("#6E6D68"));
    p.drawText(QRect(kStackX + kVarW + 40, 140, 220, 80), Qt::AlignLeft,
               "p 是指针，存储的是地址（不是值）\n实际数据分配在堆上\n使用完必须 delete p");
}

void MemoryVisualizer::drawRefAlias(QPainter& p) {
    int vy1 = 100, vy2 = 180;
    int rx = kStackX + 20;

    QRect varA(rx, vy1, kVarW, kVarH);
    p.setPen(QPen(QColor("#C8E6C9").darker(150), 1));
    p.setBrush(QColor("#C8E6C9"));
    p.drawRoundedRect(varA, 5, 5);

    QFont f("Consolas", 11, QFont::Bold);
    p.setFont(f);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(varA.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, "int a");

    QFont vf("Consolas", 15, QFont::Bold);
    p.setFont(vf);
    p.setPen(QColor("#185FA5"));
    p.drawText(varA, Qt::AlignCenter, "42");

    QRect varR(rx + 60, vy2, kVarW, kVarH);
    p.setPen(QPen(QColor("#F8BBD0").darker(140), 1));
    p.setBrush(QColor("#F8BBD0"));
    p.drawRoundedRect(varR, 5, 5);

    p.setFont(f);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(varR.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, "int& r = a");

    p.setFont(vf);
    p.setPen(QColor("#C62828"));
    p.drawText(varR, Qt::AlignCenter, "42");

    QPen dashPen(QColor("#E91E63"), 2.5, Qt::DashLine);
    p.setPen(dashPen);
    float t = qMin(1.0f, (float)m_animStep / qMax(1, m_animTotal));
    QPointF p1(varA.right() + 10, varA.center().y());
    QPointF p2(varR.right() + 10, varR.center().y());
    QPointF mid(p1.x() + 50, (p1.y() + p2.y()) / 2);
    QPointF cp(p1.x() + 30, p1.y());

    QPainterPath path;
    path.moveTo(p1);
    path.cubicTo(cp + QPointF(0, (p2.y() - p1.y()) * 0.4),
                 QPointF(p1.x() + 50, p2.y() - (p2.y() - p1.y()) * 0.4), p2);

    if (t < 1.0) {
        QPainterPath partial;
        partial.moveTo(p1);
        double totalLen = path.length();
        double target = totalLen * t;
        double traveled = 0;
        for (double s = 0; s <= 1.0 && traveled < target; s += 0.02) {
            double pct = path.percentAtLength(traveled);
            if (pct < 0) pct = 0;
            partial.lineTo(path.pointAtPercent(pct));
            traveled = totalLen * s;
        }
        p.drawPath(partial);
    } else {
        p.drawPath(path);
    }

    QPointF lblPos(p2.x() + 15, (p1.y() + p2.y()) / 2);
    QFont tipFont;
    tipFont.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
    tipFont.setPointSize(10);
    p.setFont(tipFont);
    p.setPen(QColor("#C62828"));
    p.drawText(QRectF(lblPos.x(), lblPos.y() - 15, 220, 30), Qt::AlignLeft,
               "引用 r 是 a 的别名\n修改 r 就是修改 a");
}

void MemoryVisualizer::drawMoveSemantics(QPainter& p) {
    float t = qMin(1.0f, (float)m_animStep / qMax(1, m_animTotal));
    int vy1 = 95, vy2 = 175;
    int rx = kStackX + 20;

    QRect varA(rx, vy1, kVarW + 40, kVarH);
    p.setPen(QPen(QColor("#C8E6C9").darker(150), 1));
    p.setBrush(QColor("#C8E6C9"));
    p.drawRoundedRect(varA, 5, 5);

    QFont f("Consolas", 11, QFont::Bold);
    p.setFont(f);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(varA.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, "string s1");

    QFont vf("Consolas", 12, QFont::Bold);
    p.setFont(vf);

    int alpha1 = 255 - (int)(t * 220);
    QColor valColor1("#185FA5");
    valColor1.setAlpha(alpha1);
    p.setPen(valColor1);
    p.drawText(varA, Qt::AlignCenter, "\"hello\"");

    if (t > 0.4) {
        p.setPen(QColor("#D32F2F"));
        QFont ef("Consolas", 9);
        p.setFont(ef);
        p.drawText(varA.adjusted(0, kVarH / 2, -8, 0), Qt::AlignRight | Qt::AlignBottom,
                   "(已移走)");
    }

    QRect varB(rx + 60, vy2, kVarW + 40, kVarH);
    p.setPen(QPen(QColor("#F8BBD0").darker(140), 1));
    p.setBrush(QColor("#F8BBD0"));
    p.drawRoundedRect(varB, 5, 5);

    p.setFont(f);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(varB.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, "string s2");

    p.setFont(vf);
    if (t > 0.3) {
        int alpha2 = 30 + (int)(t * 225);
        QColor valColor2("#C62828");
        valColor2.setAlpha(alpha2);
        p.setPen(valColor2);
        p.drawText(varB, Qt::AlignCenter, "\"hello\"");
    }

    drawArrow(p, QPointF(varA.right() + 10, varA.center().y()),
              QPointF(varB.left() - 15, varB.center().y()),
              QColor("#E91E63"), "std::move(s1)\n资源转移");

    QFont tipFont;
    tipFont.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
    tipFont.setPointSize(10);
    p.setFont(tipFont);
    p.setPen(QColor("#6E6D68"));
    p.drawText(QRect(rx + kVarW + 90, 120, 220, 80), Qt::AlignLeft,
               "s2 = std::move(s1)\ns1 的内部资源\n转移到 s2\ns1 变为空状态");
}

void MemoryVisualizer::drawSharedPtr(QPainter& p) {
    int sy = 100;
    int sx = kStackX + 20;

    QRect sp1(sx, sy, kVarW + 20, kVarH);
    p.setPen(QPen(QColor("#B3E5FC").darker(140), 1));
    p.setBrush(QColor("#B3E5FC"));
    p.drawRoundedRect(sp1, 5, 5);

    QFont f("Consolas", 11, QFont::Bold);
    p.setFont(f);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(sp1.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop,
               "shared_ptr<int> sp1");

    QRect sp2(sx, sy + kVarH + 15, kVarW + 20, kVarH);
    p.setPen(QPen(QColor("#B3E5FC").darker(140), 1));
    p.setBrush(QColor("#B3E5FC"));
    p.drawRoundedRect(sp2, 5, 5);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(sp2.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop,
               "shared_ptr<int> sp2");

    int hy = 340;
    int hx = kHeapX + 30;
    QRect heapBlock(hx, hy, kVarW - 30, kVarH + 10);
    p.setPen(QPen(QColor("#A5D6A7").darker(140), 1));
    p.setBrush(QColor("#A5D6A7"));
    p.drawRoundedRect(heapBlock, 5, 5);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(heapBlock.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, "int");
    QFont hv("Consolas", 14, QFont::Bold);
    p.setFont(hv);
    p.setPen(QColor("#3B6D11"));
    p.drawText(heapBlock, Qt::AlignCenter, "42");

    QRect refBlock(hx + kVarW + 10, hy, 90, kVarH + 10);
    p.setPen(QPen(QColor("#FFCC80").darker(140), 2));
    p.setBrush(QColor("#FFF3E0"));
    p.drawRoundedRect(refBlock, 5, 5);

    QFont rf("Consolas", 11, QFont::Bold);
    p.setFont(rf);
    p.setPen(QColor("#E65100"));
    p.drawText(refBlock.adjusted(0, 10, 0, 0), Qt::AlignHCenter | Qt::AlignTop,
               "引用\n计数");
    QFont rv("Consolas", 16, QFont::Bold);
    p.setFont(rv);
    p.drawText(refBlock, Qt::AlignCenter, "2");

    drawArrow(p, QPointF(sp1.right(), sp1.center().y()),
              QPointF(heapBlock.left(), heapBlock.top() + 25),
              QColor("#0277BD"), "sp1 指向");

    drawArrow(p, QPointF(sp2.right(), sp2.center().y()),
              QPointF(heapBlock.left(), heapBlock.bottom() - 25),
              QColor("#0277BD"), "sp2 指向");

    QFont tipFont;
    tipFont.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
    tipFont.setPointSize(10);
    p.setFont(tipFont);
    p.setPen(QColor("#6E6D68"));
    p.drawText(QRect(sx + kVarW + 70, 130, 200, 60), Qt::AlignLeft,
               "两个 shared_ptr\n共享同一对象\n引用计数 = 2\n自动释放");
}

void MemoryVisualizer::drawUniquePtr(QPainter& p) {
    float t = qMin(1.0f, (float)m_animStep / qMax(1, m_animTotal));
    int uy = 100;
    int ux = kStackX + 20;

    QRect up1(ux, uy, kVarW + 30, kVarH);
    int alpha1 = 255 - (int)(t * 200);
    QColor bg1 = QColor("#E1BEE7");
    bg1.setAlpha(alpha1);
    QColor border1 = QColor("#E1BEE7").darker(140);
    border1.setAlpha(alpha1);
    p.setPen(QPen(border1, 1));
    p.setBrush(bg1);
    p.drawRoundedRect(up1, 5, 5);

    QFont f("Consolas", 11, QFont::Bold);
    p.setFont(f);
    QColor text1("#1F1E1B");
    text1.setAlpha(alpha1);
    p.setPen(text1);
    p.drawText(up1.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop,
               "unique_ptr<int> up1");

    if (t > 0.5) {
        p.setPen(QColor("#D32F2F"));
        QFont sf("Consolas", 9);
        p.setFont(sf);
        p.drawText(up1.adjusted(0, kVarH / 2, -8, 0), Qt::AlignRight | Qt::AlignBottom,
                   "(nullptr)");
    }

    QRect up2(ux + 50, uy + kVarH + 18, kVarW + 30, kVarH);
    p.setPen(QPen(QColor("#E1BEE7").darker(140), 1));
    p.setBrush(QColor("#E1BEE7"));
    p.drawRoundedRect(up2, 5, 5);
    p.setFont(f);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(up2.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop,
               "unique_ptr<int> up2");

    int hy = 350;
    int hx = kHeapX + 30;
    QRect heapBlock(hx, hy, kVarW - 20, kVarH);
    p.setPen(QPen(QColor("#A5D6A7").darker(140), 1));
    p.setBrush(QColor("#A5D6A7"));
    p.drawRoundedRect(heapBlock, 5, 5);
    p.setFont(f);
    p.setPen(QColor("#1F1E1B"));
    p.drawText(heapBlock.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop, "int");
    QFont hv("Consolas", 15, QFont::Bold);
    p.setFont(hv);
    p.setPen(QColor("#3B6D11"));
    p.drawText(heapBlock, Qt::AlignCenter, "42");

    if (t < 0.5) {
        drawArrow(p, QPointF(up1.right() - 10, up1.center().y()),
                  QPointF(heapBlock.left(), heapBlock.top() + 20),
                  QColor("#7B1FA2"), "up1 拥有");
    } else {
        drawArrow(p, QPointF(up2.right() - 10, up2.center().y()),
                  QPointF(heapBlock.left(), heapBlock.top() + 20),
                  QColor("#7B1FA2"),
                  "up2 接管\n所有权转移");
    }

    QFont tipFont;
    tipFont.setFamilies({"Microsoft YaHei", "Segoe UI", "Noto Sans CJK SC", "sans-serif"});
    tipFont.setPointSize(10);
    p.setFont(tipFont);
    p.setPen(QColor("#6E6D68"));
    p.drawText(QRect(kStackX + kVarW + 100, 130, 220, 60), Qt::AlignLeft,
               "up2 = std::move(up1)\n独占所有权转移\nup1 变为 nullptr");
}