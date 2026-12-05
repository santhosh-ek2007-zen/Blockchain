#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <iostream>
#include <sstream>
#include <string>

namespace testfw {

inline int& failureCount() {
    static int count = 0;
    return count;
}

inline int& checkCount() {
    static int count = 0;
    return count;
}

inline void recordCheck(bool passed, const char* expr, const char* file, int line, const std::string& detail = "") {
    ++checkCount();
    if (!passed) {
        ++failureCount();
        std::cerr << "[FAIL] " << file << ":" << line << " CHECK(" << expr << ")";
        if (!detail.empty()) {
            std::cerr << " - " << detail;
        }
        std::cerr << "\n";
    }
}

template <typename A, typename B>
inline void checkEq(const A& actual, const B& expected, const char* actualExpr, const char* expectedExpr, const char* file, int line) {
    ++checkCount();
    if (!(actual == expected)) {
        ++failureCount();
        std::ostringstream oss;
        oss << actualExpr << " != " << expectedExpr << " (actual=" << actual << ", expected=" << expected << ")";
        std::cerr << "[FAIL] " << file << ":" << line << " CHECK_EQ: " << oss.str() << "\n";
    }
}

inline int finish() {
    if (failureCount() == 0) {
        std::cout << "ALL CHECKS PASSED (" << checkCount() << " checks)\n";
        return 0;
    }
    std::cerr << failureCount() << " FAILURE(S) out of " << checkCount() << " checks\n";
    return 1;
}

} // namespace testfw

#define CHECK(cond) \
    ::testfw::recordCheck(static_cast<bool>(cond), #cond, __FILE__, __LINE__)

#define CHECK_EQ(a, b) \
    ::testfw::checkEq((a), (b), #a, #b, __FILE__, __LINE__)

#define CHECK_THROWS(expr, ExType) \
    do { \
        ++::testfw::checkCount(); \
        bool caught = false; \
        try { \
            (void)(expr); \
        } catch (const ExType&) { \
            caught = true; \
        } catch (...) { \
        } \
        if (!caught) { \
            ++::testfw::failureCount(); \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ \
                      << " CHECK_THROWS(" << #expr << ", " << #ExType << ") did not throw expected type\n"; \
        } \
    } while (false)

#endif
