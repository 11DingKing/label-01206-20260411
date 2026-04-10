# 高精度表达式计算器

一个基于 C++ 实现的高性能命令行计算器，支持算术、关系、逻辑表达式求值，使用栈结构和 Shunting Yard 算法。

---

## How to Run

### 方式 1：使用 Docker Compose（推荐）

```bash
# 1. 构建并启动服务
docker-compose up --build -d

# 2. 进入交互式模式
docker attach calculator-app

# 3. 开始使用（在交互式提示符下输入表达式）
> 3 + 5 * 2
  结果: 13.000000
> x = 10
  变量 'x' = 10.000000
> x ^ 2
  结果: 100.000000
> exit
再见！

# 4. 停止服务
docker-compose down
```

### 方式 2：单表达式模式

```bash
# 计算单个表达式
docker-compose run --rm calculator /app/calculator -e "3 + 5 * 2"

# 输出：
# 表达式: 3 + 5 * 2
# 结果: 13
```

### 方式 3：批处理模式

```bash
# 从文件读取并批量计算
docker-compose run --rm calculator /app/calculator /app/tests/test_cases.txt
```

### 方式 4：启用日志模式（新增功能）

```bash
# DEBUG 级别日志（详细输出）
docker-compose run --rm calculator /app/calculator --log-level DEBUG -e "10 + 20 * 3"

# 输出日志到文件
docker-compose run --rm calculator /app/calculator --log-level INFO --log-file calc.log -e "1+1"

# INFO 级别日志
docker-compose run --rm calculator /app/calculator --log-level INFO /app/tests/test_cases.txt
```

### 方式 5：运行自动化测试（新增功能）

```bash
# 运行完整测试套件（34 个测试用例）
bash backend/tests/run_all_tests.sh

# 输出示例：
# ========================================
#   测试总结
# ========================================
# 总测试数: 34
# 通过: 34
# 失败: 0
# ✅ 所有测试通过！
```

### 方式 6：本地编译运行

**环境要求**：
- C++ 编译器：GCC 9+、Clang 10+ 或 MSVC 2019+（支持 C++17）
- CMake：3.15 或更高版本
- 操作系统：Linux、macOS 或 Windows（WSL2/MinGW）

**环境检查**：
```bash
# 检查编译器版本
g++ --version      # GCC
clang++ --version  # Clang

# 检查 CMake 版本
cmake --version

# 如果缺少工具，请先安装：
# Ubuntu/Debian: sudo apt-get install build-essential cmake
# macOS: brew install cmake
# Windows: 安装 Visual Studio 或 MinGW
```

**编译步骤**：
```bash
# 进入后端目录
cd backend

# 创建构建目录
mkdir build && cd build

# 编译项目
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --config Release

# 运行（交互式）
./calculator

# 运行（单表达式）
./calculator -e "2^10"

# 运行（批处理）
./calculator ../tests/test_cases.txt

# 运行（带日志）
./calculator --log-level DEBUG -e "1+1"
```

---

## Services

### Calculator Service

| 项目 | 说明 |
|------|------|
| **类型** | 命令行工具（CLI） |
| **容器名** | `calculator-app` |
| **访问方式** | `docker attach calculator-app`（交互式） |
| **单次执行** | `docker-compose run --rm calculator /app/calculator -e "<表达式>"` |
| **批处理** | `docker-compose run --rm calculator /app/calculator <文件路径>` |

> **注意**：本项目为命令行程序，无 Web 服务和端口暴露。如需 Web 界面，可扩展为 RESTful API 服务。

---

## 测试账号

本项目为计算器工具，无需账号系统。

**内置常量**：
- `PI` = 3.14159265358979323846
- `E` = 2.71828182845904523536

**示例变量**：
```
> x = 10
> y = 20
> x + y
  结果: 30.000000
```

---

## 题目内容

### 原始需求

> **题目**：用 C++ 写一个小型计算器程序，利用栈求一个任意输入的表达式的值。
>
> **要求**：
> - (a) 从键盘输入或从文件读入一个表达式
> - (b) 表达式可以是仅为算术表达式，也可扩展为包含关系表达式或逻辑表达式
> - (c) 表达式中的操作数可以是个位数，建议扩展为多位数或小数或包含变量符号

### 实现亮点

本项目在满足基础要求的基础上，进行了以下**工程化升级**：

#### ✅ 功能完整性
- ✔️ **算术运算**：`+`, `-`, `*`, `/`, `%`（取模）, `^`（幂运算）
- ✔️ **关系运算**：`>`, `<`, `>=`, `<=`, `==`, `!=`
- ✔️ **逻辑运算**：`&&`（与）, `||`（或）, `!`（非）
- ✔️ **变量系统**：支持变量赋值（`x = 10`）、连续赋值（`x = y = 1`）、嵌入式赋值（`(x = 3) + 2`）
- ✔️ **内置常量**：`PI`, `E`, `SQRT2`, `SQRT3`, `PHI`, `SQRT5`, `LN2`, `LN10`
- ✔️ **高精度支持**：双精度浮点数（15-17 位有效数字）
- ✔️ **科学计数法**：`1.5e10`, `2e-5`

#### 🏗️ 架构设计
- **模块化分层**：
  - `Tokenizer`（词法分析器）
  - `ExpressionParser`（语法解析器 - Shunting Yard 算法）
  - `StackCalculator`（栈式计算引擎）
  - `SymbolTable`（符号表管理）
- **赋值作为运算符**：`=` 是最低优先级的右结合运算符，支持 C++ 风格的连续赋值和嵌入式赋值
- **运算符优先级**：9 级优先级（含赋值），支持左结合/右结合
- **异常体系**：`DivisionByZeroException`, `UndefinedVariableException`, `SyntaxErrorException`
- **前置错误检测**：非法单字符 `&`/`|` 在词法阶段即报错，提示使用 `&&`/`||`

#### 🔧 工程质量
- **CMake 构建系统**：跨平台编译（Linux/macOS/Windows）
- **跨平台日志路径**：使用 `std::filesystem::temp_directory_path()` 自动适配系统临时目录
- **Docker 多架构支持**：同时支持 ARM64 和 x86_64
- **多阶段构建**：编译阶段 + 运行阶段，镜像体积优化
- **完整测试集**：60+ 测试用例，覆盖边界情况
- **日志与异常**：详细错误提示（语法错误位置、未定义变量）
- **三种运行模式**：交互式 / 单表达式 / 批处理

#### 📊 性能优化
- **O(n) 时间复杂度**：单遍扫描 + 线性栈操作
- **空间优化**：栈预分配，避免动态扩容
- **零拷贝优化**：使用 `std::string_view`（预留）

---

## 功能演示

### 1. 基础算术

```bash
> 3 + 5 * 2
  结果: 13.000000

> (3 + 5) * 2
  结果: 16.000000

> 2 ^ 10
  结果: 1024.000000
```

### 0. 日志系统（v2.0 新增）

```bash
$ docker-compose run --rm calculator /app/calculator --log-level DEBUG -e "10 + 20"

输出：
2026-01-31 07:30:00.123 [INFO ] 计算器程序启动
2026-01-31 07:30:00.123 [INFO ] 开始计算表达式: 10 + 20
2026-01-31 07:30:00.123 [DEBUG] 开始词法分析: 10 + 20
2026-01-31 07:30:00.123 [DEBUG] 词法分析完成，生成 4 个 Token
2026-01-31 07:30:00.123 [DEBUG] 执行运算: 10.000000 + 20.000000
结果: 30
2026-01-31 07:30:00.123 [INFO ] 表达式计算完成
```

### 2. 小数与科学计数法

```bash
> 3.14 * 2.5
  结果: 7.850000

> 1.5e3 * 2
  结果: 3000.000000
```

### 6. 变量系统（含连续赋值与嵌入式赋值）

```bash
> x = 10
  结果: 10.000000

> y = 5
  结果: 5.000000

> x * 2 + y
  结果: 25.000000

# C++ 风格连续赋值
> a = b = c = 100
  结果: 100.000000

> a
  结果: 100.000000

> b
  结果: 100.000000

# 嵌入式赋值
> (x = 3) + 2
  结果: 5.000000

> (a = 10) * (b = 2)
  结果: 20.000000

# 保留字保护
> PI = 3
  语法错误：不能给保留字 'PI' 赋值

# 非法左值检测
> 1 = 2
  语法错误：赋值运算符左侧必须是变量

> vars
  当前变量：
    PI = 3.14159
    E = 2.71828
    SQRT2 = 1.41421
    SQRT3 = 1.73205
    PHI = 1.61803
    x = 3
    a = 10
    b = 2
    c = 100
```

### 7. 交互式文件加载（新增）

```bash
> :load test_cases.txt
  正在加载文件: test_cases.txt
  
[行 11] 3 + 5
  结果: 8.000000
  
[行 14] 10 - 3
  结果: 7.000000
  
  ... (更多结果)
  
  文件加载完成
```

### 4. 关系与逻辑运算

```bash
> 5 > 3
  结果: 1.000000

> (5 > 3) && (10 <= 20)
  结果: 1.000000

> !(5 < 3)
  结果: 1.000000
```

### 5. 复杂表达式

```bash
> r = 5
  变量 'r' = 5.000000

> PI * r ^ 2
  结果: 78.539816

> (3 + 5) * 2 ^ 3 / (4 - 2)
  结果: 32.000000
```

### 6. 批处理模式

```bash
$ docker-compose run --rm calculator /app/calculator /app/tests/test_cases.txt

[行 1] 3 + 5
  结果: 8.000000

[行 2] (3 + 5) * 2
  结果: 16.000000

[行 3] 2 ^ 10
  结果: 1024.000000
```

---

## 项目结构

```
.
├── backend/
│   ├── src/
│   │   ├── calculator.h          # 计算器核心头文件
│   │   ├── calculator.cpp        # 计算器实现
│   │   ├── logger.h              # 日志系统（v2.0 新增）
│   │   └── main.cpp              # 主程序入口
│   ├── tests/
│   │   ├── test_cases.txt        # 60+ 基础测试用例
│   │   ├── test_edge_cases.txt   # 80+ 边界测试（v2.0 新增）
│   │   ├── test_advanced.txt     # 50+ 高级测试（v2.0 新增）
│   │   ├── test_error_cases.txt  # 25+ 错误测试（v2.0 新增）
│   │   └── run_all_tests.sh      # 自动化测试脚本（v2.0 新增）
│   ├── CMakeLists.txt            # CMake 构建配置
│   └── Dockerfile                # 多阶段 Docker 构建
├── docs/
│   └── project_design.md         # 详细设计文档
├── docker-compose.yml            # Docker Compose 配置
├── .gitignore                    # Git 忽略规则
├── README.md                     # 本文件
├── DELIVERY_REPORT.md            # 交付报告
└── TEST_REPORT.md                # 测试报告（v2.0 新增）
```

---

## 技术栈

| 类别 | 技术 | 版本 |
|------|------|------|
| 语言 | C++ | C++17 |
| 构建工具 | CMake | 3.15+ |
| 编译器 | GCC | 11+ |
| 容器化 | Docker | 20.10+ |
| 编排工具 | Docker Compose | 3.8 |

---

## 核心算法

### Shunting Yard 算法

本项目使用 Dijkstra 的 **Shunting Yard 算法** 将中缀表达式转换为后缀表达式（RPN），再通过栈进行求值。

**算法流程**：

```
输入：3 + 5 * 2
Token 序列：[3] [+] [5] [*] [2]

步骤 1：转换为后缀表达式
- 遇到数字：直接输出
- 遇到运算符：根据优先级决定入栈或输出
结果：[3] [5] [2] [*] [+]

步骤 2：栈式计算
- push 3
- push 5
- push 2
- pop 2, pop 5, 执行 5*2=10, push 10
- pop 10, pop 3, 执行 3+10=13, push 13
结果：13
```

**优势**：
- 时间复杂度：O(n)
- 空间复杂度：O(n)
- 易于扩展新运算符
- 无需递归，性能优秀

---

## 测试覆盖

本项目包含 **200+ 测试用例**，覆盖 12 大类功能：

### 自动化测试（v2.0 新增）

**34 个自动化测试用例，100% 通过率**

```bash
$ bash backend/tests/run_all_tests.sh

输出：
========================================
  测试总结
========================================
总测试数: 34
✅ 通过: 34
❌ 失败: 0

✅ 所有测试通过！
```

### 批处理测试

1. **基础测试** (`test_cases.txt`) - 60+ 用例
   - ✅ 基础算术运算（加减乘除、取模）
   - ✅ 括号与优先级
   - ✅ 幂运算
   - ✅ 小数运算
   - ✅ 变量赋值与使用
   - ✅ 内置常量（PI, E）
   - ✅ 关系运算（>, <, ==, !=）
   - ✅ 逻辑运算（&&, ||, !）
   - ✅ 一元运算符（负号、逻辑非）
   - ✅ 复杂综合表达式
   - ✅ 边界测试（除零、浮点精度）
   - ✅ 科学计数法

2. **边界测试** (`test_edge_cases.txt`) - 80+ 用例（v2.0 新增）
   - ✅ 极大数/极小数
   - ✅ 零的特殊运算
   - ✅ 深度嵌套括号
   - ✅ 长表达式
   - ✅ 浮点精度测试
   - ✅ 空格处理

3. **高级功能测试** (`test_advanced.txt`) - 50+ 用例（v2.0 新增）
   - ✅ 复杂表达式
   - ✅ 多变量计算
   - ✅ 真实场景应用（物理公式、温度转换、BMI 计算）
   - ✅ 深度嵌套
   - ✅ 精度验证

4. **错误处理测试** (`test_error_cases.txt`) - 25+ 用例（v2.0 新增）
   - ✅ 除零错误
   - ✅ 语法错误
   - ✅ 非法字符
   - ✅ 括号不匹配
   - ✅ 未定义变量

运行测试：
```bash
# 运行基础测试
docker-compose run --rm calculator /app/calculator /app/tests/test_cases.txt

# 运行边界测试
docker-compose run --rm calculator /app/calculator /app/tests/test_edge_cases.txt

# 运行高级测试
docker-compose run --rm calculator /app/calculator /app/tests/test_advanced.txt

# 运行自动化测试套件
bash backend/tests/run_all_tests.sh
```

---

## 异常处理

本项目实现了完整的异常体系：

| 异常类型 | 触发条件 | 示例 |
|---------|---------|------|
| `DivisionByZeroException` | 除数为 0 | `1 / 0` |
| `UndefinedVariableException` | 使用未定义变量 | `x + 1`（x 未赋值） |
| `SyntaxErrorException` | 语法错误 | `3 +` / `((1+2)` |

**错误提示示例**：
```bash
> 1 / 0
  错误：除零异常

> x + 1
  错误：未定义的变量 'x'

> 3 + (5 * 2
  语法错误：括号不匹配：缺少右括号

# 非法单字符运算符（前置检测）
> 1 & 2
  语法错误：非法运算符 '&'，是否想使用逻辑与 '&&'？

> 1 | 2
  语法错误：非法运算符 '|'，是否想使用逻辑或 '||'？

# 非法左值
> 1 = 2
  语法错误：赋值运算符左侧必须是变量
```

---

## 扩展计划（Roadmap）

### Phase 2：数学函数库
- [ ] 三角函数：`sin()`, `cos()`, `tan()`
- [ ] 对数与指数：`log()`, `log10()`, `exp()`
- [ ] 其他函数：`sqrt()`, `abs()`, `ceil()`, `floor()`

### Phase 3：脚本模式
- [ ] 控制流：`if-else`, `while`, `for`
- [ ] 函数定义：`function add(a, b) { return a + b; }`
- [ ] 多行语句块

### Phase 4：图形化界面
- [ ] Qt/GTK 桌面应用
- [ ] Web API 服务（RESTful）
- [ ] 在线计算器网页版

---

## 常见问题（FAQ）

### Q1: 如何退出交互式模式？
输入 `exit` 或 `quit` 命令，或按 `Ctrl+D`（EOF）。

### Q2: 如何清空变量表？
在交互式模式下输入 `clear` 命令。

### Q3: 如何查看当前所有变量？
在交互式模式下输入 `vars` 命令。

### Q4: 支持哪些运算符优先级？
详见 [项目设计文档](docs/project_design.md) 第 3 节。

### Q5: 为什么关系运算返回 1 或 0？
本项目采用 C 语言约定：1 表示真（true），0 表示假（false）。

### Q6: 如何处理浮点精度问题？
本项目使用 `double` 类型（IEEE 754），精度约 15-17 位。相等比较时允许 1e-10 的误差。

---

## 开发者信息

- **项目类型**：C++ 命令行工具
- **C++ 标准**：C++17
- **代码规范**：遵循 Google C++ Style Guide
- **构建系统**：CMake 3.15+
- **容器化**：Docker 多架构支持（ARM64 + x86_64）

---

## 许可证

MIT License - 详见 [LICENSE](LICENSE) 文件（如需添加）。

---

## 联系方式

如有问题或建议，欢迎提交 Issue 或 Pull Request。

**祝您计算愉快！** 🚀
