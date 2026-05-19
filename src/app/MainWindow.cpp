#include "MainWindow.h"
#include "stats/SessionTracker.h"

#include <QStackedWidget>
#include <QMenuBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QApplication>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTabWidget>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDate>
#include "views/DashboardWidget.h"
#include "views/ProblemView.h"
#include "views/ManualWidget.h"
#include "views/CodeNotebook.h"
#include "views/MemoryVisualizer.h"
#include "views/CppTimelineWidget.h"
#include "views/TrendChartWidget.h"
#include "core/AppConfig.h"
#include "core/ThemeManager.h"
#include "stats/StatsService.h"
#include "stats/ReportGenerator.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("CodeLift - C++ 学习器");
    resize(1280, 800);
    setMinimumSize(1024, 640);

    setupUi();
    setupMenu();

    showDashboard();
}

void MainWindow::setSessionTracker(SessionTracker* tracker) {
    m_sessionTracker = tracker;
}

void MainWindow::setupUi() {
    m_stack = new QStackedWidget(this);

    m_dashboard   = new DashboardWidget(this);
    m_problemView = new ProblemView(this);
    m_manualWidget = new ManualWidget(this);
    m_notebook     = new CodeNotebook(this);
    m_memoryViz    = new MemoryVisualizer(this);
    m_timeline     = new CppTimelineWidget(this);

    m_stack->addWidget(m_dashboard);
    m_stack->addWidget(m_problemView);
    m_stack->addWidget(m_manualWidget);
    m_stack->addWidget(m_notebook);
    m_stack->addWidget(m_memoryViz);
    m_stack->addWidget(m_timeline);

    setCentralWidget(m_stack);

    connect(m_dashboard, &DashboardWidget::problemSelected,
            this, &MainWindow::showProblem);
    connect(m_dashboard, &DashboardWidget::manualRequested,
            this, &MainWindow::showManual);
    connect(m_dashboard, &DashboardWidget::settingsRequested,
            this, &MainWindow::showSettings);
    connect(m_dashboard, &DashboardWidget::notebookRequested,
            this, &MainWindow::showNotebook);
    connect(m_dashboard, &DashboardWidget::memoryVizRequested,
            this, &MainWindow::showMemoryViz);
    connect(m_dashboard, &DashboardWidget::reportExportRequested,
            this, &MainWindow::exportWeeklyReport);
    connect(m_dashboard, &DashboardWidget::cppTimelineRequested,
            this, &MainWindow::showCppTimeline);

    connect(m_problemView, &ProblemView::backRequested,
            this, &MainWindow::showDashboard);
    connect(m_problemView, &ProblemView::manualAnchorRequested,
            this, &MainWindow::showManualAnchor);

    connect(m_notebook, &CodeNotebook::backRequested,
            this, &MainWindow::showDashboard);
    connect(m_notebook, &CodeNotebook::problemRequested,
            this, &MainWindow::showNotebookProblem);
    connect(m_manualWidget, &ManualWidget::problemAnchorRequested,
            this, &MainWindow::showProblem);
    connect(m_memoryViz, &MemoryVisualizer::backRequested,
            this, &MainWindow::showDashboard);
    connect(m_timeline, &CppTimelineWidget::backRequested,
            this, &MainWindow::showDashboard);
    connect(m_timeline, &CppTimelineWidget::featureClicked,
            this, &MainWindow::showManualAnchor);

    statusBar()->showMessage("就绪");

    connect(&ThemeManager::instance(), &ThemeManager::themeChanged,
            this, [this](ThemeManager::Theme) {
        ThemeManager::instance().applyToApplication(qApp);
    });
}

void MainWindow::setupMenu() {
    auto* fileMenu = menuBar()->addMenu("文件(&F)");
    fileMenu->addAction("仪表盘", QKeySequence("Ctrl+H"), this, &MainWindow::showDashboard);
    fileMenu->addSeparator();
    fileMenu->addAction("退出", QKeySequence("Ctrl+Q"), QApplication::instance(), &QApplication::quit);

    auto* viewMenu = menuBar()->addMenu("视图(&V)");
    viewMenu->addAction("手册", QKeySequence("Ctrl+M"), this, &MainWindow::showManual);
    viewMenu->addAction("代码本", QKeySequence("Ctrl+B"), this, &MainWindow::showNotebook);
    viewMenu->addAction("内存可视化", QKeySequence("Ctrl+V"), this, &MainWindow::showMemoryViz);
    viewMenu->addAction("导出周报", QKeySequence("Ctrl+E"), this, &MainWindow::exportWeeklyReport);
    viewMenu->addAction("C++ 时间线", QKeySequence("Ctrl+T"), this, &MainWindow::showCppTimeline);

    auto* helpMenu = menuBar()->addMenu("帮助(&H)");
    helpMenu->addAction("设置", this, &MainWindow::showSettings);
    helpMenu->addSeparator();
    helpMenu->addAction("关于", this, &MainWindow::showAboutDialog);
}

void MainWindow::showDashboard() {
    if (m_sessionTracker) m_sessionTracker->setActiveProblem(QString());
    m_dashboard->refreshAll();
    m_stack->setCurrentWidget(m_dashboard);
    setWindowTitle("CodeLift - C++ 学习器");
    statusBar()->showMessage("仪表盘");
}

void MainWindow::showProblem(const QString& problemId) {
    if (!m_problemView->loadProblem(problemId)) {
        QMessageBox::warning(this, "提示",
            QString("%1%2").arg("找不到题目：", problemId));
        return;
    }
    if (m_sessionTracker) m_sessionTracker->setActiveProblem(problemId);
    m_stack->setCurrentWidget(m_problemView);
    setWindowTitle("CodeLift - 答题");
    statusBar()->showMessage(problemId);
}

void MainWindow::showManual() {
    m_stack->setCurrentWidget(m_manualWidget);
    setWindowTitle("CodeLift - 手册");
    statusBar()->showMessage("学习手册");
}

void MainWindow::showManualAnchor(const QString& anchor) {
    m_manualWidget->navigateToAnchor(anchor);
    m_stack->setCurrentWidget(m_manualWidget);
    setWindowTitle("CodeLift - 手册");
    statusBar()->showMessage(anchor);
}

void MainWindow::showNotebook() {
    m_notebook->refresh();
    m_stack->setCurrentWidget(m_notebook);
    setWindowTitle("CodeLift - 我的代码本");
    statusBar()->showMessage("我的代码本");
}

void MainWindow::showMemoryViz() {
    m_stack->setCurrentWidget(m_memoryViz);
    setWindowTitle("CodeLift - 内存可视化");
    statusBar()->showMessage("内存可视化");
}

void MainWindow::showCppTimeline() {
    m_stack->setCurrentWidget(m_timeline);
    setWindowTitle("CodeLift - C++ 特性时间线");
    statusBar()->showMessage("C++ 特性时间线");
}

void MainWindow::exportWeeklyReport() {
    QString report = ReportGenerator::generateWeeklyReport();

    QString defaultName = QString("CodeLift_Weekly_%1.md")
                              .arg(QDate::currentDate().toString("yyyy-MM-dd"));
    QString filePath = QFileDialog::getSaveFileName(this,
        "导出学习周报",
        defaultName,
        "Markdown (*.md)");

    if (filePath.isEmpty()) return;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "导出失败",
            QString("%1%2").arg("无法写入文件：", file.errorString()));
        return;
    }

    QTextStream out(&file);
    out << report;
    file.close();

    statusBar()->showMessage(QString("%1 %2").arg("周报已导出:", filePath), 5000);
    QMessageBox::information(this, "导出成功",
        QString("%1\n%2").arg("学习周报已成功导出到：", filePath));
}

void MainWindow::showNotebookProblem(const QString& problemId, int submissionId) {
    if (!m_problemView->loadProblem(problemId)) {
        QMessageBox::warning(this, "提示",
            QString("%1%2").arg("找不到题目：", problemId));
        return;
    }
    if (m_sessionTracker) m_sessionTracker->setActiveProblem(problemId);
    if (submissionId > 0)
        m_problemView->loadSubmissionCode(submissionId);
    m_stack->setCurrentWidget(m_problemView);
    setWindowTitle("CodeLift - 答题");
    statusBar()->showMessage(problemId);
}

void MainWindow::showSettings() {
    QDialog dlg(this);
    dlg.setWindowTitle("设置");
    dlg.setMinimumWidth(520);
    dlg.setMinimumHeight(500);

    auto* tabs    = new QTabWidget(&dlg);
    auto* dbTab   = new QWidget;
    auto* compTab = new QWidget;
    auto* statTab = new QWidget;

    auto* dbForm   = new QFormLayout(dbTab);
    auto* compForm = new QFormLayout(compTab);

    auto& cfg = AppConfig::instance();

    auto* hostEdit = new QLineEdit(cfg.dbHost());
    auto* portSpin = new QSpinBox;
    portSpin->setRange(1, 65535);
    portSpin->setValue(cfg.dbPort());
    auto* nameEdit = new QLineEdit(cfg.dbName());
    auto* userEdit = new QLineEdit(cfg.dbUser());
    auto* passEdit = new QLineEdit(cfg.dbPassword());
    passEdit->setEchoMode(QLineEdit::Password);

    dbForm->addRow("数据库主机", hostEdit);
    dbForm->addRow("数据库端口", portSpin);
    dbForm->addRow("数据库名称", nameEdit);
    dbForm->addRow("用户名", userEdit);
    dbForm->addRow("密码", passEdit);

    auto* compilerEdit = new QLineEdit(cfg.compilerPath());
    auto* stdEdit      = new QLineEdit(cfg.cppStandard());
    auto* timeoutSpin  = new QSpinBox;
    timeoutSpin->setRange(1, 60);
    timeoutSpin->setValue(cfg.runTimeoutMs() / 1000);
    timeoutSpin->setSuffix(" 秒");
    auto* maxOutputSpin = new QSpinBox;
    maxOutputSpin->setRange(1, 512);
    maxOutputSpin->setValue(cfg.outputMaxBytes() / 1024);
    maxOutputSpin->setSuffix(" KB");

    compForm->addRow("编译器路径", compilerEdit);
    compForm->addRow("C++ 标准", stdEdit);
    compForm->addRow("编译超时", timeoutSpin);
    compForm->addRow("输出上限", maxOutputSpin);

    auto* statLayout = new QVBoxLayout(statTab);

    auto* rangeGroup   = new QHBoxLayout;
    auto* rangeLabel   = new QLabel("统计范围");
    auto* btn30        = new QPushButton("近 30 天");
    auto* btn90        = new QPushButton("近 90 天");
    btn30->setCheckable(true);
    btn90->setCheckable(true);
    btn30->setChecked(true);
    btn30->setStyleSheet("QPushButton:checked { background: #1A6FC2; color: white; border-radius: 4px; padding: 4px 12px; } QPushButton:!checked { background: #F0F0F0; border-radius: 4px; padding: 4px 12px; }");
    btn90->setStyleSheet(btn30->styleSheet());
    rangeGroup->addWidget(rangeLabel);
    rangeGroup->addWidget(btn30);
    rangeGroup->addWidget(btn90);
    rangeGroup->addStretch();

    auto* trendChart = new TrendChartWidget;
    trendChart->setMinimumHeight(220);

    auto* summaryLabel = new QLabel;
    summaryLabel->setWordWrap(true);
    summaryLabel->setStyleSheet("QLabel { color: #6E6D68; font-size: 13px; }");

    auto updateChart = [trendChart, summaryLabel](int days) {
        auto data = StatsService::instance().dailyMinutesInRange(
            QDate::currentDate().addDays(-days + 1), QDate::currentDate());
        trendChart->setDays(days);
        trendChart->setData(data);

        int totalMin = 0, activeDays = 0;
        for (int v : data.values()) {
            totalMin += v;
            if (v > 0) ++activeDays;
        }
        summaryLabel->setText(QString("累计 %1 分钟  |  活跃 %2 天  |  日均 %3 分钟")
                 .arg(totalMin).arg(activeDays)
                 .arg(activeDays > 0 ? totalMin / activeDays : 0));
    };

    connect(btn30, &QPushButton::clicked, this, [this, btn30, btn90, updateChart] {
        btn30->setChecked(true);
        btn90->setChecked(false);
        updateChart(30);
    });
    connect(btn90, &QPushButton::clicked, this, [this, btn30, btn90, updateChart] {
        btn90->setChecked(true);
        btn30->setChecked(false);
        updateChart(90);
    });

    statLayout->addLayout(rangeGroup);
    statLayout->addWidget(trendChart, 1);
    statLayout->addWidget(summaryLabel);

    tabs->addTab(dbTab, "数据库");
    tabs->addTab(compTab, "编译器");
    tabs->addTab(statTab, "统计");

    auto* appearTab  = new QWidget;
    auto* appearLayout = new QVBoxLayout(appearTab);
    auto* themeGroup  = new QHBoxLayout;
    auto* themeLabel  = new QLabel("主题");
    auto* btnLight    = new QPushButton("☀️ 亮色");
    auto* btnDark     = new QPushButton("🌙 暗色");
    btnLight->setCheckable(true);
    btnDark->setCheckable(true);

    auto& tm = ThemeManager::instance();
    btnLight->setChecked(tm.currentTheme() == ThemeManager::Light);
    btnDark->setChecked(tm.currentTheme() == ThemeManager::Dark);

    QString radioStyle = R"(QPushButton { padding: 12px 24px; border: 2px solid #E0E0E0; border-radius: 8px; font-size: 14px; background: white; }
                            QPushButton:checked { border-color: #1A6FC2; background: #EBF5FF; color: #185FA5; font-weight: bold; }
                            QPushButton:hover:!checked { background: #F8F8F8; })";
    btnLight->setStyleSheet(radioStyle);
    btnDark->setStyleSheet(radioStyle);
    btnLight->setMinimumWidth(120);
    btnDark->setMinimumWidth(120);

    connect(btnLight, &QPushButton::clicked, this, [btnLight, btnDark] {
        btnLight->setChecked(true);
        btnDark->setChecked(false);
    });
    connect(btnDark, &QPushButton::clicked, this, [btnLight, btnDark] {
        btnDark->setChecked(true);
        btnLight->setChecked(false);
    });

    themeGroup->addWidget(themeLabel);
    themeGroup->addWidget(btnLight);
    themeGroup->addWidget(btnDark);
    themeGroup->addStretch();
    appearLayout->addLayout(themeGroup);
    appearLayout->addStretch();
    tabs->addTab(appearTab, "外观");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    auto* mainLayout = new QVBoxLayout(&dlg);
    mainLayout->addWidget(tabs);
    mainLayout->addWidget(buttons);

    updateChart(30);

    if (dlg.exec() == QDialog::Accepted) {
        cfg.setDbHost(hostEdit->text());
        cfg.setDbPort(portSpin->value());
        cfg.setDbName(nameEdit->text());
        cfg.setDbUser(userEdit->text());
        cfg.setDbPassword(passEdit->text());
        cfg.setCompilerPath(compilerEdit->text());
        cfg.setCppStandard(stdEdit->text());
        cfg.setRunTimeoutMs(timeoutSpin->value() * 1000);
        cfg.setOutputMaxBytes(maxOutputSpin->value() * 1024);
        cfg.save();

        ThemeManager::Theme newTheme = btnDark->isChecked()
            ? ThemeManager::Dark : ThemeManager::Light;
        if (newTheme != tm.currentTheme()) {
            tm.setTheme(newTheme);
            QMessageBox::information(this, "主题",
                "主题已切换，部分效果即刻生效。");
        } else {
            QMessageBox::information(this, "设置",
                "设置已保存，部分配置需重启生效。");
        }
    }
}

void MainWindow::showAboutDialog() {
    QMessageBox::about(this, "关于 CodeLift",
        "<h3>CodeLift v1.4</h3>"
        "<p>一款面向 C++ 学习者的桌面练习器。</p>"
        "<p>Qt 6 + MySQL · C++17</p>"
        "<p>新增：代码风格检查 · 智能复习推荐 · 成就徽章系统</p>");
}
