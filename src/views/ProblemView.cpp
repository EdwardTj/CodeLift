#include "ProblemView.h"
#include "HistoryPanel.h"
#include "editor/CodeEditor.h"
#include "editor/CppHighlighter.h"
#include "runner/CompilerRunner.h"
#include "core/ProblemRepository.h"
#include "core/SubmissionRepository.h"
#include "core/Database.h"
#include "core/StyleChecker.h"
#include "core/AppConfig.h"
#include "core/ErrorTranslator.h"

#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QPlainTextEdit>
#include <QTabWidget>
#include <QMessageBox>
#include <QDialog>
#include <QInputDialog>
#include <QTimer>
#include <QScrollBar>
#include <QFileDialog>
#include <QDir>
#include <QFile>
#include <QSet>
#include <QRegularExpression>
#include <functional>

ProblemView::ProblemView(QWidget* parent) : QWidget(parent) {
    setupUi();

    m_editor->setIdleDebounce(AppConfig::instance().autosaveDebounceMs());
    m_runner = new CompilerRunner(this);
    connect(m_runner, &CompilerRunner::compileStarted,    this, &ProblemView::onCompileStarted);
    connect(m_runner, &CompilerRunner::compileFinished,   this, &ProblemView::onCompileFinished);
    connect(m_runner, &CompilerRunner::runStarted,        this, &ProblemView::onRunStarted);
    connect(m_runner, &CompilerRunner::runFinished,       this, &ProblemView::onRunFinished);
    connect(m_runner, &CompilerRunner::runTimedOut,       this, &ProblemView::onRunTimedOut);

    m_sessionTimer = new QTimer(this);
    m_sessionTimer->setInterval(1000);
    connect(m_sessionTimer, &QTimer::timeout, this, &ProblemView::onTimerTick);
}

void ProblemView::setupUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 8, 12, 12);
    root->setSpacing(8);

    auto* topBar = new QHBoxLayout;
    auto* back = new QPushButton("← 返回");
    back->setFlat(true);
    back->setStyleSheet("QPushButton { color: #1A6FC2; border: none; font-size: 13px; }"
                        "QPushButton:hover { text-decoration: underline; }");
    connect(back, &QPushButton::clicked, this, &ProblemView::backRequested);

    m_breadcrumb = new QLabel;
    m_breadcrumb->setStyleSheet("color: #6E6D68;");

    m_timerLabel = new QLabel("⏱ 00:00");
    m_timerLabel->setStyleSheet("color: #6E6D68; font-size: 13px; font-family: Consolas, monospace;");

    topBar->addWidget(back);
    topBar->addWidget(m_breadcrumb);
    topBar->addStretch();
    topBar->addWidget(m_timerLabel);
    root->addLayout(topBar);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(buildLeftPanel());
    splitter->addWidget(buildRightPanel());
    splitter->setSizes({500, 700});
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    root->addWidget(splitter, 1);
}

QWidget* ProblemView::buildLeftPanel() {
    auto* panel = new QWidget;
    auto* v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 8, 0);
    v->setSpacing(8);

    m_description = new QTextBrowser;
    m_description->setOpenExternalLinks(false);
    m_description->setStyleSheet(R"CSS(
        QTextBrowser {
            background: white;
            border: 0.5px solid rgba(0,0,0,0.08);
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 13px;
        }
    )CSS");
    v->addWidget(m_description, 1);

    m_knowledgeCard = new QFrame;
    m_knowledgeCard->setStyleSheet("QFrame { background: #EBF5FF; border: 0.5px solid #B8D8F8; "
                                   "border-radius: 8px; padding: 8px 12px; }");
    auto* kLayout = new QHBoxLayout(m_knowledgeCard);
    kLayout->setContentsMargins(0, 0, 0, 0);
    m_knowledgeLabel = new QLabel;
    m_knowledgeLabel->setStyleSheet("font-size: 12px; color: #185FA5;");
    kLayout->addWidget(m_knowledgeLabel);
    auto* manualLink = new QPushButton("查看手册 ↗");
    manualLink->setFlat(true);
    manualLink->setStyleSheet("QPushButton { color: #185FA5; border: none; font-size: 12px; }"
                              "QPushButton:hover { text-decoration: underline; }");
    connect(manualLink, &QPushButton::clicked, this, [this]() {
        if (!m_problem.manualAnchor.isEmpty())
            emit manualAnchorRequested(m_problem.manualAnchor);
    });
    kLayout->addStretch();
    kLayout->addWidget(manualLink);
    v->addWidget(m_knowledgeCard);

    m_hintsToggleBtn = new QPushButton;
    m_hintsToggleBtn->setFlat(true);
    m_hintsToggleBtn->setStyleSheet("QPushButton { color: #6E6D68; border: none; font-size: 12px; font-weight: 500; text-align: left; }"
                                    "QPushButton:hover { color: #1F1E1B; }");
    connect(m_hintsToggleBtn, &QPushButton::clicked, this, [this]() {
        m_hintsExpanded = !m_hintsExpanded;
        m_hintsLabel->setVisible(m_hintsExpanded);
        m_unlockHintBtn->setVisible(m_hintsExpanded);
        updateHintsDisplay();
    });
    v->addWidget(m_hintsToggleBtn);

    m_hintsPanel = new QWidget;
    auto* hintsLayout = new QVBoxLayout(m_hintsPanel);
    hintsLayout->setContentsMargins(0, 0, 0, 0);
    hintsLayout->setSpacing(4);
    m_hintsLabel = new QLabel;
    m_hintsLabel->setStyleSheet("font-size: 12px; color: #6E6D68;");
    m_hintsLabel->setWordWrap(true);
    m_hintsLabel->setVisible(false);
    hintsLayout->addWidget(m_hintsLabel);
    m_unlockHintBtn = new QPushButton;
    m_unlockHintBtn->setFlat(true);
    m_unlockHintBtn->setStyleSheet("QPushButton { color: #C27A1A; border: none; font-size: 12px; }"
                                   "QPushButton:hover { text-decoration: underline; }");
    m_unlockHintBtn->setVisible(false);
    connect(m_unlockHintBtn, &QPushButton::clicked, this, &ProblemView::onUnlockHint);
    hintsLayout->addWidget(m_unlockHintBtn);
    v->addWidget(m_hintsPanel);

    m_ioExamplePanel = new QWidget;
    auto* ioLayout = new QVBoxLayout(m_ioExamplePanel);
    ioLayout->setContentsMargins(0, 0, 0, 0);
    ioLayout->setSpacing(4);
    v->addWidget(m_ioExamplePanel);

    auto* bottomBtns = new QHBoxLayout;
    bottomBtns->setSpacing(8);

    auto* refBtn = new QPushButton("👁 参考代码");
    refBtn->setStyleSheet("QPushButton { background: #F0F0F0; color: #333; padding: 5px 10px; "
                          "border: 0.5px solid #CCC; border-radius: 6px; font-size: 12px; }"
                          "QPushButton:hover { background: #E0E0E0; }");
    connect(refBtn, &QPushButton::clicked, this, &ProblemView::onReferenceClicked);

    auto* noteBtn = new QPushButton("📝 我的笔记");
    noteBtn->setStyleSheet("QPushButton { background: #F0F0F0; color: #333; padding: 5px 10px; "
                           "border: 0.5px solid #CCC; border-radius: 6px; font-size: 12px; }"
                           "QPushButton:hover { background: #E0E0E0; }");
    connect(noteBtn, &QPushButton::clicked, this, &ProblemView::onNoteClicked);

    auto* markBtn = new QPushButton("🚩 标记");
    markBtn->setStyleSheet("QPushButton { background: #F0F0F0; color: #333; padding: 5px 10px; "
                           "border: 0.5px solid #CCC; border-radius: 6px; font-size: 12px; }"
                           "QPushButton:hover { background: #E0E0E0; }");
    connect(markBtn, &QPushButton::clicked, this, [this]() {
        Submission s;
        s.problemId = m_problem.id;
        s.code      = m_editor->code();
        s.kind      = "manual";
        s.note      = "标记";
        SubmissionRepository::save(s);
        m_history->refresh();
        showAutosaveHint();
    });

    bottomBtns->addWidget(refBtn);
    bottomBtns->addWidget(noteBtn);
    bottomBtns->addWidget(markBtn);
    bottomBtns->addStretch();
    v->addLayout(bottomBtns);

    return panel;
}

QWidget* ProblemView::buildRightPanel() {
    auto* panel = new QWidget;
    auto* v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(8);

    auto* editorHeader = new QHBoxLayout;
    m_editorStatus = new QLabel("main.cpp");
    m_editorStatus->setStyleSheet("font-size: 11px; color: #858585; font-family: Consolas, monospace; "
                                  "background: #252526; padding: 2px 8px; border-radius: 3px;");
    m_dirtyIndicator = new QLabel;
    m_dirtyIndicator->setStyleSheet("font-size: 11px; color: #C27A1A; font-weight: bold;");
    editorHeader->addWidget(m_editorStatus);
    editorHeader->addWidget(m_dirtyIndicator);
    editorHeader->addStretch();
    v->addLayout(editorHeader);

    m_editor = new CodeEditor;
    new CppHighlighter(m_editor->document());
    connect(m_editor, &CodeEditor::inputIdle, this, &ProblemView::onAutosave);
    connect(m_editor, &CodeEditor::dirtyChanged, this, [this](bool dirty) {
        m_dirtyIndicator->setText(dirty ? " *" : QString());
    });
    v->addWidget(m_editor, 1);

    m_stdinInput = new QPlainTextEdit;
    m_stdinInput->setPlaceholderText("自定义 stdin (留空使用测试用例输入)");
    m_stdinInput->setMaximumHeight(60);
    m_stdinInput->setStyleSheet("QPlainTextEdit { background: #F8F8F8; border: 0.5px solid #CCC; "
                                "border-radius: 4px; font-family: Consolas, monospace; font-size: 12px; padding: 4px; }");
    v->addWidget(m_stdinInput);

    auto* btnRow = new QHBoxLayout;
    m_runBtn = new QPushButton("▶ 运行");
    m_runBtn->setShortcut(QKeySequence("Ctrl+Return"));
    m_runBtn->setStyleSheet("QPushButton { background: #EAF3DE; color: #3B6D11; padding: 6px 14px; "
                            "border: 0.5px solid #639922; border-radius: 6px; }"
                            "QPushButton:hover { background: #DCE9CC; }");
    connect(m_runBtn, &QPushButton::clicked, this, &ProblemView::onRunClicked);

    m_submitBtn = new QPushButton("✓ 提交判分");
    m_submitBtn->setShortcut(QKeySequence("Ctrl+Shift+Return"));
    m_submitBtn->setStyleSheet("QPushButton { background: #E0ECFF; color: #1A6FC2; padding: 6px 14px; "
                               "border: 0.5px solid #4A8FD4; border-radius: 6px; }"
                               "QPushButton:hover { background: #CCE0FF; }");
    connect(m_submitBtn, &QPushButton::clicked, this, &ProblemView::onSubmitClicked);

    m_compareBtn = new QPushButton("⇄ 对比参考");
    m_compareBtn->setStyleSheet("QPushButton { background: #F0F0F0; color: #333; padding: 6px 14px; "
                                "border: 0.5px solid #CCC; border-radius: 6px; }"
                                "QPushButton:hover { background: #E0E0E0; }");
    connect(m_compareBtn, &QPushButton::clicked, this, &ProblemView::onCompareReferenceClicked);

    auto* saveBtn = new QPushButton("📑 保存快照");
    saveBtn->setShortcut(QKeySequence("Ctrl+S"));
    saveBtn->setStyleSheet("QPushButton { background: #F0F0F0; color: #333; padding: 6px 14px; "
                           "border: 0.5px solid #CCC; border-radius: 6px; font-size: 12px; }"
                           "QPushButton:hover { background: #E0E0E0; }");
    connect(saveBtn, &QPushButton::clicked, this, &ProblemView::onSaveSnapshot);

    btnRow->addWidget(m_runBtn);
    btnRow->addWidget(m_submitBtn);
    btnRow->addWidget(m_compareBtn);
    btnRow->addWidget(saveBtn);
    btnRow->addStretch();
    v->addLayout(btnRow);

    m_outputTabs = new QTabWidget;

    m_outputText = new QPlainTextEdit;
    m_outputText->setReadOnly(true);
    m_outputText->setStyleSheet("QPlainTextEdit { background: white; font-family: Consolas, monospace; font-size: 12px; }");

    m_compileText = new QPlainTextEdit;
    m_compileText->setReadOnly(true);
    m_compileText->setStyleSheet("QPlainTextEdit { background: white; font-family: Consolas, monospace; font-size: 12px; }");

    m_testText = new QPlainTextEdit;
    m_testText->setReadOnly(true);
    m_testText->setStyleSheet("QPlainTextEdit { background: white; font-family: Consolas, monospace; font-size: 12px; }");

    m_outputTabs->addTab(m_outputText, "输出");
    m_outputTabs->addTab(m_compileText, "编译信息");
    m_outputTabs->addTab(m_testText, "测试用例");

    v->addWidget(m_outputTabs);

    m_runStatusLabel = new QLabel;
    m_runStatusLabel->setStyleSheet("font-size: 11px; color: #6E6D68; padding: 2px 4px;");
    v->addWidget(m_runStatusLabel);

    m_history = new HistoryPanel;
    m_history->setMaximumHeight(180);
    connect(m_history, &HistoryPanel::versionSelected, this, [this](int submissionId) {
        if (m_editor->isDirty()) {
            Submission autosave;
            autosave.problemId = m_problem.id;
            autosave.code      = m_editor->code();
            autosave.kind      = "autosave";
            SubmissionRepository::save(autosave);
        }
        Submission sub = SubmissionRepository::byId(submissionId);
        if (sub.id != -1)
            m_editor->setCode(sub.code);
        m_history->refresh();
    });
    connect(m_history, &HistoryPanel::snapshotRequested, this, &ProblemView::onSaveSnapshot);
    connect(m_history, &HistoryPanel::compareRequested, this, [this](int id1, int id2) {
        Submission sub1 = SubmissionRepository::byId(id1);
        Submission sub2 = SubmissionRepository::byId(id2);
        QString code1 = sub1.code;
        QString code2 = sub2.code;

        QDialog dlg(this);
        dlg.setWindowTitle("对比两个版本");
        dlg.resize(900, 500);
        auto* layout = new QHBoxLayout(&dlg);
        auto* leftEdit = new QPlainTextEdit;
        leftEdit->setReadOnly(true);
        leftEdit->setPlainText(code1);
        leftEdit->setStyleSheet("QPlainTextEdit { font-family: Consolas, monospace; font-size: 12px; }");
        auto* rightEdit = new QPlainTextEdit;
        rightEdit->setReadOnly(true);
        rightEdit->setPlainText(code2);
        rightEdit->setStyleSheet("QPlainTextEdit { font-family: Consolas, monospace; font-size: 12px; }");

        {
            QStringList leftLines = code1.split('\n');
            QStringList rightLines = code2.split('\n');
            QList<QTextEdit::ExtraSelection> leftSel, rightSel;
            int maxLines = qMax(leftLines.size(), rightLines.size());
            for (int i = 0; i < maxLines; ++i) {
                QString ll = i < leftLines.size() ? leftLines[i] : QString();
                QString rl = i < rightLines.size() ? rightLines[i] : QString();
                if (ll != rl) {
                    if (i < leftLines.size()) {
                        QTextEdit::ExtraSelection es;
                        es.format.setBackground(QColor("#FFEBEE"));
                        es.format.setProperty(QTextFormat::FullWidthSelection, true);
                        es.cursor = leftEdit->textCursor();
                        es.cursor.movePosition(QTextCursor::Start);
                        es.cursor.movePosition(QTextCursor::Down, QTextCursor::MoveAnchor, i);
                        es.cursor.movePosition(QTextCursor::EndOfLine, QTextCursor::KeepAnchor);
                        leftSel.append(es);
                    }
                    if (i < rightLines.size()) {
                        QTextEdit::ExtraSelection es;
                        es.format.setBackground(QColor("#E8F5E9"));
                        es.format.setProperty(QTextFormat::FullWidthSelection, true);
                        es.cursor = rightEdit->textCursor();
                        es.cursor.movePosition(QTextCursor::Start);
                        es.cursor.movePosition(QTextCursor::Down, QTextCursor::MoveAnchor, i);
                        es.cursor.movePosition(QTextCursor::EndOfLine, QTextCursor::KeepAnchor);
                        rightSel.append(es);
                    }
                }
            }
            leftEdit->setExtraSelections(leftSel);
            rightEdit->setExtraSelections(rightSel);
        }

        layout->addWidget(leftEdit, 1);
        layout->addWidget(rightEdit, 1);
        dlg.exec();
    });
    connect(m_history, &HistoryPanel::exportRequested, this, [this]() {
        QString dir = QFileDialog::getExistingDirectory(this,
            "选择导出目录");
        if (dir.isEmpty()) return;
        QDir exportDir(dir + "/" + m_problem.id);
        exportDir.mkpath(".");

        auto subs = SubmissionRepository::byProblem(m_problem.id);
        int idx = 1;
        for (const auto& s : subs) {
            QString kind = s.kind == "manual" ? "snapshot" : s.kind;
            QString fileName = QString("v%1_%2.cpp").arg(idx, 2, 10, QChar('0')).arg(kind);
            QFile f(exportDir.filePath(fileName));
            if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
                f.write(s.code.toUtf8());
                f.close();
            }
            idx++;
        }
        QMessageBox::information(this, "导出",
            QString("已导出 %2%3").arg(idx - 1).arg(" 个版本"));
    });
    v->addWidget(m_history);

    return panel;
}

bool ProblemView::loadProblem(const QString& problemId) {
    m_problem = ProblemRepository::instance().problem(problemId);
    if (!m_problem.isValid()) return false;

    m_hintsUnlocked = 0;
    m_referenceViewed = false;
    m_sessionSeconds = 0;
    m_sessionTimer->start();
    renderProblem();
    return true;
}

void ProblemView::loadSubmissionCode(int submissionId) {
    Submission sub = SubmissionRepository::byId(submissionId);
    if (sub.id != -1) {
        m_editor->setCode(sub.code);
    }
}

void ProblemView::renderProblem() {
    QString diffColor = m_problem.difficulty == "easy" ? "#3B6D11" :
                        m_problem.difficulty == "medium" ? "#C27A1A" : "#A32D2D";
    QString diffText = m_problem.difficulty == "easy" ? "入门" :
                       m_problem.difficulty == "medium" ? "中等" :
                                                          "高级";

    m_breadcrumb->setText(QString("<b>%1</b> %2 <b style=\"color:#1F1E1B;\">%3</b>   "
                                  "<span style=\"color:%4;\">[%5]</span>")
                          .arg(m_problem.topic,
                               "‹",
                               m_problem.title, diffColor, diffText));

    m_description->setMarkdown(m_problem.descriptionMd);

    if (!m_problem.manualAnchor.isEmpty()) {
        m_knowledgeCard->show();
        m_knowledgeLabel->setText(QString("💡 关联知识点: %1")
                                  .arg(m_problem.manualAnchor));
    } else {
        m_knowledgeCard->hide();
    }

    if (!m_problem.hints.isEmpty()) {
        m_hintsToggleBtn->show();
        m_hintsPanel->show();
        m_hintsExpanded = false;
        m_hintsLabel->setVisible(false);
        m_unlockHintBtn->setVisible(false);
        updateHintsDisplay();
    } else {
        m_hintsToggleBtn->hide();
        m_hintsPanel->hide();
    }

    QLayoutItem* child;
    while ((child = m_ioExamplePanel->layout()->takeAt(0)) != nullptr) {
        if (child->widget()) child->widget()->deleteLater();
        delete child;
    }
    if (!m_problem.testCases.isEmpty()) {
        auto* ioLayout = m_ioExamplePanel->layout();
        auto* inLabel = new QLabel("输入示例");
        inLabel->setStyleSheet("font-size: 12px; color: #6E6D68; font-weight: 500;");
        ioLayout->addWidget(inLabel);
        auto* inText = new QLabel(m_problem.testCases.first().stdinData);
        inText->setStyleSheet("background: #F5F5F5; border: 0.5px solid #DDD; border-radius: 4px; "
                              "padding: 6px 8px; font-family: Consolas, monospace; font-size: 12px;");
        inText->setWordWrap(true);
        inText->setTextInteractionFlags(Qt::TextSelectableByMouse);
        ioLayout->addWidget(inText);

        auto* outLabel = new QLabel("预期输出");
        outLabel->setStyleSheet("font-size: 12px; color: #6E6D68; font-weight: 500;");
        ioLayout->addWidget(outLabel);
        auto* outText = new QLabel(m_problem.testCases.first().expectedStdout);
        outText->setStyleSheet("background: #F5F5F5; border: 0.5px solid #DDD; border-radius: 4px; "
                               "padding: 6px 8px; font-family: Consolas, monospace; font-size: 12px;");
        outText->setWordWrap(true);
        outText->setTextInteractionFlags(Qt::TextSelectableByMouse);
        ioLayout->addWidget(outText);
    }

    auto& cfg = AppConfig::instance();
    m_editorStatus->setText(QString("main.cpp    %1    C++%2")
                            .arg(cfg.compilerPath(), cfg.cppStandard()));

    auto history = SubmissionRepository::byProblem(m_problem.id);
    if (!history.isEmpty()) {
        m_editor->setCode(history.first().code);
    } else {
        m_editor->setCode(m_problem.starterCode);
    }

    m_outputText->clear();
    m_compileText->clear();
    m_testText->clear();
    m_stdinInput->clear();
    m_history->setProblemId(m_problem.id);
}

void ProblemView::updateHintsDisplay() {
    if (m_problem.hints.isEmpty()) {
        m_hintsToggleBtn->hide();
        m_hintsPanel->hide();
        return;
    }

    m_hintsToggleBtn->show();
    m_hintsPanel->show();

    if (m_hintsExpanded) {
        m_hintsToggleBtn->setText(QString("⌄ 提示 · 已展开 %2/%3").arg(m_hintsUnlocked).arg(m_problem.hints.size()));
    } else {
        m_hintsToggleBtn->setText(QString("⌃ 提示 %2/%3").arg(m_hintsUnlocked).arg(m_problem.hints.size()));
    }

    QString text;
    for (int i = 0; i < m_problem.hints.size(); ++i) {
        if (i < m_hintsUnlocked) {
            text += QString("%1. %2\n").arg(i + 1).arg(m_problem.hints[i]);
        } else {
            text += QString("%1. %2\n").arg(i + 1).arg("🔒 点击解锁");
        }
    }
    m_hintsLabel->setText(text.trimmed());

    if (m_hintsUnlocked < m_problem.hints.size()) {
        m_unlockHintBtn->setText(QString("%1 %2%3 (%4 -10%5)")
                                 .arg("点击解锁第")
                                 .arg(m_hintsUnlocked + 1)
                                 .arg("条提示")
                                 .arg("扣")
                                 .arg("分"));
        m_unlockHintBtn->show();
    } else {
        m_unlockHintBtn->hide();
    }
}

void ProblemView::onUnlockHint() {
    if (m_hintsUnlocked >= m_problem.hints.size()) return;
    auto result = QMessageBox::question(this,
        "解锁提示",
        QString("%1%2%3")
            .arg("解锁提示会让本题最终得分扣 10 分，确定要解锁第 ")
            .arg(m_hintsUnlocked + 1)
            .arg("条提示吗？"));
    if (result == QMessageBox::Yes) {
        m_hintsUnlocked++;
        updateHintsDisplay();
    }
}

void ProblemView::onReferenceClicked() {
    if (!m_referenceViewed) {
        auto result = QMessageBox::question(this,
            "查看参考代码",
            "看了参考会让本题成绩归零，确定吗？");
        if (result != QMessageBox::Yes) return;
        m_referenceViewed = true;
    }
    onCompareReferenceClicked();
}

void ProblemView::onNoteClicked() {
    QDialog dlg(this);
    dlg.setWindowTitle(QString("%1 - 我的笔记").arg(m_problem.title));
    dlg.resize(500, 400);

    auto* layout = new QVBoxLayout(&dlg);

    auto* noteEdit = new QPlainTextEdit;
    noteEdit->setStyleSheet("QPlainTextEdit { font-size: 13px; padding: 8px; }");

    QString existingNote = ProblemRepository::loadNote(m_problem.id);
    if (!existingNote.isEmpty())
        noteEdit->setPlainText(existingNote);

    layout->addWidget(noteEdit);

    auto* btnRow = new QHBoxLayout;
    auto* saveBtn = new QPushButton("保存");
    saveBtn->setStyleSheet("QPushButton { background: #EAF3DE; color: #3B6D11; padding: 6px 20px; "
                           "border: 0.5px solid #639922; border-radius: 6px; }");
    connect(saveBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    auto* cancelBtn = new QPushButton("取消");
    cancelBtn->setStyleSheet("QPushButton { padding: 6px 20px; }");
    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
    btnRow->addStretch();
    btnRow->addWidget(saveBtn);
    btnRow->addWidget(cancelBtn);
    layout->addLayout(btnRow);

    if (dlg.exec() == QDialog::Accepted) {
        ProblemRepository::saveNote(m_problem.id, noteEdit->toPlainText());
        showAutosaveHint();
    }
}

void ProblemView::onSaveSnapshot() {
    bool ok;
    QString note = QInputDialog::getText(this,
        "保存快照",
        "备注（可选）：",
        QLineEdit::Normal, QString(), &ok);
    if (!ok) return;

    Submission s;
    s.problemId = m_problem.id;
    s.code      = m_editor->code();
    s.kind      = "manual";
    s.note      = note;
    SubmissionRepository::save(s);
    m_history->refresh();
    showAutosaveHint();
}

void ProblemView::onTimerTick() {
    m_sessionSeconds++;
    int m = m_sessionSeconds / 60;
    int s = m_sessionSeconds % 60;
    m_timerLabel->setText(QString("⏱ %1:%2")
                          .arg(m, 2, 10, QChar('0'))
                          .arg(s, 2, 10, QChar('0')));
}

void ProblemView::showAutosaveHint() {
    m_dirtyIndicator->setText("已保存");
    QTimer::singleShot(1500, this, [this]() {
        if (!m_editor->isDirty())
            m_dirtyIndicator->setText(QString());
    });
}

void ProblemView::setBusy(bool busy) {
    m_busy = busy;
    m_submitBtn->setEnabled(!busy);
    m_compareBtn->setEnabled(!busy);
    if (busy) {
        m_runBtn->setText("■ 停止");
        m_runBtn->setStyleSheet("QPushButton { background: #FDE8E8; color: #A32D2D; padding: 6px 14px; "
                                "border: 0.5px solid #D44; border-radius: 6px; }"
                                "QPushButton:hover { background: #F5D0D0; }");
    } else {
        m_runBtn->setText("▶ 运行");
        m_runBtn->setStyleSheet("QPushButton { background: #EAF3DE; color: #3B6D11; padding: 6px 14px; "
                                "border: 0.5px solid #639922; border-radius: 6px; }"
                                "QPushButton:hover { background: #DCE9CC; }");
    }
}

void ProblemView::appendOutput(const QString& text, const QString& color) {
    if (color.isEmpty()) {
        m_outputText->appendPlainText(text);
    } else {
        m_outputText->appendHtml(QString("<span style=\"color:%1;\">%2</span>")
                                 .arg(color, text.toHtmlEscaped()));
    }
}

void ProblemView::onRunClicked() {
    if (m_problem.id.isEmpty() || m_submitting) return;
    checkCodeStyle();
    if (m_busy) {
        m_runner->stop();
        setBusy(false);
        m_outputText->appendPlainText("[stopped]");
        return;
    }
    m_outputText->clear();
    m_compileText->clear();
    setBusy(true);
    QString stdinData = m_stdinInput->toPlainText();
    m_runner->run(m_editor->code(), stdinData);
}

void ProblemView::onSubmitClicked() {
    if (m_problem.id.isEmpty() || m_submitting) return;
    checkCodeStyle();

    m_submitting = true;
    m_testText->clear();
    m_outputTabs->setCurrentWidget(m_testText);
    setBusy(true);

    const auto& testCases = m_problem.testCases;
    if (testCases.isEmpty()) {
        m_testText->appendPlainText("No test cases");
        setBusy(false);
        m_submitting = false;
        return;
    }

    auto passed = std::make_shared<int>(0);
    int total = testCases.size();
    auto caseIndex = std::make_shared<int>(0);

    auto* runner = new CompilerRunner(this);

    auto runNextCase = std::make_shared<std::function<void()>>();
    *runNextCase = [this, testCases, passed, total, caseIndex, runner, runNextCase]() mutable {
        if (*caseIndex >= testCases.size()) {
            int score = (*passed * 100) / total;
            score -= m_hintsUnlocked * 10;
            if (m_referenceViewed) score = 0;
            if (score < 0) score = 0;

            m_testText->appendHtml(QString("<br><b style=\"font-size:14px;\">%1 / %2 %3 %4</b>")
                                   .arg(*passed).arg(total)
                                   .arg("通过")
                                   .arg(score));

            Submission s;
            s.problemId  = m_problem.id;
            s.code       = m_editor->code();
            s.kind       = "submit";
            s.runStatus  = (*passed == total) ? "pass" : "fail";
            s.testPassed = *passed;
            s.testTotal  = total;
            s.score      = score;
            SubmissionRepository::save(s);

            setBusy(false);
            ProblemRepository::upsertReview(m_problem.id, total - *passed);
            m_history->refresh();
            m_submitting = false;
            runner->deleteLater();
            return;
        }

        const auto& tc = testCases[*caseIndex];
        m_testText->appendHtml(QString("<b>%1 %2/%3</b>")
                               .arg("用例")
                               .arg(*caseIndex + 1).arg(total));

        auto connCtx = std::make_shared<QMetaObject::Connection>();
        *connCtx = connect(runner, &CompilerRunner::runFinished, this,
                [this, runner, tc, passed, caseIndex, runNextCase, connCtx]
                (int exitCode, const QString& stdoutData, const QString& stderrData) mutable {
            disconnect(*connCtx);
            Q_UNUSED(stderrData)
            bool ok = (exitCode == 0 && stdoutData.trimmed() == tc.expectedStdout.trimmed());
            if (ok) (*passed)++;

            QString status = ok ? QString("<span style=\"color:#3B6D11;\">%1 %2</span>").arg("✓", "通过") :
                                 QString("<span style=\"color:#A32D2D;\">%1 %2</span>").arg("✗", "未通过");
            m_testText->appendHtml(status);

            if (!ok) {
                m_testText->appendPlainText("  stdin:  " + tc.stdinData.trimmed());
                m_testText->appendPlainText("  expect: " + tc.expectedStdout.trimmed());
                m_testText->appendPlainText("  actual: " + stdoutData.trimmed());
            }

            (*caseIndex)++;
            (*runNextCase)();
        });

        auto compileCtx = std::make_shared<QMetaObject::Connection>();
        *compileCtx = connect(runner, &CompilerRunner::compileFinished, this,
                [this, runner, total, compileCtx, runNextCase]
                (bool success, const QString& errorOutput) mutable {
            disconnect(*compileCtx);
            if (!success) {
                disconnect(runner, &CompilerRunner::runFinished, this, nullptr);
                disconnect(runner, &CompilerRunner::runTimedOut, this, nullptr);

                m_testText->appendHtml(QString("<span style=\"color:#A32D2D;\">%1 %2</span>").arg("✗", "编译失败"));
                m_testText->appendPlainText(errorOutput.left(500));

                Submission s;
                s.problemId = m_problem.id;
                s.code      = m_editor->code();
                s.kind      = "submit";
                s.runStatus = "compile_error";
                s.testTotal = total;
                s.score     = 0;
                SubmissionRepository::save(s);

                setBusy(false);
                m_submitting = false;
                m_history->refresh();
                runner->deleteLater();
            }
        });

        auto timeoutCtx = std::make_shared<QMetaObject::Connection>();
        *timeoutCtx = connect(runner, &CompilerRunner::runTimedOut, this,
                [this, runner, caseIndex, runNextCase, timeoutCtx]() mutable {
            disconnect(*timeoutCtx);
            m_testText->appendHtml(QString("<span style=\"color:#A32D2D;\">%1 %2</span>").arg("✗", "运行超时"));
            (*caseIndex)++;
            (*runNextCase)();
        });

        runner->run(m_editor->code(), tc.stdinData);
    };

    (*runNextCase)();
}

void ProblemView::onCompareReferenceClicked() {
    if (m_problem.id.isEmpty()) return;

    QDialog dlg(this);
    dlg.setWindowTitle("对比参考代码");
    dlg.resize(900, 500);

    auto* layout = new QHBoxLayout(&dlg);

    auto* leftEdit = new QPlainTextEdit;
    leftEdit->setReadOnly(true);
    leftEdit->setPlainText(m_editor->code());
    leftEdit->setStyleSheet("QPlainTextEdit { font-family: Consolas, monospace; font-size: 12px; }");

    auto* rightEdit = new QPlainTextEdit;
    rightEdit->setReadOnly(true);
    rightEdit->setPlainText(m_problem.referenceCode);
    rightEdit->setStyleSheet("QPlainTextEdit { font-family: Consolas, monospace; font-size: 12px; }");

    {
        QString code = m_editor->code();
        QStringList leftLines = code.split('\n');
        QStringList rightLines = m_problem.referenceCode.split('\n');
        QList<QTextEdit::ExtraSelection> leftSel, rightSel;
        int maxLines = qMax(leftLines.size(), rightLines.size());
        for (int i = 0; i < maxLines; ++i) {
            QString ll = i < leftLines.size() ? leftLines[i] : QString();
            QString rl = i < rightLines.size() ? rightLines[i] : QString();
            if (ll != rl) {
                if (i < leftLines.size()) {
                    QTextEdit::ExtraSelection es;
                    es.format.setBackground(QColor("#FFEBEE"));
                    es.format.setProperty(QTextFormat::FullWidthSelection, true);
                    es.cursor = leftEdit->textCursor();
                    es.cursor.movePosition(QTextCursor::Start);
                    es.cursor.movePosition(QTextCursor::Down, QTextCursor::MoveAnchor, i);
                    es.cursor.movePosition(QTextCursor::EndOfLine, QTextCursor::KeepAnchor);
                    leftSel.append(es);
                }
                if (i < rightLines.size()) {
                    QTextEdit::ExtraSelection es;
                    es.format.setBackground(QColor("#E8F5E9"));
                    es.format.setProperty(QTextFormat::FullWidthSelection, true);
                    es.cursor = rightEdit->textCursor();
                    es.cursor.movePosition(QTextCursor::Start);
                    es.cursor.movePosition(QTextCursor::Down, QTextCursor::MoveAnchor, i);
                    es.cursor.movePosition(QTextCursor::EndOfLine, QTextCursor::KeepAnchor);
                    rightSel.append(es);
                }
            }
        }
        leftEdit->setExtraSelections(leftSel);
        rightEdit->setExtraSelections(rightSel);
    }

    auto* leftLabel = new QLabel("你的代码");
    leftLabel->setAlignment(Qt::AlignCenter);
    leftLabel->setStyleSheet("font-weight: 500; font-size: 12px; color: #6E6D68;");
    auto* rightLabel = new QLabel("参考代码");
    rightLabel->setAlignment(Qt::AlignCenter);
    rightLabel->setStyleSheet("font-weight: 500; font-size: 12px; color: #6E6D68;");

    auto* leftCol = new QVBoxLayout;
    leftCol->addWidget(leftLabel);
    leftCol->addWidget(leftEdit, 1);
    auto* rightCol = new QVBoxLayout;
    rightCol->addWidget(rightLabel);
    rightCol->addWidget(rightEdit, 1);

    layout->addLayout(leftCol, 1);
    layout->addLayout(rightCol, 1);

    dlg.exec();
}

void ProblemView::onAutosave(const QString& code) {
    if (m_problem.id.isEmpty()) return;

    Submission s;
    s.problemId = m_problem.id;
    s.code      = code;
    s.kind      = "autosave";
    SubmissionRepository::save(s);
    showAutosaveHint();
}

void ProblemView::onCompileStarted() {
    m_compileText->appendPlainText("[compiling] ...");
}

void ProblemView::onCompileFinished(bool success, const QString& errorOutput) {
    if (success) {
        m_compileText->appendPlainText("[compile success]");
        m_editor->clearErrorLines();
        m_runStatusLabel->setText("✓ 编译成功");
        m_runStatusLabel->setStyleSheet("font-size: 11px; color: #3B6D11; padding: 2px 4px;");
    } else {
        m_compileText->appendPlainText("[compile failed]\n" + errorOutput);
        setBusy(false);

        QSet<int> errorLines;
        QRegularExpression re(":([0-9]+):[0-9]+: error:");
        auto it = re.globalMatch(errorOutput);
        while (it.hasNext()) {
            auto match = it.next();
            errorLines.insert(match.captured(1).toInt());
        }
        m_editor->setErrorLines(errorLines);

        QString translation = ErrorTranslator::translateAll(errorOutput);
        if (!translation.isEmpty()) {
            m_compileText->appendPlainText(translation);
        }

        m_outputTabs->setCurrentWidget(m_compileText);

        m_runStatusLabel->setText("✗ 编译失败");
        m_runStatusLabel->setStyleSheet("font-size: 11px; color: #A32D2D; padding: 2px 4px;");

        Submission s;
        s.problemId = m_problem.id;
        s.code      = m_editor->code();
        s.kind      = "run";
        s.runStatus = "compile_error";
        s.note      = errorOutput.left(200);
        SubmissionRepository::save(s);
        m_history->refresh();
    }
}

void ProblemView::onRunStarted() {
    appendOutput("[running]", "#6E6D68");
}

void ProblemView::onRunFinished(int exitCode, const QString& stdoutData, const QString& stderrData) {
    if (!stdoutData.isEmpty()) appendOutput(stdoutData);
    if (!stderrData.isEmpty()) appendOutput(stderrData, "#A32D2D");

    appendOutput(QString("[exit code=%1]").arg(exitCode), "#6E6D68");
    setBusy(false);

    if (exitCode == 0) {
        m_runStatusLabel->setText("✓ 运行成功");
        m_runStatusLabel->setStyleSheet("font-size: 11px; color: #3B6D11; padding: 2px 4px;");
    } else {
        m_runStatusLabel->setText(QString("✗ 运行失败 (exit %1)").arg(exitCode));
        m_runStatusLabel->setStyleSheet("font-size: 11px; color: #A32D2D; padding: 2px 4px;");
    }

    Submission s;
    s.problemId = m_problem.id;
    s.code      = m_editor->code();
    s.kind      = "run";
    s.runStatus = (exitCode == 0) ? "pass" : "fail";
    SubmissionRepository::save(s);
    m_history->refresh();
}

void ProblemView::onRunTimedOut() {
    appendOutput("[timeout]", "#A32D2D");
    setBusy(false);
}

void ProblemView::checkCodeStyle() {
    QString code = m_editor->code();
    auto issues = StyleChecker::check(code);

    if (issues.isEmpty()) return;

    m_outputTabs->setCurrentWidget(m_outputText);

    appendOutput(QString("📏 %1%2%3").arg("代码风格检查：发现 ").arg(issues.size()).arg(" 个建议"), "#6E6D68");
    appendOutput("");

    for (const auto& issue : issues) {
        QString severity = issue.severity == StyleIssue::Error ? "❌" :
                           issue.severity == StyleIssue::Warning ? "⚠️" : "💡";
        QString color = issue.severity == StyleIssue::Error ? "#A32D2D" :
                        issue.severity == StyleIssue::Warning ? "#C27A1A" : "#1A6FC2";
        appendOutput(QString("  L%1  %2 %3").arg(issue.line, 4).arg(severity, issue.message), color);
    }

    appendOutput("");
    appendOutput("提示：以上为代码风格建议，不影响编译和判分。", "#9E9E9E");
}
