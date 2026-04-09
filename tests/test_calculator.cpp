#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "calculator.h"
#include <stdexcept>

using ::testing::DoubleEq;
using ::testing::Eq;
using ::testing::Lt;

// ============================================================================
// GTest 命令行参数使用示例
// ============================================================================
// 编译后可使用以下命令行参数运行测试：
//
// 1. 列出所有测试案例（不执行）:
//    ./test_calculator --gtest_list_tests
//
// 2. 过滤运行特定测试:
//    ./test_calculator --gtest_filter=CalculatorTest.Add*
//    ./test_calculator --gtest_filter=CalculatorTest.*-CalculatorTest.Divide*
//
// 3. 重复执行测试:
//    ./test_calculator --gtest_repeat=1000
//    ./test_calculator --gtest_repeat=-1  (无限次)
//
// 4. 输出 XML 报告:
//    ./test_calculator --gtest_output=xml:test_results.xml
//
// 5. 运行被禁用的测试:
//    ./test_calculator --gtest_also_run_disabled_tests
//
// 6. 失败时中断:
//    ./test_calculator --gtest_break_on_failure
//
// 7. 显示每个测试的执行时间:
//    ./test_calculator --gtest_print_time=1
//
// ============================================================================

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

TEST_F(CalculatorTest, AddPositiveAndNegative) {
    EXPECT_EQ(calc->add(5, -3), 2);
    EXPECT_EQ(calc->add(-10, 15), 5);
}

// 减法测试
TEST_F(CalculatorTest, SubtractTwoPositiveNumbers) {
    EXPECT_EQ(calc->subtract(10, 3), 7);
}

TEST_F(CalculatorTest, SubtractNegativeNumbers) {
    EXPECT_EQ(calc->subtract(-5, -3), -2);
}

// 使用匹配器风格（C++11 兼容）
TEST_F(CalculatorTest, MultiplyUsingMatchers) {
    EXPECT_THAT(calc->multiply(3, 4), Eq(12));
    EXPECT_THAT(calc->multiply(-2, 5), Lt(0));  // Less than 0
}

TEST_F(CalculatorTest, MultiplyByZero) {
    EXPECT_EQ(calc->multiply(5, 0), 0);
    EXPECT_EQ(calc->multiply(0, 100), 0);
}

// 浮点数比较（注意精度）
TEST_F(CalculatorTest, DivideWithFloatResult) {
    EXPECT_THAT(calc->divide(7, 2), DoubleEq(3.5));
}

TEST_F(CalculatorTest, DivideWithIntegerResult) {
    EXPECT_EQ(calc->divide(10, 2), 5.0);
}

// 异常测试（C++11 风格）
TEST_F(CalculatorTest, DivideByZeroThrowsException) {
    EXPECT_THROW(calc->divide(1, 0), std::invalid_argument);
}

TEST_F(CalculatorTest, DivideByZeroExceptionMessage) {
    try {
        calc->divide(1, 0);
        FAIL() << "Expected std::invalid_argument";
    } catch (const std::invalid_argument& e) {
        EXPECT_STREQ(e.what(), "Division by zero");
    } catch (...) {
        FAIL() << "Expected std::invalid_argument";
    }
}

// 边界值测试
TEST_F(CalculatorTest, LargeNumbers) {
    EXPECT_EQ(calc->add(1000000, 2000000), 3000000);
    EXPECT_EQ(calc->subtract(1000000, 500000), 500000);
}

TEST_F(CalculatorTest, ZeroOperations) {
    EXPECT_EQ(calc->add(0, 0), 0);
    EXPECT_EQ(calc->subtract(0, 0), 0);
    EXPECT_EQ(calc->multiply(0, 100), 0);
}

// ============================================================================
// 被禁用的测试案例 (使用 --gtest_also_run_disabled_tests 来运行)
// ============================================================================

// 禁用单个测试
TEST_F(CalculatorTest, DISABLED_FutureFeature) {
    // 这是一个预留的未来功能测试
    EXPECT_EQ(calc->add(100, 200), 300);
}

// 禁用整个测试套件
class DISABLED_PerformanceTest : public ::testing::Test {
protected:
    Calculator* calc;

    virtual void SetUp() {
        calc = new Calculator();
    }

    virtual void TearDown() {
        delete calc;
        calc = NULL;
    }
};

TEST_F(DISABLED_PerformanceTest, LargeScaleAddition) {
    // 性能测试：大数运算
    for (int i = 0; i < 10000; i++) {
        calc->add(i, i);
    }
}

TEST_F(DISABLED_PerformanceTest, StressTest) {
    // 压力测试
    for (int i = 0; i < 100000; i++) {
        calc->multiply(i, i);
    }
}

// ============================================================================
// Main 函数：演示如何在代码中设置命令行参数 FLAG
// ============================================================================
// 优先级：命令行参数 > 代码中指定FLAG > 系统环境变量
//
int main(int argc, char** argv) {
    // 方式1: 在代码中设置 FLAG (会被命令行参数覆盖)
    // testing::GTEST_FLAG(output) = "xml:test_report.xml";  // 输出 XML 报告
    // testing::GTEST_FLAG(color) = "yes";                    // 启用彩色输出
    // testing::GTEST_FLAG(print_time) = true;                // 打印执行时间
    // testing::GTEST_FLAG(repeat) = 100;                     // 重复执行100次
    // testing::GTEST_FLAG(break_on_failure) = true;          // 失败时中断
    // testing::GTEST_FLAG(throw_on_failure) = true;          // 失败时抛出异常
    // testing::GTEST_FLAG(catch_exceptions) = true;          // 捕捉异常 (Windows)

    // 初始化 Google Test (这会解析命令行参数)
    testing::InitGoogleTest(&argc, argv);

    // 运行所有测试
    return RUN_ALL_TESTS();
}
