#include "VFSTest.h"
#include "PathUtils.h"
#include "FileSystem.h"
#include "TestUtil.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace vfs {

namespace tests {

namespace {

bool contains(const my::Array<std::string>& arr, const std::string& s) {
    for (std::uint64_t i = 0; i < arr.size(); ++i) {
        if (arr[i] == s) return true;
    }
    return false;
}

std::string makeTempFile(const std::string& name, const std::string& content) {
    std::filesystem::create_directories("vfs_test_tmp");
    const std::string path = "vfs_test_tmp/" + name;
    std::ofstream out(path, std::ios::binary);
    out << content;
    return path;
}

std::string readWholeFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

void cleanupTempFiles() {
    std::error_code ec;
    std::filesystem::remove_all("vfs_test_tmp", ec);
}

void testSplit() {
    VFS_CHECK(path::split("").size() == 0, "split empty");
    VFS_CHECK(path::split("/").size() == 0, "split root");
    VFS_CHECK(path::split("///").size() == 0, "split slashes only");

    my::Array<std::string> a = path::split("/home/user");
    VFS_CHECK(a.size() == 2, "split /home/user size");
    VFS_CHECK(a[0] == "home" && a[1] == "user", "split /home/user values");

    my::Array<std::string> b = path::split("a//b/./c");
    VFS_CHECK(b.size() == 4, "split a//b/./c size");
    VFS_CHECK(b[0] == "a" && b[1] == "b" && b[2] == "." && b[3] == "c", "split a//b/./c values");

    my::Array<std::string> c = path::split("..");
    VFS_CHECK(c.size() == 1 && c[0] == "..", "split ..");
}

void testIsAbsolute() {
    VFS_CHECK(path::isAbsolute("/"), "isAbs /");
    VFS_CHECK(path::isAbsolute("/a/b"), "isAbs /a/b");
    VFS_CHECK(!path::isAbsolute("a/b"), "isAbs a/b");
    VFS_CHECK(!path::isAbsolute(""), "isAbs empty");
    VFS_CHECK(!path::isAbsolute("."), "isAbs .");
}

void testJoin() {
    VFS_CHECK(path::join(my::Array<std::string>()) == "/", "join empty");

    my::Array<std::string> a;
    a.push_back("home");
    VFS_CHECK(path::join(a) == "/home", "join one");

    my::Array<std::string> b;
    b.push_back("home");
    b.push_back("user");
    VFS_CHECK(path::join(b) == "/home/user", "join two");
}

void testNormalizeRelative() {
    my::Array<std::string> cur;
    cur.push_back("home");
    cur.push_back("user");

    my::Array<std::string> r1 = path::normalize(cur, "docs");
    VFS_CHECK(r1.size() == 3 && r1[2] == "docs", "norm: append");

    my::Array<std::string> r2 = path::normalize(cur, ".");
    VFS_CHECK(r2.size() == 2 && r2[1] == "user", "norm: .");

    my::Array<std::string> r3 = path::normalize(cur, "..");
    VFS_CHECK(r3.size() == 1 && r3[0] == "home", "norm: ..");

    my::Array<std::string> r4 = path::normalize(cur, "../other");
    VFS_CHECK(r4.size() == 2 && r4[0] == "home" && r4[1] == "other", "norm: ../other");

    my::Array<std::string> r5 = path::normalize(cur, "../../..");
    VFS_CHECK(r5.size() == 0, "norm: .. above root ignored");
}

void testNormalizeAbsolute() {
    my::Array<std::string> cur;
    cur.push_back("home");
    cur.push_back("user");

    my::Array<std::string> r1 = path::normalize(cur, "/tmp/x");
    VFS_CHECK(r1.size() == 2 && r1[0] == "tmp" && r1[1] == "x", "norm: absolute replaces current");

    my::Array<std::string> r2 = path::normalize(cur, "/");
    VFS_CHECK(r2.size() == 0, "norm: / = root");

    my::Array<std::string> r3 = path::normalize(cur, "/a/./b/../c");
    VFS_CHECK(r3.size() == 2 && r3[0] == "a" && r3[1] == "c", "norm: /a/./b/../c = /a/c");
}

void testNormalizeEmptyInput() {
    my::Array<std::string> cur;
    cur.push_back("a");
    cur.push_back("b");

    my::Array<std::string> r = path::normalize(cur, "");
    VFS_CHECK(r.size() == 2 && r[0] == "a" && r[1] == "b", "norm: empty = current");
}

void testVfsNodeDefault() {
    VFSNode n;
    VFS_CHECK(n.kind == VFSNode::Kind::File, "default: kind File");
    VFS_CHECK(n.isFile(), "default: isFile");
    VFS_CHECK(!n.isDir(), "default: !isDir");
    VFS_CHECK(n.name.empty(), "default: empty name");
    VFS_CHECK(n.realPath.empty(), "default: empty realPath");
    VFS_CHECK(n.tags.size() == 0, "default: empty tags");
}

void testVfsNodeConstructors() {
    VFSNode f(VFSNode::Kind::File, "notes.txt", "/tmp/real.txt");
    VFS_CHECK(f.isFile(), "file: isFile");
    VFS_CHECK(f.name == "notes.txt", "file: name");
    VFS_CHECK(f.realPath == "/tmp/real.txt", "file: realPath");

    VFSNode d(VFSNode::Kind::Directory, "home");
    VFS_CHECK(d.isDir(), "dir: isDir");
    VFS_CHECK(d.name == "home", "dir: name");
    VFS_CHECK(d.realPath.empty(), "dir: empty realPath");
}

void testVfsNodeCopy() {
    VFSNode a(VFSNode::Kind::File, "a.txt", "/tmp/a");
    a.tags.push_back("work");

    VFSNode b = a;
    VFS_CHECK(b.name == "a.txt", "copy: name");
    VFS_CHECK(b.realPath == "/tmp/a", "copy: realPath");
    VFS_CHECK(b.tags.size() == 1, "copy: tags size");

    b.realPath = "/tmp/b";
    VFS_CHECK(a.realPath == "/tmp/a", "copy: original realPath intact");
}

void testVfsNodeStream() {
    VFSNode f(VFSNode::Kind::File, "report.txt", "/tmp/r");
    std::ostringstream oss;
    oss << f;
    VFS_CHECK(oss.str() == "report.txt", "operator<<: file name");
}

void testFileTreeInit() {
    FileTree t(4);
    VFS_CHECK(t.pwd() == "/", "ft: pwd at root");
    VFS_CHECK(t.exists("/"), "ft: root exists");
    VFS_CHECK(t.isDirectory("/"), "ft: root is dir");
    VFS_CHECK(t.ls("/").size() == 0, "ft: root empty");
}

void testFileTreeMkdirAttach() {
    const std::string real = makeTempFile("ft_ma.txt", "physical");

    FileTree t(4);
    t.mkdir("/a");
    t.attach(real, "/f.txt");

    VFS_CHECK(t.exists("/a"), "ft: /a exists");
    VFS_CHECK(t.isDirectory("/a"), "ft: /a is dir");
    VFS_CHECK(t.exists("/f.txt"), "ft: /f.txt exists");
    VFS_CHECK(!t.isDirectory("/f.txt"), "ft: /f.txt is file");
    VFS_CHECK(t.ls("/").size() == 2, "ft: root has 2 entries");
}

void testFileTreeAttachMissingDisk() {
    FileTree t(4);
    VFS_CHECK_THROWS(t.attach("no_such_real_file_xyz", "/f"), nary_tree::NaryTreeException);
}

void testFileTreeAttachDuplicate() {
    const std::string real = makeTempFile("ft_dup.txt", "x");
    FileTree t(4);
    t.attach(real, "/f.txt");
    VFS_CHECK_THROWS(t.attach(real, "/f.txt"), nary_tree::NaryTreeException);
}

void testFileTreeMkdirDuplicate() {
    FileTree t(4);
    t.mkdir("/a");
    VFS_CHECK_THROWS(t.mkdir("/a"), nary_tree::NaryTreeException);
}

void testFileTreeAttachParentNotDir() {
    const std::string real1 = makeTempFile("ft_pnd1.txt", "x");
    const std::string real2 = makeTempFile("ft_pnd2.txt", "y");
    FileTree t(4);
    t.attach(real1, "/f");
    VFS_CHECK_THROWS(t.attach(real2, "/f/child"), nary_tree::InvalidFormatException);
}

void testFileTreeCdPwd() {
    FileTree t(4);
    t.mkdir("/home");
    t.mkdir("/home/user");
    t.cd("/home/user");
    VFS_CHECK(t.pwd() == "/home/user", "ft: pwd /home/user");

    t.cd("..");
    VFS_CHECK(t.pwd() == "/home", "ft: cd .. from /home/user");

    t.cd("/");
    VFS_CHECK(t.pwd() == "/", "ft: cd /");

    t.cd("/home/user");
    t.cd("../..");
    VFS_CHECK(t.pwd() == "/", "ft: ../.. from /home/user");
}

void testFileTreeCdErrors() {
    FileTree t(4);
    t.mkdir("/a");
    const std::string real = makeTempFile("ft_cd.txt", "x");
    t.attach(real, "/f");

    VFS_CHECK_THROWS(t.cd("/nope"), nary_tree::NodeNotFoundException);
    VFS_CHECK_THROWS(t.cd("/f"), nary_tree::InvalidFormatException);
}

void testFileTreeAttachRead() {
    const std::string real = makeTempFile("ft_ar.txt", "physical content");
    FileTree t(4);
    t.attach(real, "/n.txt");

    VFS_CHECK(t.read("/n.txt") == "physical content", "ft: read physical content");

    t.mkdir("/d");
    VFS_CHECK_THROWS(t.read("/d"), nary_tree::InvalidFormatException);
    VFS_CHECK_THROWS(t.read("/nope"), nary_tree::NodeNotFoundException);
}

void testFileTreeReadMissingDisk() {
    const std::string real = makeTempFile("ft_rmd.txt", "temp");
    FileTree t(4);
    t.attach(real, "/f");
    VFS_CHECK(t.read("/f") == "temp", "ft: read before physical rm");

    std::filesystem::remove(real);
    VFS_CHECK_THROWS(t.read("/f"), nary_tree::NaryTreeException);
}

void testFileTreeGet() {
    const std::string real = makeTempFile("ft_get.txt", "content");
    FileTree t(4);
    t.attach(real, "/f.txt");

    VFSNode n = t.get("/f.txt");
    VFS_CHECK(n.name == "f.txt", "ft: get name");
    VFS_CHECK(n.isFile(), "ft: get is file");
    VFS_CHECK(n.realPath == real, "ft: get realPath");
}

void testFileTreeRm() {
    const std::string real = makeTempFile("ft_rm.txt", "physical");
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/a/b");
    t.attach(real, "/f");

    t.rm("/f");
    VFS_CHECK(!t.exists("/f"), "ft: rm file");
    VFS_CHECK(std::filesystem::exists(real), "ft: rm does not delete physical file");

    VFS_CHECK_THROWS(t.rm("/a"), nary_tree::InvalidFormatException);
    t.rm("/a", true);
    VFS_CHECK(!t.exists("/a"), "ft: rm -r /a");
    VFS_CHECK(!t.exists("/a/b"), "ft: rm -r removed child");

    VFS_CHECK_THROWS(t.rm("/"), nary_tree::NaryTreeException);
    VFS_CHECK_THROWS(t.rm("/nope"), nary_tree::NodeNotFoundException);
}

void testFileTreeRmCwd() {
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/a/b");
    t.cd("/a/b");
    VFS_CHECK(t.pwd() == "/a/b", "ft: cd before rm");

    t.rm("/a/b");
    VFS_CHECK(t.pwd() == "/a", "ft: pwd rolled back to parent");

    t.rm("/a", true);
    VFS_CHECK(t.pwd() == "/", "ft: pwd rolled back to root");
}

void testFileTreeRename() {
    const std::string real = makeTempFile("ft_ren.txt", "x");
    FileTree t(4);
    t.attach(real, "/old.txt");

    t.rename("/old.txt", "new.txt");
    VFS_CHECK(!t.exists("/old.txt"), "ft: old name gone");
    VFS_CHECK(t.exists("/new.txt"), "ft: new name present");
    VFS_CHECK(t.get("/new.txt").realPath == real, "ft: realPath unchanged after rename");
    VFS_CHECK(std::filesystem::exists(real), "ft: physical file intact after rename");

    VFS_CHECK_THROWS(t.rename("/nope", "x"), nary_tree::NodeNotFoundException);
    VFS_CHECK_THROWS(t.rename("/new.txt", ""), nary_tree::InvalidFormatException);

    t.attach(real, "/other.txt");
    VFS_CHECK_THROWS(t.rename("/new.txt", "other.txt"), nary_tree::NaryTreeException);
}

void testFileTreeRenameDirectory() {
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/a/b");
    t.rename("/a", "c");
    VFS_CHECK(t.exists("/c"), "ft: renamed dir /c");
    VFS_CHECK(t.exists("/c/b"), "ft: child still under /c");
    VFS_CHECK(!t.exists("/a"), "ft: old dir gone");
}

void testFileTreeMove() {
    const std::string real = makeTempFile("ft_mv.txt", "x");
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/b");
    t.attach(real, "/a/f.txt");

    t.move("/a/f.txt", "/b");
    VFS_CHECK(!t.exists("/a/f.txt"), "ft: move: old gone");
    VFS_CHECK(t.exists("/b/f.txt"), "ft: move: new present");
    VFS_CHECK(t.get("/b/f.txt").realPath == real, "ft: move: realPath unchanged");
    VFS_CHECK(std::filesystem::exists(real), "ft: move: physical intact");
}

void testFileTreeMoveDirIntoSubtree() {
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/a/b");
    VFS_CHECK_THROWS(t.move("/a", "/a/b"), nary_tree::NaryTreeException);
}

void testFileTreeMoveConflict() {
    const std::string real1 = makeTempFile("ft_mvc1.txt", "1");
    const std::string real2 = makeTempFile("ft_mvc2.txt", "2");
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/b");
    t.attach(real1, "/a/f.txt");
    t.attach(real2, "/b/f.txt");

    VFS_CHECK_THROWS(t.move("/a/f.txt", "/b"), nary_tree::NaryTreeException);
}

void testFileTreeMoveUpdatesPwd() {
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/a/b");
    t.mkdir("/c");
    t.cd("/a/b");

    t.move("/a", "/c");
    VFS_CHECK(t.pwd() == "/c/a/b", "ft: pwd updated after moving its ancestor");
    VFS_CHECK(t.exists("/c/a"), "ft: moved dir present");
    VFS_CHECK(t.exists("/c/a/b"), "ft: moved subdir present");
}

void testFileTreeMoveKeepsPwdOutside() {
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/c");
    t.cd("/c");

    t.move("/a", "/c");
    VFS_CHECK(t.pwd() == "/c", "ft: pwd unchanged when outside moved subtree");
    VFS_CHECK(t.exists("/c/a"), "ft: moved dir present");
}

void testFileTreeParentPath() {
    FileTree t(4);
    VFS_CHECK_THROWS(t.parentPath("/"), nary_tree::NaryTreeException);
    t.mkdir("/a");
    t.mkdir("/a/b");
    VFS_CHECK(t.parentPath("/a/b") == "/a", "ft: parentPath /a/b");
    VFS_CHECK(t.parentPath("/a") == "/", "ft: parentPath /a");
}

void testFileTreeSubtreePaths() {
    const std::string real = makeTempFile("ft_spt.txt", "x");
    FileTree t(4);
    t.mkdir("/a");
    t.mkdir("/a/b");
    t.attach(real, "/a/f.txt");
    t.mkdir("/c");

    my::Array<std::string> paths = t.subtreePaths("/a");
    VFS_CHECK(paths.size() == 3, "ft: subtree /a has 3 nodes");
    VFS_CHECK(contains(paths, "/a"), "ft: subtree has /a");
    VFS_CHECK(contains(paths, "/a/b"), "ft: subtree has /a/b");
    VFS_CHECK(contains(paths, "/a/f.txt"), "ft: subtree has /a/f.txt");

    VFS_CHECK(t.subtreePaths("/").size() == 5, "ft: subtree / has 5 nodes");
}

void testFileTreeLs() {
    const std::string real = makeTempFile("ft_ls.txt", "x");
    FileTree t(4);
    t.mkdir("/a");
    t.attach(real, "/f1");
    t.mkdir("/f2_dir");

    VFS_CHECK(t.ls("/").size() == 3, "ft: ls / size 3");

    t.cd("/a");
    VFS_CHECK(t.ls().size() == 0, "ft: ls current empty");

    VFS_CHECK_THROWS(t.ls("/f1"), nary_tree::InvalidFormatException);
    VFS_CHECK_THROWS(t.ls("/nope"), nary_tree::NodeNotFoundException);
}

void testIndexAddByName() {
    SearchIndex idx;
    idx.add("/home/user/notes.txt",  VFSNode(VFSNode::Kind::File, "notes.txt", "/p1"));
    idx.add("/home/user/report.txt", VFSNode(VFSNode::Kind::File, "report.txt", "/p2"));
    idx.add("/tmp/notes.txt",        VFSNode(VFSNode::Kind::File, "notes.txt", "/p3"));

    VFS_CHECK(idx.byName("notes.txt").size() == 2, "idx: two notes.txt");
    VFS_CHECK(idx.byName("report.txt").size() == 1, "idx: one report.txt");
    VFS_CHECK(idx.byName("nope").size() == 0, "idx: missing name");
}

void testIndexAddByTag() {
    SearchIndex idx;
    VFSNode a(VFSNode::Kind::File, "a.txt", "/p1");
    a.tags.push_back("work");
    a.tags.push_back("important");
    VFSNode b(VFSNode::Kind::File, "b.txt", "/p2");
    b.tags.push_back("work");

    idx.add("/a.txt", a);
    idx.add("/b.txt", b);

    VFS_CHECK(idx.byTag("work").size() == 2, "idx: work size 2");
    VFS_CHECK(idx.byTag("important").size() == 1, "idx: important size 1");
    VFS_CHECK(idx.byTag("nope").size() == 0, "idx: missing tag");
}

void testIndexByPrefix() {
    SearchIndex idx;
    idx.add("/a.txt",     VFSNode(VFSNode::Kind::File, "a.txt", "/p1"));
    idx.add("/abc.txt",   VFSNode(VFSNode::Kind::File, "abc.txt", "/p2"));
    idx.add("/abcde.txt", VFSNode(VFSNode::Kind::File, "abcde.txt", "/p3"));
    idx.add("/b.txt",     VFSNode(VFSNode::Kind::File, "b.txt", "/p4"));

    VFS_CHECK(idx.byPrefix("ab").size() == 2, "idx: prefix ab 2");
    VFS_CHECK(idx.byPrefix("a").size() == 3, "idx: prefix a 3");
    VFS_CHECK(idx.byPrefix("x").size() == 0, "idx: prefix x 0");
}

void testIndexRootNotIndexed() {
    SearchIndex idx;
    idx.add("/", VFSNode(VFSNode::Kind::Directory, ""));
    VFS_CHECK(idx.size() == 0, "idx: root not indexed");
}

void testIndexRemove() {
    SearchIndex idx;
    VFSNode a(VFSNode::Kind::File, "a.txt", "/p1");
    a.tags.push_back("work");
    VFSNode b(VFSNode::Kind::File, "a.txt", "/p2");
    b.tags.push_back("work");

    idx.add("/x/a.txt", a);
    idx.add("/y/a.txt", b);
    VFS_CHECK(idx.byName("a.txt").size() == 2, "idx: two a.txt before rm");
    VFS_CHECK(idx.byTag("work").size() == 2, "idx: two work before rm");

    idx.remove("/x/a.txt");
    VFS_CHECK(idx.byName("a.txt").size() == 1, "idx: one a.txt after rm");
    VFS_CHECK(idx.byTag("work").size() == 1, "idx: one work after rm");
}

void testIndexRemoveMissing() {
    SearchIndex idx;
    idx.add("/a.txt", VFSNode(VFSNode::Kind::File, "a.txt", "/p"));
    idx.remove("/nope.txt");
    VFS_CHECK(idx.size() == 1, "idx: size unchanged after rm missing");
}

void testIndexRemoveSubtree() {
    SearchIndex idx;
    idx.add("/d",   VFSNode(VFSNode::Kind::Directory, "d"));
    idx.add("/d/a", VFSNode(VFSNode::Kind::File, "a", "/p1"));
    idx.add("/d/b", VFSNode(VFSNode::Kind::File, "b", "/p2"));

    my::Array<std::string> paths;
    paths.push_back("/d");
    paths.push_back("/d/a");
    paths.push_back("/d/b");

    idx.removeSubtree(paths);
    VFS_CHECK(idx.size() == 0, "idx: subtree removed");
}

void testIndexClear() {
    SearchIndex idx;
    idx.add("/a", VFSNode(VFSNode::Kind::File, "a", "/p1"));
    idx.add("/b", VFSNode(VFSNode::Kind::File, "b", "/p2"));
    idx.clear();
    VFS_CHECK(idx.size() == 0, "idx: clear size");
}

void testIndexTagsWithoutDuplicates() {
    SearchIndex idx;
    VFSNode a(VFSNode::Kind::File, "a.txt", "/p");
    a.tags.push_back("work");
    a.tags.push_back("work");
    idx.add("/a.txt", a);

    VFS_CHECK(idx.byTag("work").size() == 1, "idx: duplicate tag collapses");
}

void testFileSystemInit() {
    FileSystem fs(4);
    VFS_CHECK(fs.pwd() == "/", "fs: pwd at root");
    VFS_CHECK(fs.ls("/").size() == 0, "fs: root empty");
}

void testFileSystemMkdirAttach() {
    const std::string real = makeTempFile("fs_ma.txt", "data");
    FileSystem fs(4);
    fs.mkdir("/a");
    fs.attach(real, "/f.txt");

    VFS_CHECK(fs.tree().exists("/a"), "fs: /a created");
    VFS_CHECK(fs.tree().exists("/f.txt"), "fs: /f.txt created");
    VFS_CHECK(fs.ls("/").size() == 2, "fs: root has 2 entries");
}

void testFileSystemMkdirDuplicate() {
    FileSystem fs(4);
    fs.mkdir("/a");
    VFS_CHECK_THROWS(fs.mkdir("/a"), nary_tree::NaryTreeException);
}

void testFileSystemAttachRead() {
    const std::string real = makeTempFile("fs_ar.txt", "physical content");
    FileSystem fs(4);
    fs.attach(real, "/f.txt");
    VFS_CHECK(fs.read("/f.txt") == "physical content", "fs: read physical content");
}

void testFileSystemTags() {
    const std::string real = makeTempFile("fs_tags.txt", "x");
    FileSystem fs(4);
    my::Array<std::string> tags;
    tags.push_back("work");
    tags.push_back("important");
    fs.attach(real, "/f.txt", tags);

    my::Array<std::string> work = fs.findByTag("work");
    VFS_CHECK(work.size() == 1, "fs: tag work 1");
    VFS_CHECK(contains(work, "/f.txt"), "fs: /f.txt in work");

    VFS_CHECK(fs.findByTag("important").size() == 1, "fs: important 1");
    VFS_CHECK(fs.findByTag("nope").size() == 0, "fs: nope 0");
}

void testFileSystemCd() {
    FileSystem fs(4);
    fs.mkdir("/a");
    fs.mkdir("/a/b");
    fs.cd("/a/b");
    VFS_CHECK(fs.pwd() == "/a/b", "fs: cd /a/b");
    fs.cd("..");
    VFS_CHECK(fs.pwd() == "/a", "fs: cd ..");
    fs.cd("/");
    VFS_CHECK(fs.pwd() == "/", "fs: cd /");
}

void testFileSystemFind() {
    const std::string r1 = makeTempFile("fs_f1.txt", "1");
    const std::string r2 = makeTempFile("fs_f2.txt", "2");
    const std::string r3 = makeTempFile("fs_f3.txt", "3");
    FileSystem fs(4);
    fs.mkdir("/home");
    fs.mkdir("/home/user");
    fs.attach(r1, "/home/notes.txt");
    fs.attach(r2, "/home/user/notes.txt");
    fs.attach(r3, "/home/user/other.txt");

    my::Array<std::string> found = fs.find("notes.txt");
    VFS_CHECK(found.size() == 2, "fs: find notes.txt 2");
    VFS_CHECK(contains(found, "/home/notes.txt"), "fs: /home/notes.txt");
    VFS_CHECK(contains(found, "/home/user/notes.txt"), "fs: /home/user/notes.txt");
    VFS_CHECK(fs.find("nope.txt").size() == 0, "fs: find nope 0");
}

void testFileSystemFindPrefix() {
    const std::string r1 = makeTempFile("fs_fp1.txt", "1");
    const std::string r2 = makeTempFile("fs_fp2.txt", "2");
    const std::string r3 = makeTempFile("fs_fp3.txt", "3");
    FileSystem fs(4);
    fs.attach(r1, "/a.txt");
    fs.attach(r2, "/abc.txt");
    fs.attach(r3, "/abcde.txt");

    VFS_CHECK(fs.findPrefix("ab").size() == 2, "fs: prefix ab 2");
    VFS_CHECK(fs.findPrefix("abc").size() == 2, "fs: prefix abc 2");
    VFS_CHECK(fs.findPrefix("x").size() == 0, "fs: prefix x 0");
}

void testFileSystemRmUpdatesIndex() {
    const std::string r1 = makeTempFile("fs_rm1.txt", "1");
    const std::string r2 = makeTempFile("fs_rm2.txt", "2");
    FileSystem fs(4);
    fs.attach(r1, "/a.txt");
    fs.attach(r2, "/b.txt");
    VFS_CHECK(fs.find("a.txt").size() == 1, "fs: a.txt before rm");

    fs.rm("/a.txt");
    VFS_CHECK(fs.find("a.txt").size() == 0, "fs: a.txt after rm");
    VFS_CHECK(fs.find("b.txt").size() == 1, "fs: b.txt still indexed");
}

void testFileSystemRmRecursive() {
    const std::string r1 = makeTempFile("fs_rr1.txt", "1");
    const std::string r2 = makeTempFile("fs_rr2.txt", "2");
    FileSystem fs(4);
    fs.mkdir("/d");
    fs.attach(r1, "/d/a.txt");
    fs.attach(r2, "/d/b.txt");

    fs.rm("/d", true);

    VFS_CHECK(fs.find("a.txt").size() == 0, "fs: a.txt after rm -r");
    VFS_CHECK(fs.find("b.txt").size() == 0, "fs: b.txt after rm -r");
    VFS_CHECK(fs.find("d").size() == 0, "fs: /d after rm -r");
    VFS_CHECK(std::filesystem::exists(r1), "fs: rm -r does not delete physical file");
}

void testFileSystemRmNonEmpty() {
    const std::string real = makeTempFile("fs_rne.txt", "x");
    FileSystem fs(4);
    fs.mkdir("/d");
    fs.attach(real, "/d/a.txt");
    VFS_CHECK_THROWS(fs.rm("/d"), nary_tree::InvalidFormatException);
    VFS_CHECK(fs.find("d").size() == 1, "fs: /d still indexed");
    VFS_CHECK(fs.find("a.txt").size() == 1, "fs: a.txt still indexed");
}

void testAttachDetachDoesNotTouchDisk() {
    const std::string real = makeTempFile("main_attach.txt", "physical content");
    VFS_CHECK(std::filesystem::exists(real), "attach: file exists on disk");

    FileSystem fs(4);
    fs.mkdir("/demo");
    fs.attach(real, "/demo/file.txt");

    VFS_CHECK(fs.read("/demo/file.txt") == "physical content", "attach: reads from disk");
    VFS_CHECK(readWholeFile(real) == "physical content", "attach: file content unchanged");

    fs.rm("/demo/file.txt");
    VFS_CHECK(!fs.tree().exists("/demo/file.txt"), "attach: removed from VFS");
    VFS_CHECK(std::filesystem::exists(real), "attach: physical file still exists after detach");
    VFS_CHECK(readWholeFile(real) == "physical content", "attach: physical content intact after detach");
}

void testRenameDoesNotTouchDisk() {
    const std::string real = makeTempFile("main_rename.txt", "hello");

    FileSystem fs(4);
    fs.mkdir("/demo");
    fs.attach(real, "/demo/old.txt");
    fs.rename("/demo/old.txt", "new.txt");

    VFS_CHECK(fs.tree().exists("/demo/new.txt"), "rename: new name in VFS");
    VFS_CHECK(!fs.tree().exists("/demo/old.txt"), "rename: old name gone");

    VFS_CHECK(std::filesystem::exists(real), "rename: physical file at original path");
    VFS_CHECK(readWholeFile(real) == "hello", "rename: physical content unchanged");

    VFS_CHECK(fs.find("old.txt").size() == 0, "rename: old name not in index");
    VFS_CHECK(fs.find("new.txt").size() == 1, "rename: new name in index");
    VFS_CHECK(contains(fs.find("new.txt"), "/demo/new.txt"), "rename: new path in index");
}

void testMoveDoesNotTouchDisk() {
    const std::string real = makeTempFile("main_move.txt", "moved-data");

    FileSystem fs(4);
    fs.mkdir("/src");
    fs.mkdir("/dst");
    fs.attach(real, "/src/f.txt");

    fs.move("/src/f.txt", "/dst");

    VFS_CHECK(fs.tree().exists("/dst/f.txt"), "move: new path in VFS");
    VFS_CHECK(!fs.tree().exists("/src/f.txt"), "move: old path gone");
    VFS_CHECK(fs.read("/dst/f.txt") == "moved-data", "move: content readable from new path");

    VFS_CHECK(std::filesystem::exists(real), "move: physical file still at original path");
    VFS_CHECK(readWholeFile(real) == "moved-data", "move: physical content unchanged");

    VFS_CHECK(contains(fs.find("f.txt"), "/dst/f.txt"), "move: new path in index");
    VFS_CHECK(!contains(fs.find("f.txt"), "/src/f.txt"), "move: old path not in index");
}

void testMoveDirectoryUpdatesIndex() {
    const std::string real = makeTempFile("main_mvd.txt", "x");

    FileSystem fs(4);
    fs.mkdir("/src");
    fs.mkdir("/src/sub");
    fs.attach(real, "/src/sub/f.txt");
    fs.mkdir("/dst");

    fs.move("/src/sub", "/dst");

    VFS_CHECK(contains(fs.find("f.txt"), "/dst/sub/f.txt"), "move dir: child path in index");
    VFS_CHECK(!contains(fs.find("f.txt"), "/src/sub/f.txt"), "move dir: old child path gone");
}

void testFileSystemIntegration() {
    const std::string r1 = makeTempFile("int1.txt", "note content");
    const std::string r2 = makeTempFile("int2.txt", "report content");

    FileSystem fs(4);
    fs.mkdir("/home");
    fs.mkdir("/home/user");
    my::Array<std::string> notesTags;
    notesTags.push_back("work");
    fs.attach(r1, "/home/user/notes.txt", notesTags);
    fs.attach(r2, "/home/user/report.txt");

    fs.cd("/home/user");
    VFS_CHECK(fs.pwd() == "/home/user", "integ: pwd");
    VFS_CHECK(fs.ls("").size() == 2, "integ: ls 2 files");

    VFS_CHECK(contains(fs.findByTag("work"), "/home/user/notes.txt"), "integ: notes.txt by tag");

    fs.rm("notes.txt");
    VFS_CHECK(fs.ls("").size() == 1, "integ: ls after rm");
    VFS_CHECK(fs.find("notes.txt").size() == 0, "integ: notes gone");
    VFS_CHECK(fs.findByTag("work").size() == 0, "integ: work tag empty");
    VFS_CHECK(std::filesystem::exists(r1), "integ: physical int1.txt intact");

    fs.cd("..");
    VFS_CHECK(fs.pwd() == "/home", "integ: cd ..");
}

} // namespace

int runVfsTests() {
    testSplit();
    testIsAbsolute();
    testJoin();
    testNormalizeRelative();
    testNormalizeAbsolute();
    testNormalizeEmptyInput();

    testVfsNodeDefault();
    testVfsNodeConstructors();
    testVfsNodeCopy();
    testVfsNodeStream();

    testFileTreeInit();
    testFileTreeMkdirAttach();
    testFileTreeAttachMissingDisk();
    testFileTreeAttachDuplicate();
    testFileTreeMkdirDuplicate();
    testFileTreeAttachParentNotDir();
    testFileTreeCdPwd();
    testFileTreeCdErrors();
    testFileTreeAttachRead();
    testFileTreeReadMissingDisk();
    testFileTreeGet();
    testFileTreeRm();
    testFileTreeRmCwd();
    testFileTreeRename();
    testFileTreeRenameDirectory();
    testFileTreeMove();
    testFileTreeMoveDirIntoSubtree();
    testFileTreeMoveConflict();
    testFileTreeMoveUpdatesPwd();
    testFileTreeMoveKeepsPwdOutside();
    testFileTreeParentPath();
    testFileTreeSubtreePaths();
    testFileTreeLs();

    testIndexAddByName();
    testIndexAddByTag();
    testIndexByPrefix();
    testIndexRootNotIndexed();
    testIndexRemove();
    testIndexRemoveMissing();
    testIndexRemoveSubtree();
    testIndexClear();
    testIndexTagsWithoutDuplicates();

    testFileSystemInit();
    testFileSystemMkdirAttach();
    testFileSystemMkdirDuplicate();
    testFileSystemAttachRead();
    testFileSystemTags();
    testFileSystemCd();
    testFileSystemFind();
    testFileSystemFindPrefix();
    testFileSystemRmUpdatesIndex();
    testFileSystemRmRecursive();
    testFileSystemRmNonEmpty();

    testAttachDetachDoesNotTouchDisk();
    testRenameDoesNotTouchDisk();
    testMoveDoesNotTouchDisk();
    testMoveDirectoryUpdatesIndex();

    testFileSystemIntegration();

    cleanupTempFiles();
    return 0;
}

} // namespace tests

} // namespace vfs