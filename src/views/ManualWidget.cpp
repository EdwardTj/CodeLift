#include "ManualWidget.h"
#include "core/ProblemRepository.h"

#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QDir>
#include <QFile>
#include <QCoreApplication>

ManualWidget::ManualWidget(QWidget* parent) : QWidget(parent) {
    m_manualDir = QCoreApplication::applicationDirPath() + "/data/manual";
    setupUi();
    loadManualStructure();
}

void ManualWidget::setupUi() {
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto* leftPanel = new QWidget;
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(8, 8, 4, 8);

    m_search = new QLineEdit;
    m_search->setPlaceholderText("搜索手册...");
    m_search->setStyleSheet("QLineEdit { padding: 6px 10px; border: 0.5px solid rgba(0,0,0,0.12); "
                            "border-radius: 6px; font-size: 13px; }");
    connect(m_search, &QLineEdit::textChanged, this, &ManualWidget::onSearchChanged);
    leftLayout->addWidget(m_search);

    m_tree = new QTreeWidget;
    m_tree->setHeaderHidden(true);
    m_tree->setStyleSheet("QTreeWidget { border: none; font-size: 13px; }"
                          "QTreeWidget::item { padding: 4px 2px; }"
                          "QTreeWidget::item:selected { background: #E8F0FE; color: #185FA5; }");
    connect(m_tree, &QTreeWidget::itemClicked, this, &ManualWidget::onTreeItemClicked);
    leftLayout->addWidget(m_tree, 1);

    m_content = new QTextBrowser;
    m_content->setOpenExternalLinks(false);
    connect(m_content, &QTextBrowser::anchorClicked, this, [this](const QUrl& url) {
        if (url.scheme() == "problem")
            emit problemAnchorRequested(url.path());
    });
    m_content->setStyleSheet(R"CSS(
        QTextBrowser {
            background: white;
            border: none;
            padding: 16px 20px;
            font-size: 14px;
            line-height: 1.7;
        }
    )CSS");

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(leftPanel);
    splitter->addWidget(m_content);
    splitter->setSizes({240, 700});
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    root->addWidget(splitter);
}

void ManualWidget::loadManualStructure() {
    m_tree->clear();

    QDir dir(m_manualDir);
    if (!dir.exists()) {
        dir.mkpath(".");
        QFile welcome(m_manualDir + "/welcome.md");
        if (welcome.open(QIODevice::WriteOnly | QIODevice::Text)) {
            welcome.write("# C++ 学习手册\n\n欢迎使用 CodeLift 内嵌手册。\n\n");
            welcome.close();
        }
    }

    QStringList chapters = {
        "第1章 程序与编译基础",
        "第2章 基本类型与变量",
        "第3章 语句与控制流",
        "第4章 函数",
        "第5章 指针与引用",
        "第6章 内存管理与RAII",
        "第7章 类与对象",
        "第8章 继承与多态",
        "第9章 模板与泛型编程",
        "第10章 STL容器",
        "第11章 STL算法与范围",
        "第12章 现代C++特性",
        "第13章 异常与错误处理",
        "第14章 并发基础"
    };

    for (int i = 0; i < chapters.size(); ++i) {
        auto* chapterItem = new QTreeWidgetItem(m_tree, QStringList(chapters[i]));
        chapterItem->setExpanded(i < 2);
        chapterItem->setData(0, Qt::UserRole, QString("ch%1").arg(i + 1, 2, 10, QChar('0')));

        QString fileName = QString("ch%1.md").arg(i + 1, 2, 10, QChar('0'));
        QString filePath = m_manualDir + "/" + fileName;
        if (!QFile::exists(filePath)) {
            QFile f(filePath);
            if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
                f.write(QString("# %1\n\nTODO: 待编写\n").arg(chapters[i]).toUtf8());
                f.close();
            }
        }
    }
}

void ManualWidget::navigateToAnchor(const QString& anchor) {
    QString chapter = anchor.section('#', 0, 0);
    QString section = anchor.section('#', 1);

    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto* item = m_tree->topLevelItem(i);
        if (item->data(0, Qt::UserRole).toString() == chapter) {
            m_tree->setCurrentItem(item);
            m_tree->scrollToItem(item);
            onTreeItemClicked(item, 0);
            break;
        }
    }

    if (!section.isEmpty()) {
        m_content->scrollToAnchor(section);
    }
}

void ManualWidget::onSearchChanged(const QString& text) {
    searchManual(text.trimmed());
}

void ManualWidget::onTreeItemClicked(QTreeWidgetItem* item, int) {
    QString chapterId = item->data(0, Qt::UserRole).toString();
    if (chapterId.isEmpty()) return;

    QString filePath = m_manualDir + "/" + chapterId + ".md";
    QFile file(filePath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString md = QString::fromUtf8(file.readAll());
        file.close();

        auto problems = ProblemRepository::instance().problemsByManualAnchor(chapterId);
        if (!problems.isEmpty()) {
            md += QString("\n\n---\n\n**") + "关联题目" + "**\n";
            for (const auto& p : problems)
                md += QString("- [%1](problem:%2)\n").arg(p.second, p.first);
        }

        m_content->setMarkdown(md);
    } else {
        m_content->setMarkdown(QString("# %1\n\n%2").arg(item->text(0), "内容待编写"));
    }
}

void ManualWidget::searchManual(const QString& query) {
    if (query.isEmpty()) return;

    int firstMatch = -1;
    QList<QPair<int, QString>> matches;

    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto* item = m_tree->topLevelItem(i);
        bool titleMatch = item->text(0).contains(query, Qt::CaseInsensitive);

        if (titleMatch && firstMatch < 0)
            firstMatch = i;

        QString chapterId = item->data(0, Qt::UserRole).toString();
        if (chapterId.isEmpty()) continue;

        QString filePath = m_manualDir + "/" + chapterId + ".md";
        QFile file(filePath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString content = QString::fromUtf8(file.readAll());
            file.close();
            if (content.contains(query, Qt::CaseInsensitive)) {
                matches.append({i, content});
                if (firstMatch < 0)
                    firstMatch = i;
            }
        }
    }

    if (firstMatch >= 0) {
        auto* item = m_tree->topLevelItem(firstMatch);
        m_tree->setCurrentItem(item);
        m_tree->scrollToItem(item);
        onTreeItemClicked(item, 0);

        if (matches.size() > 1) {
            QStringList resultList;
            for (const auto& m : matches)
                resultList << m_tree->topLevelItem(m.first)->text(0);
            m_content->append(QString("\n\n---\n**%1 (%2):**\n%3")
                .arg("匹配章节")
                .arg(matches.size())
                .arg(resultList.join("\n")));
        }
    } else {
        m_content->setMarkdown(QString("# %1\n\n%2 **%3**").arg(
            "搜索结果",
            "未找到匹配",
            query.toHtmlEscaped()));
    }
}
