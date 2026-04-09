#include <gtest/gtest.h>
#include <iostream>

using namespace std;
using namespace testing;

// ==============================================
// 1. 全局事件：Environment
// ==============================================
class MyGlobalEnv : public Environment {
public:
    void SetUp() override {
        cout << "[全局] 所有测试开始前执行" << endl;
    }
    void TearDown() override {
        cout << "[全局] 所有测试结束后执行" << endl;
    }
};

// ==============================================
// 2. TestSuite + TestCase 事件（测试夹具）
// ==============================================
class MyTest : public Test {
protected:
    // TestCase 级别：每个测试执行前/后
    void SetUp() override {
        cout << "  [用例] SetUp 每个测试前" << endl;
    }
    void TearDown() override {
        cout << "  [用例] TearDown 每个测试后" << endl;
    }

    // TestSuite 级别：整个套件执行前/后（静态）
    static void SetUpTestSuite() {
        cout << "[套件] SetUpTestSuite 本套件第一个测试前" << endl;
    }
    static void TearDownTestSuite() {
        cout << "[套件] TearDownTestSuite 本套件最后一个测试后" << endl;
    }
};

// ==============================================
// 测试用例
// ==============================================
TEST_F(MyTest, Test1) {
    cout << "    执行测试1" << endl;
    EXPECT_EQ(1, 1);
}

TEST_F(MyTest, Test2) {
    cout << "    执行测试2" << endl;
    EXPECT_EQ(2, 2);
}

// ==============================================
// 3. 监听器事件（自定义监听）
// ==============================================
class MyListener : public EmptyTestEventListener {
    // 测试程序开始
    void OnTestProgramStart(const UnitTest&) override {
        cout << "\n[监听] 测试程序启动" << endl;
    }
    // 测试程序结束
    void OnTestProgramEnd(const UnitTest&) override {
        cout << "[监听] 测试程序结束" << endl;
    }
    // 单个测试开始
    void OnTestStart(const TestInfo&) override {
        // 空
    }
    // 单个测试结束
    void OnTestEnd(const TestInfo& info) override {
        cout << "  [监听] 测试结束: " << info.name() << endl;
    }
};

// ==============================================
// 4. 自动注册（静态初始化，main() 之前执行）
// ==============================================

// 注册全局环境
// AddGlobalTestEnvironment 返回指针，可以用于后续操作
namespace {
    // 注册 Environment
    testing::Environment* const g_env = testing::AddGlobalTestEnvironment(new MyGlobalEnv);

    // 注册 Listener 的辅助类
    class ListenerRegistrar {
    public:
        ListenerRegistrar() {
            testing::UnitTest::GetInstance()->listeners().Append(new MyListener);
        }
    };

    // 静态实例，构造时自动注册 Listener
    ListenerRegistrar g_listener_registrar;
}
