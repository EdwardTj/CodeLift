#include "CodeEditor.h"

#include <QTimer>
#include <QFont>
#include <QPainter>
#include <QResizeEvent>
#include <QTextBlock>

CodeEditor::CodeEditor(QWidget* parent) : QPlainTextEdit(parent) {
    setupStyle();

    m_lineNumberArea = new LineNumberArea(this);

    connect(this, &CodeEditor::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest,     this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();

    m_idleTimer = new QTimer(this);
    m_idleTimer->setSingleShot(true);
    connect(m_idleTimer, &QTimer::timeout, this, [this]() {
        emit inputIdle(toPlainText());
    });

    connect(this, &QPlainTextEdit::textChanged, this, &CodeEditor::onTextChanged);
}

void CodeEditor::setCode(const QString& code) {
    m_lastSavedCode = code;
    m_dirty = false;
    setPlainText(code);
}

QString CodeEditor::code() const {
    return toPlainText();
}

int CodeEditor::lineCount() const {
    return document()->blockCount();
}

bool CodeEditor::isDirty() const {
    return m_dirty;
}

void CodeEditor::setIdleDebounce(int debounceMs) {
    m_debounceMs = debounceMs;
}

void CodeEditor::setErrorLines(const QSet<int>& lines) {
    m_errorLines = lines;
    m_lineNumberArea->update();
}

void CodeEditor::clearErrorLines() {
    m_errorLines.clear();
    m_lineNumberArea->update();
}

void CodeEditor::onTextChanged() {
    m_idleTimer->start(m_debounceMs);

    bool wasDirty = m_dirty;
    m_dirty = (toPlainText() != m_lastSavedCode);
    if (m_dirty != wasDirty)
        emit dirtyChanged(m_dirty);
}

int CodeEditor::lineNumberAreaWidth() {
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }
    int space = 8 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
    return space;
}

void CodeEditor::updateLineNumberAreaWidth(int) {
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect& rect, int dy) {
    if (dy)
        m_lineNumberArea->scroll(0, dy);
    else
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());

    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void CodeEditor::resizeEvent(QResizeEvent* e) {
    QPlainTextEdit::resizeEvent(e);
    QRect cr = contentsRect();
    m_lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::highlightCurrentLine() {
    QList<QTextEdit::ExtraSelection> selections;
    QTextEdit::ExtraSelection sel;
    sel.format.setBackground(QColor("#2A2D2E"));
    sel.format.setProperty(QTextFormat::FullWidthSelection, true);
    sel.cursor = textCursor();
    sel.cursor.clearSelection();
    selections.append(sel);
    setExtraSelections(selections);
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent* event) {
    QPainter painter(m_lineNumberArea);
    painter.fillRect(event->rect(), QColor("#1E1E1E"));

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            int lineNum = blockNumber + 1;
            if (m_errorLines.contains(lineNum)) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor("#F44747"));
                int dotR = 4;
                painter.drawEllipse(3, top + (fontMetrics().height() - dotR * 2) / 2, dotR * 2, dotR * 2);
                painter.setBrush(Qt::NoBrush);

                painter.setPen(QColor("#F44747"));
                painter.setFont(font());
                painter.drawText(12, top, m_lineNumberArea->width() - 4, fontMetrics().height(),
                                 Qt::AlignRight, QString::number(lineNum));
            } else {
                painter.setPen(QColor("#858585"));
                painter.setFont(font());
                painter.drawText(0, top, m_lineNumberArea->width() - 4, fontMetrics().height(),
                                 Qt::AlignRight, QString::number(lineNum));
            }
        }

        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void CodeEditor::setupStyle() {
    QFont font("Consolas", 11);
    font.setStyleHint(QFont::Monospace);
    setFont(font);
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);

    setStyleSheet(R"CSS(
        QPlainTextEdit {
            background: #1E1E1E;
            color: #D4D4D4;
            border: none;
            padding: 8px;
            selection-background-color: #264F78;
            selection-color: #FFFFFF;
        }
    )CSS");

    setLineWrapMode(QPlainTextEdit::NoWrap);
}
