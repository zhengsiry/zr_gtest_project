# Makefile 项目专用：Google Test 实战集成指南

> **适用环境**：Linux (Ubuntu/CentOS) + GNU Make
> **C++ 标准**：C++11
> **核心理念**：零安装污染，动态构建，工程级实践

---

## 第一章：为什么选择"非安装式"集成？

在遗留系统或纯 Makefile 项目中，系统级安装 gtest（如 `apt install libgtest-dev`）存在以下问题：

1. **版本绑定**：系统包管理器的 gtest 版本往往滞后
2. **污染风险**：多项目共存时，不同项目可能需要不同版本
3. **CI/CD 友好**：每次构建都从源码编译，确保环境一致性

**社区共识**：将 gtest 源码作为项目的一部分（或动态拉取），在构建时编译，是最干净的做法。

---

## 第二章：Makefile 集成策略

### 2.1 目录结构设计

```
project/
├── src/                     # 生产代码
│   ├── calculator.cpp
│   └── calculator.h
├── tests/                   # 测试代码
│   ├── test_calculator.cpp
│   └── Makefile
├── googletest/              # gtest 源码目录
│   ├── googletest/          # ← 注意：这里是真正的 gtest 源码（嵌套目录）
│   │   ├── include/
│   │   │   └── gtest/
│   │   │       └── gtest.h
│   │   └── src/
│   │       └── gtest-all.cc
│   └── googlemock/         # gmock 源码（与 googletest 同级）
│       ├── include/
│       └── src/
└── Makefile                 # 主构建文件
```

> **重要说明**：GitHub 上的 `google/googletest` 仓库采用"单仓库"结构，clone 下来的根目录下嵌套了 `googletest/`（gtest 源码）和 `googlemock/`（gmock 源码）两个子目录。Makefile 中的路径变量需要指向这些**子目录**，而非仓库根目录。

### 2.2 生产级 Makefile 完整示例（C++11）

```makefile
# ============================================================
# Google Test 非安装式集成 Makefile (C++11 版本)
# ============================================================

# ---------------------- 编译器配置 ----------------------
CXX          := g++
CXXFLAGS     := -std=c++11 -Wall -Wextra -Werror -O2
DEBUG_FLAGS  := -g -O0 -DDEBUG

# ---------------------- 目录定义 ----------------------
# GTEST_DIR 可以是相对路径或绝对路径
# 如果项目中已包含 gtest 源码，直接指向它
# 如果需要动态拉取，见下文 get-gtest 目标
GTEST_DIR    := googletest/googletest
GMOCK_DIR    := googletest/googlemock

# 源码目录
SRC_DIR      := src
TEST_DIR     := tests
BUILD_DIR    := build
OBJ_DIR      := $(BUILD_DIR)/obj
TEST_OBJ_DIR := $(BUILD_DIR)/test_obj

# ---------------------- 头文件路径 ----------------------
# GTEST_DIR/include 包含 gtest.h
# GMOCK_DIR/include 包含 gmock.h
INCLUDES     := -I$(SRC_DIR) \
               -I$(GTEST_DIR)/include \
               -I$(GMOCK_DIR)/include

# ---------------------- 源文件收集 ----------------------
# 生产代码源文件（排除 main.cpp，因为测试有自己的 main）
SRCS         := $(filter-out $(SRC_DIR)/main.cpp, $(wildcard $(SRC_DIR)/*.cpp))
OBJS         := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

# 测试代码源文件
TEST_SRCS    := $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJS    := $(patsubst $(TEST_DIR)/%.cpp, $(TEST_OBJ_DIR)/%.o, $(TEST_SRCS))

# ---------------------- Google Test 对象文件 ----------------------
# 这些是 gtest 的核心源文件，需要编译并链接
GTEST_SRCS   := $(GTEST_DIR)/src/gtest-all.cc
GTEST_OBJS   := $(OBJ_DIR)/gtest-all.o

# 如果使用 gmock
GMOCK_SRCS   := $(GMOCK_DIR)/src/gmock-all.cc
GMOCK_OBJS   := $(OBJ_DIR)/gmock-all.o

# ---------------------- 最终目标 ----------------------
TEST_BIN     := $(BUILD_DIR)/run_tests

# ---------------------- 链接库 ----------------------
# 关键点：pthread 是 gtest 的必需依赖！
# 新手常犯错误：忘记链接 pthread，导致 undefined reference to pthread_key_create
LDFLAGS      := -lpthread

# ============================================================
# 目标定义
# ============================================================

.PHONY: all test check clean get-gtest help

# 默认目标
all: test

# ---------------------- 运行测试 ----------------------
test: $(TEST_BIN)
	@echo "=========================================="
	@echo " Running Google Test..."
	@echo "=========================================="
	@./$(TEST_BIN) --gtest_output=xml:$(BUILD_DIR)/test_results.xml

# check 是 test 的别名（GNU 标准）
check: test

# ---------------------- 构建测试可执行文件 ----------------------
# 链接顺序很重要：测试对象 -> 生产对象 -> gtest/gmock -> pthread
$(TEST_BIN): $(OBJS) $(TEST_OBJS) $(GTEST_OBJS) $(GMOCK_OBJS) | $(BUILD_DIR)
	@echo "Linking test executable..."
	$(CXX) $(DEBUG_FLAGS) $^ -o $@ $(LDFLAGS)

# ---------------------- 编译生产代码 ----------------------
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@echo "Compiling: $<"
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# ---------------------- 编译测试代码 ----------------------
$(TEST_OBJ_DIR)/%.o: $(TEST_DIR)/%.cpp | $(TEST_OBJ_DIR)
	@echo "Compiling test: $<"
	$(CXX) $(DEBUG_FLAGS) $(INCLUDES) -c $< -o $@

# ---------------------- 编译 Google Test ----------------------
# 注意：gtest-all.cc 内部会 include 所有 gtest 源文件
# 所以只需要编译这一个文件即可
$(OBJ_DIR)/gtest-all.o: $(GTEST_SRCS) | $(OBJ_DIR)
	@echo "Compiling Google Test..."
	$(CXX) $(CXXFLAGS) -I$(GTEST_DIR) -I$(GTEST_DIR)/include -c $< -o $@

# ---------------------- 编译 Google Mock ----------------------
$(OBJ_DIR)/gmock-all.o: $(GMOCK_SRCS) | $(OBJ_DIR)
	@echo "Compiling Google Mock..."
	$(CXX) $(CXXFLAGS) -I$(GMOCK_DIR) -I$(GMOCK_DIR)/include \
	        -I$(GTEST_DIR)/include -c $< -o $@

# ---------------------- 自动拉取 Google Test ----------------------
# 这个目标会从 GitHub 克隆指定版本的 googletest
# 建议锁定版本号，避免上游变更破坏构建
# 注意：v1.12.1 是最后一个完全支持 C++11 的版本
get-gtest:
	@if [ ! -d "googletest" ]; then \
		echo "Cloning Google Test 1.12.1..."; \
		git clone --depth 1 --branch v1.12.1 \
			https://github.com/google/googletest.git \
			googletest; \
	else \
		echo "Google Test already exists."; \
	fi

# ---------------------- 创建目录 ----------------------
$(BUILD_DIR) $(OBJ_DIR) $(TEST_OBJ_DIR):
	mkdir -p $@

# ---------------------- 清理 ----------------------
clean:
	@echo "Cleaning build artifacts..."
	rm -rf $(BUILD_DIR)
	rm -f $(OBJ_DIR)/*.o $(TEST_OBJ_DIR)/*.o

# ---------------------- 帮助信息 ----------------------
help:
	@echo "Available targets:"
	@echo "  all       - Build and run tests (default)"
	@echo "  test      - Run tests with XML output"
	@echo "  check     - Alias for 'test'"
	@echo "  clean     - Remove build artifacts"
	@echo "  get-gtest - Clone Google Test from GitHub"
	@echo ""
	@echo "Variables:"
	@echo "  GTEST_DIR = $(GTEST_DIR)"
	@echo "  CXXFLAGS  = $(CXXFLAGS)"
	@echo "  LDFLAGS   = $(LDFLAGS)"
```

### 2.3 Makefile 变量详解

| 变量 | 作用说明 |
|------|----------|
| `CXX` | C++ 编译器，通常设为 `g++` 或 `clang++` |
| `CXXFLAGS` | 编译选项，控制警告级别、优化等级、C++ 标准版本 |
| `INCLUDES` | 头文件搜索路径，`-I` 指令告诉编译器去哪里找 `.h` 文件 |
| `LDFLAGS` | 链接选项，`-l` 指令告诉链接器需要链接哪些库 |
| `GTEST_DIR` | Google Test 源码根目录 |
| `BUILD_DIR` | 构建输出目录，避免污染源码目录 |

### 2.4 新手常踩的坑：pthread 链接问题

```bash
# 错误示例：忘记链接 pthread
/usr/bin/ld: gtest-all.o: undefined reference to 'pthread_key_create'
collect2: error: ld returned 1 exit status

# 解决方案：在 LDFLAGS 中添加 -lpthread
LDFLAGS := -lpthread

# 或者在链接命令中显式添加
$(CXX) $^ -o $@ -lpthread
```

**原因**：Google Test 内部使用 POSIX 线程进行测试的并发控制，因此必须链接 `pthread` 库。

---

## 第三章：代码实战与社区智慧

### 3.1 断言风格对比：`EXPECT_EQ` vs `EXPECT_THAT`

#### 传统风格：`EXPECT_EQ`

```cpp
#include <gtest/gtest.h>
#include <vector>

TEST(VectorTest, TraditionalStyle) {
    std::vector<int> vec;
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);

    // 传统风格：需要手动提取值进行比较
    EXPECT_EQ(vec.size(), static_cast<size_t>(3));
    EXPECT_EQ(vec[0], 1);
    EXPECT_EQ(vec[1], 2);
    EXPECT_EQ(vec[2], 3);
}
```

#### 社区推荐：`EXPECT_THAT`（Hamcrest 匹配器风格）

```cpp
#include <gtest/gtest.h>
#include <gmock/gmock.h>  // 匹配器定义在这里

using ::testing::ElementsAre;
using ::testing::SizeIs;
using ::testing::Contains;

TEST(VectorTest, ModernStyle) {
    std::vector<int> vec;
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);

    // 现代风格：使用匹配器，更接近自然语言
    EXPECT_THAT(vec, SizeIs(3));
    EXPECT_THAT(vec, ElementsAre(1, 2, 3));
    EXPECT_THAT(vec, Contains(2));
}
```

#### 为什么社区倾向于 `EXPECT_THAT`？

| 维度 | `EXPECT_EQ` | `EXPECT_THAT` |
|------|-------------|---------------|
| **可读性** | `EXPECT_EQ(x, 5)` | `EXPECT_THAT(x, Eq(5))` |
| **错误信息** | `Expected: 5, Actual: 3` | `Value of: x, Expected: is equal to 5, Actual: 3` |
| **复合条件** | 需要多行 EXPECT | 可组合：`AllOf(Gt(0), Lt(10))` |
| **容器支持** | 手动遍历 | `ElementsAre`, `Contains`, `Each` |

**社区共识**：`EXPECT_THAT` 风格更接近"业务语言"，测试意图更清晰，维护成本更低。

### 3.2 Mock 的陷阱与解决方案

在 Makefile 项目中，通常没有依赖注入框架（如 Google Guice 或 C++ 的 Boost.DI）。这使得 Mock 变得棘手。

#### 陷阱一：硬依赖无法 Mock

```cpp
// ========== 问题代码：硬依赖 ==========
// payment_processor.cpp
#include "external_api.h"  // 第三方 API，无法修改

class PaymentProcessor {
public:
    bool processPayment(int amount) {
        // 直接调用外部 API，无法 Mock
        ExternalAPI api;  // 硬编码依赖
        return api.charge(amount);
    }
};
```

#### 解决方案一：接口提取（依赖注入）

```cpp
// ========== 重构后：接口提取 ==========
// payment_processor.h
class IPaymentAPI {
public:
    virtual ~IPaymentAPI() {}
    virtual bool charge(int amount) = 0;
};

class PaymentProcessor {
private:
    IPaymentAPI* api_;  // 依赖通过构造函数注入
public:
    PaymentProcessor(IPaymentAPI* api) : api_(api) {}

    bool processPayment(int amount) {
        return api_->charge(amount);
    }
};

// ========== 测试代码 ==========
// test_payment.cpp
#include <gmock/gmock.h>

class MockPaymentAPI : public IPaymentAPI {
public:
    MOCK_METHOD1(charge, bool(int amount));
};

TEST(PaymentTest, ProcessPaymentSuccess) {
    MockPaymentAPI mockApi;
    PaymentProcessor processor(&mockApi);

    // 设置期望：charge 方法会被调用一次，参数为 100，返回 true
    EXPECT_CALL(mockApi, charge(100))
        .Times(1)
        .WillOnce(::testing::Return(true));

    EXPECT_TRUE(processor.processPayment(100));
}
```

> **C++11 注意**：在 C++11 中，gmock 使用旧版宏语法：
> - `MOCK_METHOD1(方法名, 返回类型(参数类型))`
> - 而非 C++14+ 的 `MOCK_METHOD(返回类型, 方法名, (参数类型), (override))`

#### 陷阱二：非虚函数的 Mock

```cpp
// ========== 问题代码：非虚函数无法 Mock ==========
// legacy_lib.h（第三方库，无法修改）
class LegacyDatabase {
public:
    bool connect(const std::string& url) { /* ... */ }
    // 非虚函数！
};
```

#### 解决方案二：链接桩（Link Seams）

这是纯 Makefile 项目中最强大的技术，利用链接器的符号覆盖能力：

```cpp
// ========== 步骤 1：创建替换头文件 ==========
// tests/mock_legacy_database.h
#ifndef MOCK_LEGACY_DATABASE_H
#define MOCK_LEGACY_DATABASE_H

#include <string>

class LegacyDatabase {
public:
    bool connect(const std::string& url);  // 声明与原库一致
};

#endif

// ========== 步骤 2：实现 Mock 版本 ==========
// tests/mock_legacy_database.cpp
#include "mock_legacy_database.h"
#include <gmock/gmock.h>

namespace {
    // 全局 Mock 对象指针，用于测试中设置期望
    class LegacyDatabaseMock {
    public:
        MOCK_METHOD1(connect, bool(const std::string& url));
    };

    LegacyDatabaseMock* g_legacy_db_mock = NULL;  // C++11 使用 NULL 而非 nullptr
}

// 设置 Mock 对象的辅助函数
void SetLegacyDatabaseMock(LegacyDatabaseMock* mock) {
    g_legacy_db_mock = mock;
}

// 实现与原库同名的函数，链接时会覆盖原库的实现
bool LegacyDatabase::connect(const std::string& url) {
    if (g_legacy_db_mock) {
        return g_legacy_db_mock->connect(url);
    }
    return false;  // 默认行为
}

// ========== 步骤 3：在测试中使用 ==========
// tests/test_with_link_seam.cpp
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "mock_legacy_database.h"

TEST(LegacyDatabaseTest, ConnectSuccess) {
    LegacyDatabaseMock mock;
    SetLegacyDatabaseMock(&mock);

    EXPECT_CALL(mock, connect(::testing::StrEq("localhost:5432")))
        .WillOnce(::testing::Return(true));

    LegacyDatabase db;
    EXPECT_TRUE(db.connect("localhost:5432"));

    SetLegacyDatabaseMock(NULL);  // 清理，C++11 使用 NULL
}
```

#### Makefile 中的链接顺序

```makefile
# 关键：Mock 对象必须排在原库之前！
# 链接器使用第一个找到的符号定义
$(TEST_BIN): $(TEST_OBJS) mock_legacy_database.o $(PRODUCTION_OBJS)
	$(CXX) $^ -o $@ $(LDFLAGS)
	#                      ^^^^^^^^^^
	#    注意顺序：Mock 在前，生产代码在后
```

**原理**：链接器按顺序查找符号定义。`mock_legacy_database.o` 提供了 `LegacyDatabase::connect` 的实现，链接器找到后就不会再去找原库的实现。

---

## 第四章：运行与调试

### 4.1 测试目标设计

```makefile
# 运行测试并生成 XML 报告
test: $(TEST_BIN)
	@./$(TEST_BIN) --gtest_output=xml:$(BUILD_DIR)/test_results.xml

# 运行特定测试用例
test-specific: $(TEST_BIN)
	@./$(TEST_BIN) --gtest_filter=PaymentTest.*

# 运行测试并显示详细输出
test-verbose: $(TEST_BIN)
	@./$(TEST_BIN) --gtest_print_time=0 --gtest_output=xml:test_report.xml

# 生成覆盖率报告（需要 gcov）
coverage: test
	@echo "Generating coverage report..."
	@lcov --capture --directory . --output-file coverage.info
	@genhtml coverage.info --output-directory coverage_report
```

### 4.2 gtest 命令行参数速查

```bash
# 运行所有测试
./run_tests

# 运行特定测试套件
./run_tests --gtest_filter=PaymentTest.*

# 运行特定测试用例
./run_tests --gtest_filter=PaymentTest.ProcessPaymentSuccess

# 使用通配符
./run_tests --gtest_filter=*Payment*.*

# 排除某些测试
./run_tests --gtest_filter=-*SlowTest.*

# 生成 XML 报告
./run_tests --gtest_output=xml:test_results.xml

# 生成 JSON 报告（gtest 1.11+）
./run_tests --gtest_output=json:test_results.json

# 重复运行（用于检测竞态条件）
./run_tests --gtest_repeat=100

# 随机打乱测试顺序
./run_tests --gtest_shuffle

# 设置随机种子
./run_tests --gtest_shuffle --gtest_random_seed=42

# 显示详细时间
./run_tests --gtest_print_time=1

# 列出所有测试名称
./run_tests --gtest_list_tests
```

### 4.3 XML 输出解析（CI/CD 集成）

#### XML 输出格式

```xml
<?xml version="1.0" encoding="UTF-8"?>
<testsuites tests="3" failures="1" disabled="0" errors="0" time="0.035" timestamp="2024-01-15T10:30:00">
  <testsuite name="PaymentTest" tests="2" failures="0" disabled="0" errors="0" time="0.012">
    <testcase name="ProcessPaymentSuccess" status="run" time="0.005"/>
    <testcase name="ProcessPaymentFailure" status="run" time="0.007"/>
  </testsuite>
  <testsuite name="DatabaseTest" tests="1" failures="1" disabled="0" errors="0" time="0.023">
    <testcase name="ConnectFailure" status="run" time="0.023">
      <failure message="Expected: true&#10;Actual: false" type=""/>
    </testcase>
  </testsuite>
</testsuites>
```

#### Jenkins 集成示例

```groovy
// Jenkinsfile
pipeline {
    agent any

    stages {
        stage('Build') {
            steps {
                sh 'make get-gtest'
                sh 'make'
            }
        }

        stage('Test') {
            steps {
                sh 'make test'
            }
            post {
                always {
                    // 解析 gtest 生成的 XML 报告
                    junit 'build/test_results.xml'

                    // 发布测试报告
                    publishHTML([
                        allowMissing: false,
                        alwaysLinkToLastBuild: true,
                        keepAll: true,
                        reportDir: 'build',
                        reportFiles: 'test_results.xml',
                        reportName: 'Google Test Report'
                    ])
                }
            }
        }
    }
}
```

#### GitLab CI 集成示例

```yaml
# .gitlab-ci.yml
stages:
  - build
  - test

build:
  stage: build
  script:
    - make get-gtest
    - make
  artifacts:
    paths:
      - build/run_tests
    expire_in: 1 hour

test:
  stage: test
  script:
    - make test
  artifacts:
    when: always
    reports:
      junit: build/test_results.xml
    paths:
      - build/test_results.xml
```

### 4.4 调试失败的测试

```bash
# 方法 1：直接运行失败的测试用例
./run_tests --gtest_filter=PaymentTest.ProcessPaymentFailure

# 方法 2：使用 gdb 调试
gdb --args ./run_tests --gtest_filter=PaymentTest.*
(gdb) break PaymentTest.cpp:25
(gdb) run

# 方法 3：在测试代码中添加断点（gdb 自动停在失败处）
# 在测试中添加：
GTEST_BREAK_ON_FAILURE()  // 失败时暂停（仅限 POSIX）

# 方法 4：设置环境变量，失败时抛出异常（便于捕获）
export GTEST_THROW_ON_FAILURE=1
./run_tests
```

---

## 第五章：完整示例项目

### 5.1 项目结构

```
calculator_project/
├── src/
│   ├── calculator.h
│   ├── calculator.cpp
│   └── main.cpp
├── tests/
│   ├── test_calculator.cpp
│   └── main_test.cpp
├── googletest/              # make get-gtest 后出现（仓库根目录）
│   ├── googletest/          # gtest 源码（嵌套目录）
│   │   ├── include/
│   │   └── src/
│   └── googlemock/          # gmock 源码
├── Makefile
└── README.md
```

### 5.2 源码文件（C++11 兼容）

```cpp
// ========== src/calculator.h ==========
#ifndef CALCULATOR_H
#define CALCULATOR_H

class Calculator {
public:
    int add(int a, int b);
    int subtract(int a, int b);
    int multiply(int a, int b);
    double divide(int a, int b);  // 可能抛出异常
};

#endif

// ========== src/calculator.cpp ==========
#include "calculator.h"
#include <stdexcept>

int Calculator::add(int a, int b) {
    return a + b;
}

int Calculator::subtract(int a, int b) {
    return a - b;
}

int Calculator::multiply(int a, int b) {
    return a * b;
}

double Calculator::divide(int a, int b) {
    if (b == 0) {
        throw std::invalid_argument("Division by zero");
    }
    return static_cast<double>(a) / b;
}

// ========== src/main.cpp ==========
#include <iostream>
#include "calculator.h"

int main() {
    Calculator calc;
    std::cout << "5 + 3 = " << calc.add(5, 3) << std::endl;
    return 0;
}

// ========== tests/main_test.cpp ==========
// Google Test 提供的 main 函数
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

// ========== tests/test_calculator.cpp ==========
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "calculator.h"
#include <stdexcept>

using ::testing::DoubleEq;
using ::testing::Eq;
using ::testing::Lt;

class CalculatorTest : public ::testing::Test {
protected:
    Calculator* calc;

    virtual void SetUp() {
        // 每个测试前执行
        calc = new Calculator();
    }

    virtual void TearDown() {
        // 每个测试后执行
        delete calc;
        calc = NULL;
    }
};

// 基本断言示例
TEST_F(CalculatorTest, AddTwoPositiveNumbers) {
    EXPECT_EQ(calc->add(2, 3), 5);
}

TEST_F(CalculatorTest, AddNegativeNumbers) {
    EXPECT_EQ(calc->add(-2, -3), -5);
}

// 使用匹配器风格（C++11 兼容）
TEST_F(CalculatorTest, MultiplyUsingMatchers) {
    EXPECT_THAT(calc->multiply(3, 4), Eq(12));
    EXPECT_THAT(calc->multiply(-2, 5), Lt(0));  // Less than 0
}

// 浮点数比较（注意精度）
TEST_F(CalculatorTest, DivideWithFloatResult) {
    EXPECT_THAT(calc->divide(7, 2), DoubleEq(3.5));
}

// 异常测试（C++11 风格）
TEST_F(CalculatorTest, DivideByZeroThrowsException) {
    EXPECT_THROW(calc->divide(1, 0), std::invalid_argument);
}

// 使用谓词进行更复杂的断言
TEST_F(CalculatorTest, DividePositiveByPositive) {
    // EXPECT_PRED2 用于二元谓词
    EXPECT_PRED2([](double result, int a) -> bool {
        return result > 0;
    }, calc->divide(10, 2), 10);
}
```

### 5.3 最终 Makefile（C++11 版本）

```makefile
# ============================================================
# Calculator Project Makefile with Google Test Integration
# C++11 兼容版本
# ============================================================

CXX          := g++
CXXFLAGS     := -std=c++11 -Wall -Wextra -Werror -O2
DEBUG_FLAGS  := -g -O0 -DDEBUG

# 目录
GTEST_DIR    := googletest/googletest
GMOCK_DIR    := googletest/googlemock
SRC_DIR      := src
TEST_DIR     := tests
BUILD_DIR    := build
OBJ_DIR      := $(BUILD_DIR)/obj
TEST_OBJ_DIR := $(BUILD_DIR)/test_obj

# 头文件路径
INCLUDES     := -I$(SRC_DIR) -I$(GTEST_DIR)/include -I$(GMOCK_DIR)/include

# 源文件
SRCS         := $(filter-out $(SRC_DIR)/main.cpp, $(wildcard $(SRC_DIR)/*.cpp))
OBJS         := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))
TEST_SRCS    := $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJS    := $(patsubst $(TEST_DIR)/%.cpp, $(TEST_OBJ_DIR)/%.o, $(TEST_SRCS))

# GTest/GMock 对象
GTEST_OBJS   := $(OBJ_DIR)/gtest-all.o $(OBJ_DIR)/gmock-all.o

# 链接选项
LDFLAGS      := -lpthread

# 目标
TEST_BIN     := $(BUILD_DIR)/run_tests

# ============================================================

.PHONY: all test check clean get-gtest help

all: test

test: $(TEST_BIN)
	@echo "\n=========================================="
	@echo " Running Tests..."
	@echo "=========================================="
	@./$(TEST_BIN) --gtest_output=xml:$(BUILD_DIR)/test_results.xml --gtest_color=yes

check: test

$(TEST_BIN): $(OBJS) $(TEST_OBJS) $(GTEST_OBJS) | $(BUILD_DIR)
	@echo "Linking test executable..."
	$(CXX) $(DEBUG_FLAGS) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@echo "Compiling: $<"
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(TEST_OBJ_DIR)/%.o: $(TEST_DIR)/%.cpp | $(TEST_OBJ_DIR)
	@echo "Compiling test: $<"
	$(CXX) $(DEBUG_FLAGS) $(INCLUDES) -c $< -o $@

$(OBJ_DIR)/gtest-all.o: $(GTEST_DIR)/src/gtest-all.cc | $(OBJ_DIR)
	@echo "Compiling Google Test..."
	$(CXX) $(CXXFLAGS) -I$(GTEST_DIR) -I$(GTEST_DIR)/include -pthread -c $< -o $@

$(OBJ_DIR)/gmock-all.o: $(GMOCK_DIR)/src/gmock-all.cc | $(OBJ_DIR)
	@echo "Compiling Google Mock..."
	$(CXX) $(CXXFLAGS) -I$(GMOCK_DIR) -I$(GMOCK_DIR)/include \
	        -I$(GTEST_DIR)/include -pthread -c $< -o $@

get-gtest:
	@if [ ! -d "googletest" ]; then \
		echo "Cloning Google Test 1.12.1..."; \
		git clone --depth 1 --branch v1.12.1 \
			https://github.com/google/googletest.git \
			googletest; \
	else \
		echo "Google Test already exists."; \
	fi

$(BUILD_DIR) $(OBJ_DIR) $(TEST_OBJ_DIR):
	mkdir -p $@

clean:
	@echo "Cleaning..."
	rm -rf $(BUILD_DIR)

help:
	@echo "Usage: make [target]"
	@echo ""
	@echo "Targets:"
	@echo "  all       - Build and run tests (default)"
	@echo "  test      - Run tests with XML output"
	@echo "  check     - Alias for test"
	@echo "  clean     - Remove build artifacts"
	@echo "  get-gtest - Download Google Test"
	@echo "  help      - Show this help message"
```

### 5.4 使用流程

```bash
# 第一次使用：下载 gtest
make get-gtest

# 构建并运行测试
make test

# 清理构建产物
make clean

# 查看帮助
make help
```

---

## 第六章：C++11 兼容性注意事项

### 6.1 gtest/gmock 版本与 C++ 标准对照

| gtest 版本 | 最低 C++ 标准 | 备注 |
|-----------|--------------|------|
| 1.8.x | C++98/03 | 完全兼容老代码 |
| 1.10.x | C++11 | 推荐用于 C++11 项目 |
| 1.11.x | C++11 | 最后一个完全支持 C++11 的版本 |
| 1.12.x | C++11 | 推荐 C++11 项目使用 |
| 1.13.x | C++14 | 不兼容 C++11 |
| 1.14.x | C++14 | 不兼容 C++11 |

> **重要**：C++11 项目应使用 gtest 1.12.1 或更早版本。

### 6.2 gmock 宏语法差异

```cpp
// ========== C++11 及更早版本 ==========
class MockCalculator : public ICalculator {
public:
    MOCK_METHOD1(add, int(int a, int b));
    MOCK_METHOD1(subtract, int(int a, int b));
    MOCK_CONST_METHOD0(getValue, int());
};

// ========== C++14 及更新版本 ==========
class MockCalculator : public ICalculator {
public:
    MOCK_METHOD(int, add, (int a, int b), (override));
    MOCK_METHOD(int, subtract, (int a, int b), (override));
    MOCK_METHOD(int, getValue, (), (const, override));
};
```

### 6.3 C++11 常见陷阱

```cpp
// ❌ 错误：使用 nullptr（C++11 支持但某些旧编译器不支持）
int* ptr = nullptr;

// ✅ 正确：使用 NULL（C++11 兼容）
int* ptr = NULL;

// ❌ 错误：使用 auto 关键字配合列表初始化（需要额外类型推断）
auto vec = {1, 2, 3};  // C++11 支持，但推断为 std::initializer_list

// ✅ 正确：显式类型
std::vector<int> vec;
vec.push_back(1);
vec.push_back(2);
vec.push_back(3);

// ✅ C++11 的 lambda（支持）
auto lambda = [](int x) { return x * 2; };

// ✅ C++11 的 std::function（支持）
std::function<int(int)> func = [](int x) { return x * 2; };
```

### 6.4 异常测试兼容写法

```cpp
// ✅ C++11 兼容的异常测试
TEST(CalculatorTest, DivideByZero) {
    Calculator calc;
    EXPECT_THROW(calc.divide(1, 0), std::invalid_argument);
}

// ❌ C++17 的 Throws 匹配器（C++11 不可用）
// EXPECT_THAT([]() { calc.divide(1, 0); }, Throws<std::invalid_argument>());
```

---

## 第七章：最佳实践清单

### ✅ 工程实践清单

| 实践项 | 说明 |
|--------|------|
| **锁定版本** | 使用 `git clone --branch v1.12.1` 而非 `main` 分支（C++11 项目） |
| **隔离构建** | 所有构建产物放在 `build/` 目录，避免污染源码 |
| **链接顺序** | Mock 对象在链接时必须排在原库之前 |
| **线程安全** | 始终链接 `-lpthread`，即使测试看似单线程 |
| **CI 友好** | 使用 `--gtest_output=xml` 生成机器可读报告 |
| **原子测试** | 每个测试只验证一个行为，失败信息要精确 |
| **命名规范** | 测试套件名为 `ClassNameTest`，测试用例名为 `methodName_scenario` |

### ✅ Makefile 实践清单

```makefile
# ✅ 推荐：使用变量管理路径，方便修改
GTEST_DIR := googletest

# ❌ 避免：硬编码路径
g++ -Igoogletest/googletest/include ...

# ✅ 推荐：使用模式规则减少重复
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# ❌ 避免：为每个文件写单独规则
foo.o: foo.cpp
	g++ -c foo.cpp -o foo.o
bar.o: bar.cpp
	g++ -c bar.cpp -o bar.o

# ✅ 推荐：使用 .PHONY 声明伪目标
.PHONY: all test clean

# ✅ 推荐：添加依赖关系确保目录存在
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	mkdir -p $(OBJ_DIR)
```

---

## 第八章：故障排查手册

### 问题 1：找不到 gtest.h

```bash
fatal error: gtest/gtest.h: No such file or directory
```

**解决方案**：
```bash
make get-gtest  # 先下载 gtest
make clean && make  # 重新构建
```

### 问题 2：undefined reference to `pthread_key_create'

```bash
/usr/bin/ld: gtest-all.o: undefined reference to `pthread_key_create'
```

**解决方案**：
```makefile
# 添加 -lpthread 到 LDFLAGS
LDFLAGS := -lpthread
```

### 问题 3：链接时找不到符号

```bash
undefined reference to `Calculator::add(int, int)'
```

**解决方案**：
```makefile
# 确保生产代码对象文件被包含在链接命令中
$(TEST_BIN): $(OBJS) $(TEST_OBJS) $(GTEST_OBJS)
#           ^^^^^^^^ 生产代码对象文件
```

### 问题 4：gmock 宏语法错误

```bash
error: 'MOCK_METHOD' was not declared in this scope
```

**解决方案**：
```cpp
// C++11 使用旧版宏语法
MOCK_METHOD1(methodName, returnType(paramType));
// 而非
MOCK_METHOD(returnType, methodName, (paramType), (override));
```

### 问题 5：测试编译通过但运行时崩溃

**调试方法**：
```bash
# 使用 gdb 运行
gdb --args ./build/run_tests

# 或添加调试符号重新编译
make CXXFLAGS="-g -O0" test
```

### 问题 6：gtest 版本不兼容 C++11

```bash
error: static_assert failed
note: in instantiation of template class 'std::tuple<...>'
```

**解决方案**：
```bash
# 使用 gtest 1.12.1 或更早版本
git clone --depth 1 --branch v1.12.1 https://github.com/google/googletest.git
```

---

## 附录：参考资料

1. [Google Test 官方文档](https://google.github.io/googletest/)
2. [Google Mock 官方文档](https://google.github.io/googletest/gmock_for_dummies.html)
3. [Working Effectively with Legacy Code](https://www.oreilly.com/library/view/working-effectively-with/0131177052/) - Michael Feathers（链接桩技术的经典参考）
4. [GNU Make 手册](https://www.gnu.org/software/make/manual/)
5. [Google Test 版本兼容性说明](https://github.com/google/googletest#requirements)

---

**文档版本**：v1.1（C++11 兼容版）
**最后更新**：2024 年 1 月
**作者**：资深 C++ 工程师（专注于遗留系统现代化）