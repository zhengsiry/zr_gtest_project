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
