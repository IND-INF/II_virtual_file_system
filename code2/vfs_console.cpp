#include "vfs/FileSystem.h"

#include <iostream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

my::Array<std::string> splitTokens(const std::string& line) {
    my::Array<std::string> out;
    std::istringstream iss(line);
    std::string tok;
    while (iss >> tok) out.push_back(tok);
    return out;
}

my::Array<std::string> parseTags(const std::string& csv) {
    my::Array<std::string> out;
    std::string cur;
    for (std::uint64_t i = 0; i < csv.size(); ++i) {
        if (csv[i] == ',') {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        } else {
            cur += csv[i];
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string basename(const std::string& p) {
    const std::size_t slash = p.find_last_of("/\\");
    if (slash == std::string::npos) return p;
    return p.substr(slash + 1);
}

void printArray(const my::Array<std::string>& arr) {
    if (arr.size() == 0) {
        std::cout << "  (empty)\n";
        return;
    }
    for (std::uint64_t i = 0; i < arr.size(); ++i) {
        std::cout << "  " << arr[i] << '\n';
    }
}

void printLs(const my::Array<vfs::VFSNode>& entries) {
    if (entries.size() == 0) {
        std::cout << "  (empty)\n";
        return;
    }
    for (std::uint64_t i = 0; i < entries.size(); ++i) {
        const vfs::VFSNode& n = entries[i];
        std::cout << (n.isDir() ? "  [D] " : "  [F] ") << n.name;
        if (n.isFile()) {
            std::cout << "  -> " << n.realPath;
        }
        if (n.tags.size() > 0) {
            std::cout << "  tags:";
            for (std::uint64_t j = 0; j < n.tags.size(); ++j) {
                std::cout << ' ' << n.tags[j];
            }
        }
        std::cout << '\n';
    }
}

void cmdHelp() {
    std::cout
        << "commands:\n"
        << "  pwd\n"
        << "  cd <path>\n"
        << "  ls [path]\n"
        << "  mkdir <path> [--tags a,b,c]\n"
        << "  attach <realPath> [virtualPath] [--tags a,b,c]\n"
        << "       (без virtualPath — имя берётся из realPath)\n"
        << "  cat <path>            (читает физический файл)\n"
        << "  rm [-r] <path>        (убирает из VFS; на диске не удаляет)\n"
        << "  rename <path> <newName>\n"
        << "  mv <path> <newDir>\n"
        << "  find <name>\n"
        << "  find --prefix <prefix>\n"
        << "  find --tag <tag>\n"
        << "  tree\n"
        << "  help\n"
        << "  exit\n";
}

bool executeLine(vfs::FileSystem& fs, const std::string& line) {
    const my::Array<std::string> tokens = splitTokens(line);
    if (tokens.size() == 0) return false;

    const std::string& cmd = tokens[0];

    try {
        if (cmd == "exit" || cmd == "quit") return true;
        if (cmd == "help") { cmdHelp(); return false; }
        if (cmd == "pwd") {
            std::cout << "  " << fs.pwd() << '\n';
            return false;
        }
        if (cmd == "cd") {
            if (tokens.size() < 2) { std::cout << "  usage: cd <path>\n"; return false; }
            fs.cd(tokens[1]);
            return false;
        }
        if (cmd == "ls") {
            const std::string p = (tokens.size() >= 2) ? tokens[1] : "";
            printLs(fs.ls(p));
            return false;
        }
        if (cmd == "mkdir") {
            if (tokens.size() < 2) {
                std::cout << "  usage: mkdir <path> [--tags a,b,c]\n";
                return false;
            }
            my::Array<std::string> tags;
            for (std::uint64_t i = 2; i + 1 < tokens.size(); ++i) {
                if (tokens[i] == "--tags") {
                    tags = parseTags(tokens[i + 1]);
                    break;
                }
            }
            fs.mkdir(tokens[1], tags);
            return false;
        }
        if (cmd == "attach") {
            if (tokens.size() < 2) {
                std::cout << "  usage: attach <realPath> [virtualPath] [--tags a,b,c]\n";
                return false;
            }
            const std::string& real = tokens[1];
            std::string virt;
            my::Array<std::string> tags;
            for (std::uint64_t i = 2; i < tokens.size(); ++i) {
                if (tokens[i] == "--tags") {
                    if (i + 1 < tokens.size()) tags = parseTags(tokens[i + 1]);
                    break;
                }
                if (virt.empty()) virt = tokens[i];
            }
            if (virt.empty()) virt = basename(real);
            fs.attach(real, virt, tags);
            std::cout << "  attached: " << real << " as " << virt << '\n';
            return false;
        }
        if (cmd == "cat") {
            if (tokens.size() < 2) { std::cout << "  usage: cat <path>\n"; return false; }
            std::cout << fs.read(tokens[1]) << '\n';
            return false;
        }
        if (cmd == "rm") {
            bool recursive = false;
            std::uint64_t pathIdx = 1;
            if (tokens.size() >= 2 && tokens[1] == "-r") {
                recursive = true;
                pathIdx = 2;
            }
            if (pathIdx >= tokens.size()) {
                std::cout << "  usage: rm [-r] <path>\n";
                return false;
            }
            fs.rm(tokens[pathIdx], recursive);
            return false;
        }
        if (cmd == "rename") {
            if (tokens.size() < 3) {
                std::cout << "  usage: rename <path> <newName>\n";
                return false;
            }
            fs.rename(tokens[1], tokens[2]);
            return false;
        }
        if (cmd == "mv") {
            if (tokens.size() < 3) {
                std::cout << "  usage: mv <path> <newDir>\n";
                return false;
            }
            fs.move(tokens[1], tokens[2]);
            return false;
        }
        if (cmd == "find") {
            if (tokens.size() < 2) {
                std::cout << "  usage: find <name> | find --prefix <p> | find --tag <t>\n";
                return false;
            }
            if (tokens[1] == "--prefix") {
                if (tokens.size() < 3) { std::cout << "  usage: find --prefix <p>\n"; return false; }
                printArray(fs.findPrefix(tokens[2]));
            } else if (tokens[1] == "--tag") {
                if (tokens.size() < 3) { std::cout << "  usage: find --tag <t>\n"; return false; }
                printArray(fs.findByTag(tokens[2]));
            } else {
                printArray(fs.find(tokens[1]));
            }
            return false;
        }
        if (cmd == "tree") {
            fs.printTree(std::cout);
            return false;
        }

        std::cout << "  unknown command: " << cmd << " (try 'help')\n";
    } catch (const nary_tree::NaryTreeException& e) {
        std::cout << "  ERROR: " << e.what() << '\n';
    } catch (const std::exception& e) {
        std::cout << "  ERROR: " << e.what() << '\n';
    }
    return false;
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << "=== VFS console ===\n"
              << "Type 'help' for commands, 'exit' to quit.\n";

    try {
        vfs::FileSystem fs(64);

        while (true) {
            std::cout << fs.pwd() << "> " << std::flush;

            std::string line;
            if (!std::getline(std::cin, line)) {
                std::cout << "\n[EOF, exiting]\n";
                return 0;
            }
            if (executeLine(fs, line)) return 0;
        }
    } catch (const std::exception& e) {
        std::cerr << "FATAL: " << e.what() << '\n';
        return 1;
    }
}