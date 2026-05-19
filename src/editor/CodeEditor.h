#pragma once

#include <QPlainTextEdit>
#include <QWidget>

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT

public:
    explicit CodeEditor(QWidget* parent = nullptr);

    void setCode(const QString& code);
    QString code() const;
    int lineCount() const;
    bool isDirty() const;

    void setErrorLines(const QSet<int>& lines);
    void clearErrorLines();

    void lineNumberAreaPaintEvent(QPaintEvent* event);
    int lineNumberAreaWidth();

signals:
    void inputIdle(const QString& currentCode);
    void dirtyChanged(bool dirty);

public slots:
    void setIdleDebounce(int debounceMs);

private slots:
    void onTextChanged();
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect& rect, int dy);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void setupStyle();

    QWidget* m_lineNumberArea = nullptr;
    QTimer*  m_idleTimer      = nullptr;
    int      m_debounceMs     = 30000;
    bool     m_dirty          = false;
    QString  m_lastSavedCode;
    QSet<int> m_errorLines;
};

class LineNumberArea : public QWidget {
public:
    LineNumberArea(CodeEditor* editor) : QWidget(editor), m_editor(editor) {}

    QSize sizeHint() const override {
        return QSize(m_editor->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        m_editor->lineNumberAreaPaintEvent(event);
    }

private:
    CodeEditor* m_editor = nullptr;
};
