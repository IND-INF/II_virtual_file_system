#include "ContainersTest.h"
#include "../vfs/TestUtil.h"

int main() {
    std::cout << "=== Containers tests ===\n";
    vfs_test::reset();
    std::cerr << "[run] containers..." << std::endl;
    my::tests::runContainerTests();
    std::cerr << "[done] containers" << std::endl;
    return vfs_test::summary();
}