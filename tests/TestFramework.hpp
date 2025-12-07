#pragma once
// simple test framework - basically a knockoff of gtest but way smaller

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <sstream>

namespace TestFramework {

struct TestResult {
    std::string name;
    bool passed;
    std::string message;
};

class TestRunner {
public:
    static TestRunner& instance() {
        static TestRunner runner;
        return runner;
    }

    void addTest(const std::string& name, std::function<void()> testFunc) {
        tests.push_back({name, testFunc});
    }

    int run() {
        int passed = 0;
        int failed = 0;

        std::cout << "Running " << tests.size() << " tests...\n";
        std::cout << "========================================\n";

        for (const auto& test : tests) {
            currentTestFailed = false;
            currentTestMessage.clear();

            try {
                test.func();
            } catch (const std::exception& e) {
                currentTestFailed = true;
                currentTestMessage = std::string("Exception: ") + e.what();
            } catch (...) {
                currentTestFailed = true;
                currentTestMessage = "Unknown exception";
            }

            if (currentTestFailed) {
                std::cout << "[FAILED] " << test.name << "\n";
                if (!currentTestMessage.empty()) {
                    std::cout << "         " << currentTestMessage << "\n";
                }
                failed++;
            } else {
                std::cout << "[PASSED] " << test.name << "\n";
                passed++;
            }
        }

        std::cout << "========================================\n";
        std::cout << "Results: " << passed << " passed, " << failed << " failed\n";

        return failed;
    }

    void fail(const std::string& message) {
        currentTestFailed = true;
        currentTestMessage = message;
    }

    bool isCurrentTestFailed() const { return currentTestFailed; }

private:
    struct Test {
        std::string name;
        std::function<void()> func;
    };

    std::vector<Test> tests;
    bool currentTestFailed = false;
    std::string currentTestMessage;
};

// Test registration macro
#define TEST(name) \
    void test_##name(); \
    namespace { \
        struct TestRegistrar_##name { \
            TestRegistrar_##name() { \
                TestFramework::TestRunner::instance().addTest(#name, test_##name); \
            } \
        } testRegistrar_##name; \
    } \
    void test_##name()

// Assertion macros
#define EXPECT_TRUE(expr) \
    do { \
        if (!(expr)) { \
            std::ostringstream ss; \
            ss << "Expected true: " << #expr << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

#define EXPECT_FALSE(expr) \
    do { \
        if (expr) { \
            std::ostringstream ss; \
            ss << "Expected false: " << #expr << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

#define EXPECT_EQ(a, b) \
    do { \
        if ((a) != (b)) { \
            std::ostringstream ss; \
            ss << "Expected " << #a << " == " << #b << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

#define EXPECT_NE(a, b) \
    do { \
        if ((a) == (b)) { \
            std::ostringstream ss; \
            ss << "Expected " << #a << " != " << #b << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

#define EXPECT_GT(a, b) \
    do { \
        if (!((a) > (b))) { \
            std::ostringstream ss; \
            ss << "Expected " << #a << " > " << #b << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

#define EXPECT_GE(a, b) \
    do { \
        if (!((a) >= (b))) { \
            std::ostringstream ss; \
            ss << "Expected " << #a << " >= " << #b << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

#define EXPECT_LT(a, b) \
    do { \
        if (!((a) < (b))) { \
            std::ostringstream ss; \
            ss << "Expected " << #a << " < " << #b << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

#define EXPECT_NULLPTR(ptr) \
    do { \
        if ((ptr) != nullptr) { \
            std::ostringstream ss; \
            ss << "Expected nullptr: " << #ptr << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

#define EXPECT_NOT_NULLPTR(ptr) \
    do { \
        if ((ptr) == nullptr) { \
            std::ostringstream ss; \
            ss << "Expected not nullptr: " << #ptr << " at line " << __LINE__; \
            TestFramework::TestRunner::instance().fail(ss.str()); \
            return; \
        } \
    } while(0)

} // namespace TestFramework
