#include "ErrorTranslator.h"
#include <QRegularExpression>

static const QList<ErrorTranslator::Hint>& buildHints() {
    static QList<ErrorTranslator::Hint> list;
    if (!list.isEmpty()) return list;

    list.append({
        R"(error:\s*'([^']+)'\s*was\s*not\s*declared\s*in\s*this\s*scope)",
        "变量/函数 \"%1\" 未声明",
        "检查是否拼写错误，或者忘记包含对应的头文件，或者忘记使用 std:: 前缀。"
    });

    list.append({
        R"(error:\s*expected\s*['`;]['`]\s*before\s*['`]([^'`]+)['`])",
        "\"%1\" 前面缺少分号 (;)",
        "在前一行末尾加上分号 ; 。"
    });

    list.append({
        R"(error:\s*'([^']+)'\s*does\s*not\s*name\s*a\s*type)",
        "\"%1\" 不是已知的类型名",
        "检查是否正确包含头文件，或者是否使用了 std:: 前缀（如 std::string）。"
    });

    list.append({
        R"(error:\s*invalid\s*conversion\s*from\s*'([^']+)'\s*to\s*'([^']+)')",
        "类型不匹配：不能从 \"%1\" 隐式转换为 \"%2\"",
        "使用显式类型转换（如 static_cast<type>(val)），或修改变量类型使其兼容。"
    });

    list.append({
        R"(error:\s*cannot\s*bind\s*non-const\s*lvalue\s*reference)",
        "不能将临时值（右值）绑定到非 const 左值引用",
        "将引用参数改为 const &，或者先将值存到命名变量中再传递引用。"
    });

    list.append({
        R"(error:\s*no\s*matching\s*function\s*for\s*call\s*to\s*'([^']+)')",
        "调用 \"%1\" 没有找到匹配的重载版本",
        "检查参数类型和数量是否与函数声明一致（const 限定、引用类型等也会影响匹配）。"
    });

    list.append({
        R"(error:\s*variable.length\s*array)",
        "使用了变长数组（VLA），C++ 标准不支持",
        "改用 std::vector<T>(n) 或使用 new[] / delete[] 动态分配。"
    });

    list.append({
        R"(error:\s*'([^']+)'\s*is\s*not\s*a\s*member\s*of\s*'std')",
        "std 命名空间中没有 \"%1\"",
        "检查是否忘记 #include 对应的头文件（如 <iostream>、<string>、<vector>、<algorithm>）。"
    });

    list.append({
        R"(error:\s*expected\s*unqualified-id\s*before\s*['`]([^'`]+)['`])",
        "\"%1\" 前出现了语法错误（意外的 token）",
        "检查上一行的括号 () [] {} 是否配对、分号是否遗漏、关键字是否拼写错误。"
    });

    list.append({
        R"(error:\s*cannot\s*convert\s*'([^']+)'\s*to\s*'([^']+)'\s*in\s*assignment)",
        "赋值类型不匹配：\"%1\" 不能赋给 \"%2\"",
        "检查赋值运算符两边的类型是否一致，确保变量类型匹配。"
    });

    list.append({
        R"(error:\s*'class\s+([^']+)'\s*has\s*no\s*member\s*named\s*'([^']+)')",
        "类 \"%1\" 没有名为 \"%2\" 的成员",
        "检查成员名是否拼写正确，或查看类定义确认该成员是否存在。"
    });

    list.append({
        R"(error:\s*expected\s*primary-expression\s*before\s*'([^']+)')",
        "\"%1\" 不能出现在此处（需要表达式）",
        "检查该关键字或符号的使用是否正确，可能是括号位置错误或漏写了操作数。"
    });

    list.append({
        R"(error:\s*no\s*match\s*for\s*'operator\s*([^']+)')",
        "\"%1\" 运算符不支持当前的操作数类型",
        "确认操作数的类型是否支持该运算符。对于输入输出，请确保包含 <iostream> 头文件。"
    });

    list.append({
        R"(warning:\s*unused\s*variable\s*'([^']+)')",
        "变量 \"%1\" 声明了但从未使用",
        "移除未使用的变量，或者加上 (void)var 来消除警告。"
    });

    list.append({
        R"(warning:\s*control\s*reaches\s*end\s*of\s*non-void\s*function)",
        "有返回值的函数缺少 return 语句",
        "在函数末尾添加对应的 return 语句，确保所有执行路径都有返回值。"
    });

    list.append({
        R"(error:\s*'([^']+)'\s*was\s*declared\s*but\s*never\s*used)",
        "变量 \"%1\" 虽然声明了但未被使用（在 -Werror 下是错误）",
        "移除未使用的变量声明，或者加上 (void)var; 来标记已使用。"
    });

    list.append({
        R"(error:\s*redefinition\s*of\s*'([^']+)')",
        "\"%1\" 被重复定义",
        "检查是否在多个 .cpp 文件中多次定义了同名函数或变量，或者头文件缺少 include guard。"
    });

    list.append({
        R"(error:\s*undefined\s*reference\s*to\s*'([^']+)')",
        "链接错误：找不到 \"%1\" 的定义",
        "确认函数/变量是否在某处真正实现了（.cpp 文件），或被调用的库是否已链接。"
    });

    list.append({
        R"(error:\s*expected\s*['`](\}|\{|\)|\])['`])",
        "缺少闭合括号 \"%1\"",
        "检查代码块中括号 {} [] () 的配对情况。"
    });

    list.append({
        R"(error:\s*ISO\s*C\+\+\s*forbids\s*comparison\s*between\s*pointer\s*and\s*integer)",
        "指针和整数不能直接比较",
        "使用 *ptr 解引用指针，或使用 nullptr 进行空指针判断。"
    });

    list.append({
        R"(error:\s*'([^']+)'\s*is\s*a\s*private\s*member\s*of\s*'([^']+)')",
        "\"%2\" 的成员 \"%1\" 是私有的，不能从外部访问",
        "改为通过公有成员函数（getter/setter）访问，或把该成员声明为 public。"
    });

    list.append({
        R"(note:\s*(candidate[^(\n]*))",
        "编译器提示：%1",
        QString()
    });

    list.append({
        R"(error:\s*passing\s*'([^']+)'\s*as\s*'this'\s*argument)",
        "在 const 对象上调用了非 const 成员函数",
        "将成员函数声明为 const（如 void foo() const），或去掉对象的 const 限定。"
    });

    list.append({
        R"(error:\s*use\s*of\s*deleted\s*function\s*'([^']+)')",
        "尝试调用已被删除的函数 \"%1\"",
        "该函数可能已被 = delete 禁用（如拷贝构造函数），检查是否无意中触发了拷贝。"
    });

    return list;
}

const QList<ErrorTranslator::Hint>& ErrorTranslator::hints() {
    return buildHints();
}

QString ErrorTranslator::translate(const QString& line) {
    for (const auto& h : hints()) {
        QRegularExpression re(h.pattern);
        auto match = re.match(line);
        if (match.hasMatch()) {
            QString explanation = h.explanation;
            for (int i = 1; i <= match.lastCapturedIndex(); ++i) {
                QString cap = match.captured(i).trimmed();
                if (cap.length() > 80) cap = cap.left(80) + "...";
                explanation = explanation.arg(cap);
            }

            QString result = explanation;
            if (!h.suggestion.isEmpty())
                result += "\n  → " + h.suggestion;
            return result;
        }
    }
    return QString();
}

QString ErrorTranslator::translateAll(const QString& output) {
    QStringList translated;
    QStringList lines = output.split('\n');

    for (const QString& line : lines) {
        QString t = translate(line.trimmed());
        if (!t.isEmpty())
            translated.append(t);
    }

    static const QList<Hint> multiLineHints = {
        {
            R"(error:\s*'([^']+)'\s*was\s*not\s*declared\s*in\s*this\s*scope[\s\S]*?suggested\s*alternative:\s*'([^']+)')",
            "\"%1\" 未声明，是否想写的是 \"%2\"？",
            "可能拼写错误，GCC 建议的正确名称是 \"%2\"。"
        }
    };

    for (const auto& h : multiLineHints) {
        QRegularExpression re(h.pattern);
        auto match = re.match(output);
        if (match.hasMatch()) {
            QString explanation = h.explanation;
            for (int i = 1; i <= match.lastCapturedIndex(); ++i) {
                QString cap = match.captured(i).trimmed();
                if (cap.length() > 80) cap = cap.left(80) + "...";
                explanation = explanation.arg(cap);
            }
            QString result = explanation;
            if (!h.suggestion.isEmpty())
                result += "\n  → " + h.suggestion;
            translated.append(result);
        }
    }

    if (translated.isEmpty()) return QString();
    translated.removeDuplicates();

    return QString("\n--- %1 ---\n").arg(
        "编译错误翻译")
        + translated.join('\n');
}