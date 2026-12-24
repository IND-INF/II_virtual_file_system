#include "containers/ContainersTest.h"
#include "vfs/VFSTest.h"
#include "vfs/TestUtil.h"

int main() {
    std::cout << "=== VFS tests ===\n";
    vfs_test::reset();

    std::cerr << "[run] containers..." << std::endl;
    my::tests::runContainerTests();
    std::cerr << "[done] containers" << std::endl;

    std::cerr << "[run] vfs..." << std::endl;
    vfs::tests::runVfsTests();
    std::cerr << "[done] vfs" << std::endl;

    return vfs_test::summary();
}