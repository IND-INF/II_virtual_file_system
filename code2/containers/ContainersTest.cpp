#include "ContainersTest.h"
#include "Pair.h"
#include "Array.h"
#include "HashSet.h"
#include "../vfs/TestUtil.h"

#include <stdexcept>
#include <string>

namespace my {

namespace tests {
    
namespace {

void testPair() {
    Pair<std::string, int> p{"alice", 42};
    VFS_CHECK(p.first == "alice", "Pair first");
    VFS_CHECK(p.second == 42, "Pair second");

    Pair<int, int> q;
    VFS_CHECK(q.first == 0 && q.second == 0, "Pair default");
}

void testEmpty() {
    Array<int> a;
    VFS_CHECK(a.size() == 0, "empty size");
    VFS_CHECK(a.empty(), "empty() true");
}

void testPushBack() {
    Array<int> a;
    for (int i = 0; i < 100; ++i) a.push_back(i);
    VFS_CHECK(a.size() == 100, "size after 100 push_back");
    for (int i = 0; i < 100; ++i) VFS_CHECK(a[i] == i, "a[i]");
}

void testPopBack() {
    Array<int> a;
    a.push_back(1);
    a.push_back(2);
    a.pop_back();
    VFS_CHECK(a.size() == 1, "pop size");
    VFS_CHECK(a.back() == 1, "pop back value");
    a.pop_back();
    VFS_CHECK_THROWS(a.pop_back(), std::out_of_range);
}

void testAccess() {
    Array<int> a;
    a.push_back(10);
    a.push_back(20);
    a.push_back(30);
    VFS_CHECK(a[0] == 10, "[0]");
    VFS_CHECK(a[2] == 30, "[2]");
    VFS_CHECK(a.front() == 10, "front");
    VFS_CHECK(a.back() == 30, "back");

    a[1] = 99;
    VFS_CHECK(a[1] == 99, "[1] modifiable");
}

void testCopyConstructor() {
    Array<int> a;
    for (int i = 0; i < 10; ++i) a.push_back(i);

    Array<int> b(a);
    VFS_CHECK(b.size() == a.size(), "copy size");
    for (std::uint64_t i = 0; i < a.size(); ++i) VFS_CHECK(b[i] == a[i], "copy a[i]");

    b.push_back(999);
    VFS_CHECK(a.size() == 10, "original unchanged");
    VFS_CHECK(b.size() == 11, "copy changed");
}

void testAssignment() {
    Array<int> a;
    a.push_back(1); a.push_back(2); a.push_back(3);

    Array<int> b;
    b.push_back(99);
    b = a;
    VFS_CHECK(b.size() == 3, "assign size");
    VFS_CHECK(b[0] == 1 && b[2] == 3, "assign values");

    b = b;
    VFS_CHECK(b.size() == 3 && b[1] == 2, "self-assign");
}

void testSizeConstructor() {
    Array<int> a(64);
    VFS_CHECK(a.size() == 64, "size ctor: size 64");
    VFS_CHECK(!a.empty(), "size ctor: not empty");
    for (std::uint64_t i = 0; i < 64; ++i) {
        VFS_CHECK(a[i] == 0, "size ctor: value-initialized");
    }

    a.push_back(100);
    VFS_CHECK(a.size() == 65, "size ctor: push grows");
    VFS_CHECK(a[64] == 100, "size ctor: pushed value");

    Array<std::string> s(3);
    VFS_CHECK(s.size() == 3, "size ctor string: size");
    VFS_CHECK(s[0] == "" && s[2] == "", "size ctor string: empty strings");
}

void testClear() {
    Array<int> a;
    for (int i = 0; i < 5; ++i) a.push_back(i);
    a.clear();
    VFS_CHECK(a.size() == 0, "clear size");
    VFS_CHECK(a.empty(), "clear empty");
    a.push_back(7);
    VFS_CHECK(a[0] == 7, "push after clear");
}

void testStrings() {
    Array<std::string> a;
    a.push_back("a");
    a.push_back("bb");
    a.push_back("ccc");
    VFS_CHECK(a.size() == 3, "strings size");
    VFS_CHECK(a[1] == "bb", "strings [1]");

    Array<std::string> c(a);
    VFS_CHECK(c[2] == "ccc", "strings copy");
    c[2] = "zzz";
    VFS_CHECK(a[2] == "ccc", "strings independent");
}

void testPointerType() {
    Array<int*> a;
    a.push_back(new int(7));
    a.push_back(nullptr);
    VFS_CHECK(a[1] == nullptr, "nullptr preserved");
    delete a[0];
}

void testHashMapBasic() {
    HashMap<std::string, int> m;
    VFS_CHECK(m.size() == 0, "hashmap empty size");
    VFS_CHECK(!m.has("a"), "hashmap empty has");

    m.put("a", 1);
    m.put("b", 2);
    m.put("c", 3);
    VFS_CHECK(m.size() == 3, "hashmap size after put");
    VFS_CHECK(m.has("a") && m.has("b") && m.has("c"), "hashmap has all");
    VFS_CHECK(!m.has("d"), "hashmap !has d");
    VFS_CHECK(m.at("a") == 1, "hashmap at a");
    VFS_CHECK(m.at("c") == 3, "hashmap at c");
}

void testNonZeroBuckets() {
    HashMap<std::string, int> m;
    m.put("k", 1);
    VFS_CHECK(m.at("k") == 1, "first put works");
}

void testHashMapOverwrite() {
    HashMap<std::string, int> m;
    m.put("x", 10);
    m.put("x", 20);
    VFS_CHECK(m.size() == 1, "hashmap overwrite: size still 1");
    VFS_CHECK(m.at("x") == 20, "hashmap overwrite: new value");

    m.at("x") = 30;
    VFS_CHECK(m.at("x") == 30, "hashmap via at: modify");
}

void testHashMapMissing() {
    HashMap<std::string, int> m;
    m.put("a", 1);
    VFS_CHECK_THROWS(m.at("zzz"), std::out_of_range);
    const HashMap<std::string, int>& cm = m;
    VFS_CHECK_THROWS(cm.at("zzz"), std::out_of_range);
}

void testHashMapRemove() {
    HashMap<std::string, int> m;
    m.put("a", 1);
    m.put("b", 2);
    m.put("c", 3);
    VFS_CHECK(m.remove("b"), "remove existing returns true");
    VFS_CHECK(!m.remove("b"), "remove missing returns false");
    VFS_CHECK(m.size() == 2, "size after remove");
    VFS_CHECK(!m.has("b"), "removed not has");
    VFS_CHECK(m.has("a") && m.has("c"), "removed keeps siblings");
}

void testHashMapKeys() {
    HashMap<std::string, int> m;
    m.put("k1", 10);
    m.put("k2", 20);
    m.put("k3", 30);
    Array<std::string> ks = m.keys();
    VFS_CHECK(ks.size() == 3, "keys size");

    bool foundK1 = false, foundK2 = false, foundK3 = false;
    for (std::uint64_t i = 0; i < ks.size(); ++i) {
        if (ks[i] == "k1") foundK1 = true;
        if (ks[i] == "k2") foundK2 = true;
        if (ks[i] == "k3") foundK3 = true;
    }
    VFS_CHECK(foundK1 && foundK2 && foundK3, "keys contains all");
}

void testHashMapRehash() {
    HashMap<int, int> m;
    for (int i = 0; i < 1000; ++i) {
        m.put(i, i * i);
    }
    VFS_CHECK(m.size() == 1000, "rehash: size 1000");
    bool ok = true;
    for (int i = 0; i < 1000; ++i) {
        if (!m.has(i) || m.at(i) != i * i) { ok = false; break; }
    }
    VFS_CHECK(ok, "rehash: all intact");
}

void testHashMapCollisions() {
    HashMap<int, int> m;
    for (int i = 0; i < 200; ++i) m.put(i * 16, i);
    VFS_CHECK(m.size() == 200, "collisions: size");
    for (int i = 0; i < 200; ++i) {
        VFS_CHECK(m.at(i * 16) == i, "collisions: lookup");
    }
}

void testHashMapClear() {
    HashMap<std::string, int> m;
    m.put("a", 1);
    m.put("b", 2);
    m.clear();
    VFS_CHECK(m.size() == 0, "clear: size 0");
    VFS_CHECK(!m.has("a"), "clear: no has a");
    m.put("c", 3);
    VFS_CHECK(m.size() == 1, "put after clear");
}

void testHashMapCopy() {
    HashMap<std::string, int> a;
    a.put("x", 1);
    a.put("y", 2);

    HashMap<std::string, int> b(a);
    VFS_CHECK(b.size() == 2, "copy: size");
    VFS_CHECK(b.at("x") == 1 && b.at("y") == 2, "copy: values");

    b.put("z", 3);
    VFS_CHECK(a.size() == 2, "copy: original untouched");
    VFS_CHECK(b.size() == 3, "copy: modified");

    HashMap<std::string, int> c;
    c.put("q", 99);
    c = a;
    VFS_CHECK(c.size() == 2, "assign: size");
    VFS_CHECK(c.has("x") && !c.has("q"), "assign: replaced");
}

void testHashSetBasic() {
    HashSet<std::string> s;
    VFS_CHECK(s.size() == 0, "set empty");
    VFS_CHECK(!s.has("a"), "set !has a");

    s.add("a");
    s.add("b");
    s.add("c");
    s.add("a");
    VFS_CHECK(s.size() == 3, "set size after dup");
    VFS_CHECK(s.has("a") && s.has("b") && s.has("c"), "set has all");
}

void testHashSetRemove() {
    HashSet<int> s;
    s.add(1);
    s.add(2);
    s.add(3);
    VFS_CHECK(s.remove(2), "set remove existing");
    VFS_CHECK(!s.remove(2), "set remove missing");
    VFS_CHECK(s.size() == 2, "set size after remove");
    VFS_CHECK(!s.has(2), "removed not has");
}

void testHashSetToArray() {
    HashSet<std::string> s;
    s.add("x");
    s.add("y");
    s.add("z");

    Array<std::string> arr = s.toArray();
    VFS_CHECK(arr.size() == 3, "toArray size");

    bool foundX = false, foundY = false, foundZ = false;
    for (std::uint64_t i = 0; i < arr.size(); ++i) {
        if (arr[i] == "x") foundX = true;
        if (arr[i] == "y") foundY = true;
        if (arr[i] == "z") foundZ = true;
    }
    VFS_CHECK(foundX && foundY && foundZ, "toArray contains all");
}

void testHashSetClear() {
    HashSet<std::string> s;
    s.add("a"); s.add("b");
    s.clear();
    VFS_CHECK(s.size() == 0, "set clear");
    VFS_CHECK(!s.has("a"), "set clear: no has");
    s.add("c");
    VFS_CHECK(s.size() == 1, "set add after clear");
}

void testHashSetPaths() {
    HashSet<std::string> paths;
    paths.add("/home/user/notes.txt");
    paths.add("/home/user/report.txt");
    paths.add("/home/user/notes.txt");
    VFS_CHECK(paths.size() == 2, "paths: dedup");
    VFS_CHECK(paths.has("/home/user/notes.txt"), "paths: has notes");
    VFS_CHECK(!paths.has("/home/user/other.txt"), "paths: !has other");
}

} // namespace

int runContainerTests() {
    testPair();
    testEmpty();
    testPushBack();
    testPopBack();
    testAccess();
    testCopyConstructor();
    testAssignment();
    testSizeConstructor();
    testClear();
    testStrings();
    testPointerType();

    testHashMapBasic();
    testNonZeroBuckets();
    testHashMapOverwrite();
    testHashMapMissing();
    testHashMapRemove();
    testHashMapKeys();
    testHashMapRehash();
    testHashMapCollisions();
    testHashMapClear();
    testHashMapCopy();

    testHashSetBasic();
    testHashSetRemove();
    testHashSetToArray();
    testHashSetClear();
    testHashSetPaths();

    return 0;
}

} // namespace tests

} // namespace my