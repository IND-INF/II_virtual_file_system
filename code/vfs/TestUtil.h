#ifndef VFS_TEST_UTIL_H
#define VFS_TEST_UTIL_H

#include <iostream>

namespace vfs_test {

inline int& total() {
    static int t = 0;
    return t;
}

inline int& failed() {
    static int f = 0;
    return f;
}

inline void reset() {
    total() = 0;
    failed() = 0;
}

inline int summary() {
    std::cout << "Total checks: " << total() << "\n";
    if (failed() == 0) {
        std::cout << "All passed.\n";
        return 0;
    }
    std::cout << "Failed: " << failed() << "\n";
    return failed();
}

} // namespace vfs_test

#define VFS_CHECK(cond, msg)                                            \
    do {                                                                \
        ++vfs_test::total();                                            \
        if (!(cond)) {                                                  \
            ++vfs_test::failed();                                       \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__       \
                      << " — " << (msg) << "\n";                        \
        }                                                               \
    } while (0)

#define VFS_CHECK_THROWS(expr, exc_type)                                \
    do {                                                                \
        ++vfs_test::total();                                            \
        bool ok_ = false;                                               \
        try { (void)(expr); }                                           \
        catch (const exc_type&) { ok_ = true; }                         \
        catch (...) {}                                                  \
        if (!ok_) {                                                     \
            ++vfs_test::failed();                                       \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__       \
                      << " — expected " #exc_type " from: " #expr "\n"; \
        }                                                               \
    } while (0)

#define VFS_CHECK_NOTHROW(expr)                                         \
    do {                                                                \
        ++vfs_test::total();                                            \
        try { (void)(expr); }                                           \
        catch (const std::exception& e_) {                              \
            ++vfs_test::failed();                                       \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__       \
                      << " — unexpected: " << e_.what() << "\n";        \
        }                                                               \
    } while (0)

#endif // VFS_TEST_UTIL_H