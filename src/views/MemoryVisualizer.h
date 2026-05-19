#pragma once

#include <QWidget>
#include <QStringList>

class QComboBox;
class QPushButton;
class QTimer;

class MemoryVisualizer : public QWidget {
    Q_OBJECT

public:
    enum Scene {
        StackVariables,
        PointerToHeap,
        ReferenceAlias,
        MoveSemantics,
        SharedPtr,
        UniquePtr
    };
    Q_ENUM(Scene)

    explicit MemoryVisualizer(QWidget* parent = nullptr);

    void setScene(Scene scene);
    Scene currentScene() const;

    QSize sizeHint() const override;

signals:
    void backRequested();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void setupUi();
    void drawStack(QPainter& p);
    void drawHeap(QPainter& p);
    void drawScene(QPainter& p);
    void drawStackVars(QPainter& p);
    void drawPtrToHeap(QPainter& p);
    void drawRefAlias(QPainter& p);
    void drawMoveSemantics(QPainter& p);
    void drawSharedPtr(QPainter& p);
    void drawUniquePtr(QPainter& p);
    void drawArrow(QPainter& p, const QPointF& from, const QPointF& to,
                   const QColor& color, const QString& label = QString());
    void startAnimation();
    void advanceAnimation();

    Scene m_scene = StackVariables;
    int   m_animStep   = 0;
    int   m_animTotal   = 0;
    QTimer* m_animTimer = nullptr;

    QComboBox*  m_sceneCombo = nullptr;
    QPushButton* m_playBtn   = nullptr;

    static constexpr int kStackX  = 60;
    static constexpr int kStackW  = 460;
    static constexpr int kHeapX   = 60;
    static constexpr int kHeapW   = 400;
    static constexpr int kVarW    = 170;
    static constexpr int kVarH    = 52;
};