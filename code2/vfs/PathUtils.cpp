#include "PathUtils.h"

namespace vfs {
    
namespace path {

my::Array<std::string> split(const std::string& p) {
    my::Array<std::string> out;
    std::string cur;
    for (std::uint64_t i = 0; i < p.size(); ++i) {
        const char c = p[i];
        if (c == '/') {
            if (!cur.empty()) {
                out.push_back(cur);
                cur.clear();
            }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

my::Array<std::string> normalize(const my::Array<std::string>& current, const std::string& input) {
    my::Array<std::string> result;
    if (!isAbsolute(input)) {
        for (std::uint64_t i = 0; i < current.size(); ++i) {
            result.push_back(current[i]);
        }
    }

    const my::Array<std::string> segs = split(input);
    for (std::uint64_t i = 0; i < segs.size(); ++i) {
        const std::string& s = segs[i];
        if (s == ".") continue;
        if (s == "..") {
            if (!result.empty()) result.pop_back();
            continue;
        }
        result.push_back(s);
    }
    return result;
}

std::string join(const my::Array<std::string>& parts) {
    if (parts.empty()) return "/";
    std::string out;
    for (std::uint64_t i = 0; i < parts.size(); ++i) {
        out += '/';
        out += parts[i];
    }
    return out;
}

bool isAbsolute(const std::string& p) {
    return !p.empty() && p[0] == '/';
}

} // namespace path

} // namespace vfs