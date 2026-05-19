cmake_minimum_required(VERSION 3.16)
project(CodeLift VERSION 1.4 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

set(MODULE_APP
    src/app/MainWindow.h
    src/app/MainWindow.cpp
)

set(MODULE_CORE
    src/core/AppConfig.h
    src/core/AppConfig.cpp
    src/core/Database.h
    src/core/Database.cpp
    src/core/Problem.h
    src/core/Problem.cpp
    src/core/ProblemRepository.h
    src/core/ProblemRepository.cpp
    src/core/Submission.h
    src/core/Submission.cpp
    src/core/SubmissionRepository.h
    src/core/SubmissionRepository.cpp
    src/core/ThemeManager.h
    src/core/ThemeManager.cpp
    src/core/ErrorTranslator.h
    src/core/ErrorTranslator.cpp
    src/core/StyleChecker.h
    src/core/StyleChecker.cpp
)

set(MODULE_EDITOR
    src/editor/CodeEditor.h
    src/editor/CodeEditor.cpp
    src/editor/CppHighlighter.h
    src/editor/CppHighlighter.cpp
)

set(MODULE_RUNNER
    src/runner/CompilerRunner.h
    src/runner/CompilerRunner.cpp
)

set(MODULE_VIEWS
    src/views/DashboardWidget.h
    src/views/DashboardWidget.cpp
    src/views/ProblemView.h
    src/views/ProblemView.cpp
    src/views/HistoryPanel.h
    src/views/HistoryPanel.cpp
    src/views/HeatmapWidget.h
    src/views/HeatmapWidget.cpp
    src/views/CurriculumTree.h
    src/views/CurriculumTree.cpp
    src/views/ManualWidget.h
    src/views/ManualWidget.cpp
    src/views/TrendChartWidget.h
    src/views/TrendChartWidget.cpp
    src/views/CodeNotebook.h
    src/views/CodeNotebook.cpp
    src/views/MemoryVisualizer.h
    src/views/MemoryVisualizer.cpp
    src/views/CppTimelineWidget.h
    src/views/CppTimelineWidget.cpp
)

set(MODULE_STATS
    src/stats/StatsService.h
    src/stats/StatsService.cpp
    src/stats/ReportGenerator.h
    src/stats/ReportGenerator.cpp
    src/stats/SessionTracker.h
    src/stats/SessionTracker.cpp
    src/stats/ReviewService.h
    src/stats/ReviewService.cpp
    src/stats/StreakService.h
    src/stats/StreakService.cpp
)

add_executable(CodeLift
    src/main.cpp
    ${MODULE_APP}
    ${MODULE_CORE}
    ${MODULE_EDITOR}
    ${MODULE_RUNNER}
    ${MODULE_VIEWS}
    ${MODULE_STATS}
    resources/resources.qrc
)

target_link_libraries(CodeLift PRIVATE
    Qt6::Widgets
    Qt6::Sql
)

target_include_directories(CodeLift PRIVATE src)

add_custom_command(TARGET CodeLift POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/data
        $<TARGET_FILE_DIR:CodeLift>/data
)

add_custom_command(TARGET CodeLift POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/config.ini.example
        $<TARGET_FILE_DIR:CodeLift>/config.ini.example
)
