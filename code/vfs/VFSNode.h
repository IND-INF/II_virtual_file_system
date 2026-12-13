#ifndef VFS_VFS_NODE_H
#define VFS_VFS_NODE_H

#include <ostream>
#include <string>

#include "../containers/Array.h"

namespace vfs {

struct VFSNode {
    enum class Kind { File, Directory };

    Kind kind;
    std::string name;
    std::string realPath;
    my::Array<std::string> tags;

    VFSNode();
    VFSNode(Kind k, std::string n, std::string real = "");

    bool isFile() const;
    bool isDir() const;
};

std::ostream& operator<<(std::ostream& os, const VFSNode& n);

} // namespace vfs

#endif // VFS_VFS_NODE_H