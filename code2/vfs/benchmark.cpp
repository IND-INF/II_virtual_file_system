#include "benchmark.h"
#include "FileSystem.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>

namespace vfs_benchmark {

namespace {

using Clock = std::chrono::high_resolution_clock;
using MsDuration = std::chrono::duration<double, std::milli>;

template<typename F>
double timeMs(F&& f) {
    const auto start = Clock::now();
    f();
    const auto end = Clock::now();
    return std::chrono::duration_cast<MsDuration>(end - start).count();
}

std::string formatMs(double ms) {
    if (ms < 0) return "-" + formatMs(-ms);
    const std::uint64_t hundredths = static_cast<std::uint64_t>(ms * 100.0 + 0.5);
    std::string s = std::to_string(hundredths / 100);
    s += '.';
    const std::uint64_t frac = hundredths % 100;
    if (frac < 10) s += '0';
    s += std::to_string(frac);
    return s;
}

std::string padRight(const std::string& s, std::uint64_t w) {
    if (s.size() >= w) return s;
    return s + std::string(w - s.size(), ' ');
}

std::string padLeft(const std::string& s, std::uint64_t w) {
    if (s.size() >= w) return s;
    return std::string(w - s.size(), ' ') + s;
}

void printHeader() {
    std::cout << padRight("N", 10)
              << padRight("operation", 32)
              << padLeft("time (ms)", 14) << '\n';
    std::cout << std::string(56, '-') << '\n';
}

void report(std::uint64_t N, const std::string& op, const std::string& timeStr) {
    std::cout << padRight(std::to_string(N), 10)
              << padRight(op, 32)
              << padLeft(timeStr, 14) << '\n';
}

std::string createTempFile(const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    out << 'x';
    return path;
}

struct Layout {
    std::uint64_t perLeaf = 200;
    std::uint64_t perGroup = 200;
    std::uint64_t totalLeafDirs = 0;
    std::uint64_t totalGroups = 0;

    explicit Layout(std::uint64_t N) : totalLeafDirs((N + perLeaf - 1) / perLeaf),
                                     totalGroups((totalLeafDirs + perGroup - 1) / perGroup) {}

    std::string groupPath(std::uint64_t l1) const {
        return "/g" + std::to_string(l1);
    }
    std::string dirPath(std::uint64_t l2) const {
        const std::uint64_t g = l2 / perGroup;
        return groupPath(g) + "/d" + std::to_string(l2 % perGroup);
    }
    std::string filePath(std::uint64_t i) const {
        const std::uint64_t d = i / perLeaf;
        return dirPath(d) + "/f" + std::to_string(i);
    }
};

my::Array<std::string> makeTags() {
    my::Array<std::string> tags;
    tags.push_back("all");
    return tags;
}

void testSize(std::uint64_t N, const std::string& realFile) {
    std::cout << "  Running N=" << N << "...\n";

    try {
        const std::uint64_t arity = 256;
        const Layout layout(N);
        const my::Array<std::string> tags = makeTags();

        vfs::FileSystem fs(arity);

        const double buildMs = timeMs([&]() {
            for (std::uint64_t g = 0; g < layout.totalGroups; ++g) {
                fs.mkdir(layout.groupPath(g));
            }
            for (std::uint64_t d = 0; d < layout.totalLeafDirs; ++d) {
                fs.mkdir(layout.dirPath(d));
            }
            for (std::uint64_t i = 0; i < N; ++i) {
                fs.attach(realFile, layout.filePath(i), tags);
            }
        });
        report(N, "attach (build)", formatMs(buildMs));

        constexpr std::uint64_t kFindReps = 1000;
        volatile std::uint64_t sink = 0;
        const double findMs = timeMs([&]() {
            for (std::uint64_t r = 0; r < kFindReps; ++r) {
                const std::uint64_t i = (r * 9973) % N;
                const my::Array<std::string> found = fs.find("f" + std::to_string(i));
                sink = found.size();
            }
        });
        report(N, "find by name (x" + std::to_string(kFindReps) + ")", formatMs(findMs));
               
        const double findMissMs = timeMs([&]() {
            for (std::uint64_t r = 0; r < kFindReps; ++r) {
                const my::Array<std::string> found = fs.find("nonexistent_" + std::to_string(r));
                sink = found.size();
            }
        });
        report(N, "find miss (x" + std::to_string(kFindReps) + ")", formatMs(findMissMs));

        constexpr std::uint64_t kTagReps = 10;
        const double tagHitMs = timeMs([&]() {
            for (std::uint64_t r = 0; r < kTagReps; ++r) {
                const my::Array<std::string> found = fs.findByTag("all");
                sink = found.size();
            }
        });
        report(N, "findByTag hit (x" + std::to_string(kTagReps) + ")", formatMs(tagHitMs));

        const double tagMissMs = timeMs([&]() {
            for (std::uint64_t r = 0; r < kFindReps; ++r) {
                const my::Array<std::string> found = fs.findByTag("nonexistent_tag_" + std::to_string(r));
                sink = found.size();
            }
        });
        report(N, "findByTag miss (x" + std::to_string(kFindReps) + ")", formatMs(tagMissMs));

        constexpr std::uint64_t kPrefixReps = 10;
        const double prefixMs = timeMs([&]() {
            for (std::uint64_t r = 0; r < kPrefixReps; ++r) {
                const my::Array<std::string> found = fs.findPrefix("f");
                sink = found.size();
            }
        });
        report(N, "findPrefix 'f' (O(N), x" + std::to_string(kPrefixReps) + ")", formatMs(prefixMs));

        constexpr std::uint64_t kLsReps = 100;
        const double lsMs = timeMs([&]() {
            for (std::uint64_t r = 0; r < kLsReps; ++r) {
                const my::Array<vfs::VFSNode> entries = fs.ls(layout.dirPath(r % layout.totalLeafDirs));
                sink = entries.size();
            }
        });
        report(N, "ls one dir (returns ~" + std::to_string(layout.perLeaf) + ", x" + std::to_string(kLsReps) + ")",
               formatMs(lsMs));

        const double rmMs = timeMs([&]() {
            for (std::uint64_t g = 0; g < layout.totalGroups; ++g) {
                fs.rm(layout.groupPath(g), true);
            }
        });
        report(N, "rm -r all", formatMs(rmMs));
    } catch (const std::bad_alloc&) {
        std::cout << "OUT OF MEMORY\n";
        report(N, "OUT OF MEMORY", "OOM");
    } catch (const std::exception& e) {
        std::cout << "ERROR: " << e.what() << "\n";
    }
}

} // namespace

void run() {
    std::cout << "\n=== VFS benchmark ===\n";

    std::cout << "Sizes:\n"
              << "  1. 10^3, 10^4, 10^5 (fast)\n"
              << "  2. + 10^6 (slow, needs significant RAM)\n"
              << "Choice (default 1): ";
    std::string choice;
    if (!std::getline(std::cin, choice)) return;
    if (choice.empty()) choice = "1";

    std::uint64_t sizes[4];
    std::uint64_t count = 0;
    sizes[count++] = 1000;
    sizes[count++] = 10000;
    sizes[count++] = 100000;
    if (choice == "2") sizes[count++] = 1000000;

    const std::string realFile = "vfs_bench_file.txt";
    createTempFile(realFile);

    std::cout << "\n--- running ---\n";
    printHeader();
    try {
        for (std::uint64_t i = 0; i < count; ++i) {
            std::cout << '\n';
            testSize(sizes[i], realFile);
        }
    } catch (...) {
        std::remove(realFile.c_str());
        throw;
    }

    std::remove(realFile.c_str());
    std::cout << "\n=== done ===\n";
}

} // namespace vfs_benchmark