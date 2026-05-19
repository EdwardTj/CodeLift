# CodeLift 开发环境配置与构建命令手册

---

## 一、项目基本信息

| 项目 | 值 |
|------|-----|
| 项目名称 | CodeLift |
| 项目根目录 | `d:\Project\QtProject\cpp-learner-bundle\CodeLift\` |
| 构建目录 | `d:\Project\QtProject\cpp-learner-bundle\CodeLift\build\` |
| 语言标准 | C++17 |
| 构建系统 | CMake 3.16+ + MinGW Makefiles |

---

## 二、已有的预安装环境（开发前已存在，非命令行安装）

| 组件 | 版本 | 路径 |
|------|------|------|
| Qt | 6.10.1 (MSVC/MinGW 双版本) | `D:\Qt\6.10.1\mingw_64\` |
| MinGW (Qt 自带) | 13.1.0 64-bit | `D:\Qt\Tools\mingw1310_64\` |
| CMake (Qt 自带) | Qt 配套版本 | `D:\Qt\Tools\CMake_64\bin\` |
| g++ | 13.1.0 (MinGW) | `D:\Qt\Tools\mingw1310_64\bin\g++.exe` |
| MySQL | 用户本地 | 通过 `config.ini` 配置连接 |

以上均为用户本地已有安装，**开发过程中未执行任何安装命令**（没有 `pip install`、`npm install`、`apt-get` 等）。

---

## 三、唯一执行的命令：构建命令

### 3.1 完整构建命令（每次构建均复用此命令）

在 PowerShell 中切换到构建目录后执行：

```powershell
# 1. 清空构建目录
Remove-Item -Recurse -Force "d:\Project\QtProject\cpp-learner-bundle\CodeLift\build\*" -ErrorAction SilentlyContinue

# 2. 设置 PATH 环境变量（仅当前终端会话有效）
$env:Path = "D:\Qt\Tools\CMake_64\bin;D:\Qt\Tools\mingw1310_64\bin;D:\Qt\6.10.1\mingw_64\bin;$env:Path"

# 3. CMake 生成 MinGW Makefiles
cmake -G "MinGW Makefiles" `
    -DCMAKE_CXX_COMPILER="D:/Qt/Tools/mingw1310_64/bin/g++.exe" `
    -DCMAKE_PREFIX_PATH="D:\Qt\6.10.1\mingw_64" `
    ..

# 4. 编译（4 线程并行）
mingw32-make -j4 2>&1
```

### 3.2 一行版本（合并执行）

```powershell
Remove-Item -Recurse -Force "d:\Project\QtProject\cpp-learner-bundle\CodeLift\build\*" -ErrorAction SilentlyContinue; $env:Path = "D:\Qt\Tools\CMake_64\bin;D:\Qt\Tools\mingw1310_64\bin;D:\Qt\6.10.1\mingw_64\bin;$env:Path"; cmake -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER="D:/Qt/Tools/mingw1310_64/bin/g++.exe" -DCMAKE_PREFIX_PATH="D:\Qt\6.10.1\mingw_64" ..; mingw32-make -j4 2>&1
```

**工作目录**：`d:\Project\QtProject\cpp-learner-bundle\CodeLift\build\`

### 3.3 命令详解

| 步骤 | 命令 | 作用 |
|------|------|------|
| 1 | `Remove-Item -Recurse -Force ...` | 清空 build 目录，确保干净构建 |
| 2 | `$env:Path = "...;"` | 将 Qt/CMake/MinGW 的 bin 目录加入 PATH（PowerShell 语法，仅当前会话） |
| 3 | `cmake -G "MinGW Makefiles"` | 生成器指定为 MinGW Makefiles（而非默认的 Visual Studio 生成器） |
| 3 | `-DCMAKE_CXX_COMPILER=...` | **关键**：强制指定编译器为 Qt 自带的 MinGW g++，防止 CMake 自动找到 MSYS2 的 g++ 导致 ABI 不兼容 |
| 3 | `-DCMAKE_PREFIX_PATH=...` | 告诉 CMake Qt6 的安装位置，确保 `find_package(Qt6)` 能找到 |
| 4 | `mingw32-make -j4` | 4 线程并行编译 |

### 3.4 为什么必须指定编译器？

默认情况下，CMake 会扫描 PATH 找到第一个可用的 g++。如果用户同时安装了 MSYS2，CMake 可能找到 MSYS2 的 g++（不同 ABI），导致链接 Qt 库时报 `undefined reference` 错误。因此必须用 `-DCMAKE_CXX_COMPILER` 强制指向 Qt 自带的 MinGW g++。

---

## 四、CMakeLists.txt 核心配置

文件位置：`d:\Project\QtProject\cpp-learner-bundle\CodeLift\CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.16)
project(CodeLift VERSION 1.4 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt 自动 MOC/UIC/RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 查找 Qt6 依赖
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

# ... 源文件列表 ...

# 链接库
target_link_libraries(CodeLift PRIVATE Qt6::Widgets Qt6::Sql)

# include 路径（使代码中可以用相对路径如 "views/DashboardWidget.h"）
target_include_directories(CodeLift PRIVATE src)

# 构建后自动复制 data 目录（题目 JSON + 手册 Markdown）到 build 目录
add_custom_command(TARGET CodeLift POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/data
        $<TARGET_FILE_DIR:CodeLift>/data
)

# 构建后自动复制配置文件示例
add_custom_command(TARGET CodeLift POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/config.ini.example
        $<TARGET_FILE_DIR:CodeLift>/config.ini.example
)
```

---

## 五、产出物位置

| 文件 | 路径 |
|------|------|
| 可执行文件 | `d:\Project\QtProject\cpp-learner-bundle\CodeLift\build\CodeLift.exe` |
| 题目数据（50 道 JSON） | `build\data\problems\*.json`（自动复制） |
| 手册（14 章 Markdown） | `build\data\manual\ch*.md`（自动复制） |
| 配置文件示例 | `build\config.ini.example`（自动复制） |
| 运行时配置文件 | `build\config.ini`（需用户从 .example 手动复制并修改 MySQL 配置） |

---

## 六、项目依赖一览

| 依赖 | 来源 | 获取方式 |
|------|------|---------|
| Qt 6.10.1 (Widgets, Sql) | Qt 官方安装包 | 用户预装 |
| MinGW 13.1.0 (g++) | Qt 安装包自带 | Qt 安装时勾选 MinGW 组件 |
| CMake 3.16+ | Qt 安装包自带 | Qt 安装时勾选 CMake 组件 |
| MySQL | 用户本地 | 用户自行安装，通过 config.ini 配置 |

**总结：本项目零额外依赖，所有构建所需组件均由 Qt 官方安装包一次性提供。**

---

## 七、未执行的命令（明确排除）

以下命令在整个开发过程中**从未执行**：

| 未执行 | 原因 |
|--------|------|
| `pip install` / `conda install` | 不涉及 Python |
| `npm install` / `yarn add` | 桌面版不涉及 Node.js |
| `apt-get` / `brew` / `choco` | 所有依赖来自 Qt 预装 |
| `vcpkg install` / `conan` | 未使用包管理器 |
| `mysql_install` | MySQL 已由用户预装 |
| `qmake` | 使用 CMake 构建，非 qmake |
| `.bat` 脚本 / 环境变量持久化 | 每次构建通过 PowerShell 临时设置 PATH |

---

## 八、快速上手（他人复现）

```powershell
# 1. 安装 Qt 6.10.1，确保以下路径存在：
#    D:\Qt\6.10.1\mingw_64\
#    D:\Qt\Tools\mingw1310_64\
#    D:\Qt\Tools\CMake_64\

# 2. 克隆项目
cd d:\Project\QtProject\cpp-learner-bundle

# 3. 首次构建
mkdir CodeLift\build -Force
cd CodeLift\build
$env:Path = "D:\Qt\Tools\CMake_64\bin;D:\Qt\Tools\mingw1310_64\bin;D:\Qt\6.10.1\mingw_64\bin;$env:Path"
cmake -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER="D:/Qt/Tools/mingw1310_64/bin/g++.exe" -DCMAKE_PREFIX_PATH="D:\Qt\6.10.1\mingw_64" ..
mingw32-make -j4

# 4. 配置数据库
copy config.ini.example config.ini
# 编辑 config.ini，填入 MySQL 连接信息

# 5. 运行
.\CodeLift.exe
```

---

## 九、常见构建问题

| 问题 | 原因 | 解决 |
|------|------|------|
| `undefined reference to QWidget::xxx` | g++ ABI 不匹配（找到了 MSYS2 的 g++） | 必须用 `-DCMAKE_CXX_COMPILER=Qt自带MinGW的g++路径` |
| `Qt6::Widgets not found` | CMake 找不到 Qt | 检查 `-DCMAKE_PREFIX_PATH` 指向正确的 Qt 安装目录 |
| `missing: Vulkan_INCLUDE_DIR` | CMake 输出中的警告 | 无影响，可忽略（我们不使用 Vulkan） |
| `No such file or directory: DashboardWidget.h` | include 路径不带子目录前缀 | 确保使用 `"views/DashboardWidget.h"` 而非 `"DashboardWidget.h"` |

---

*文档生成时间：2026-05-18*
*项目版本：CodeLift v1.4*