#include "VFSNode.h"

namespace vfs {

VFSNode::VFSNode() : kind(Kind::File), name(), realPath(), tags() {}

VFSNode::VFSNode(Kind k, std::string n, std::string real) : kind(k), name(std::move(n)), realPath(std::move(real)),
                                                            tags() {}

bool VFSNode::isFile() const { return kind == Kind::File; }

bool VFSNode::isDir()  const { return kind == Kind::Directory; }

std::ostream& operator<<(std::ostream& os, const VFSNode& n) {
    return os << n.name;
}

} // namespace vfs