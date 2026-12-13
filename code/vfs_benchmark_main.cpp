#include "vfs/benchmark.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <exception>
#include <iostream>

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    try {
        vfs_benchmark::run();
    } catch (const std::exception& e) {
        std::cerr << "FATAL: " << e.what() << '\n';
        return 1;
    }
    return 0;
}