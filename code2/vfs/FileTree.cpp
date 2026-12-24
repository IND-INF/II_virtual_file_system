#include "FileTree.h"
#include "PathUtils.h"

#include <fstream>
#include <sstream>

namespace vfs {

FileTree::FileTree(std::uint64_t arity) : NaryTree<VFSNode>(arity) {
    insertRoot(VFSNode(VFSNode::Kind::Directory, ""));
    path_.push_back(root_);
}

FileTree::Node* FileTree::currentNode() const {
    return path_.back();
}

my::Array<std::string> FileTree::currentSegments() const {
    my::Array<std::string> segs;
    for (std::uint64_t i = 1; i < path_.size(); ++i) {
        segs.push_back(path_[i]->getValue().name);
    }
    return segs;
}

void FileTree::detachIfInPath(Node* removed) {
    for (std::uint64_t i = 0; i < path_.size(); ++i) {
        if (path_[i] == removed) {
            while (path_.size() > i) {
                path_.pop_back();
            }
            return;
        }
    }
}

FileTree::Node* FileTree::findChildByName(Node* parent, const std::string& name) const {
    for (std::uint64_t i = 0; i < n_; ++i) {
        Node* child = parent->getChild(i);
        if (child != nullptr && child->getValue().name == name) {
            return child;
        }
    }
    return nullptr;
}

std::uint64_t FileTree::findFreeSlot(Node* parent) const {
    for (std::uint64_t i = 0; i < n_; ++i) {
        if (parent->getChild(i) == nullptr) {
            return i;
        }
    }
    throw nary_tree::ChildIndexException(n_, n_);
}

FileTree::Node* FileTree::resolveNodeWithPath(const std::string& path, my::Array<Node*>& outPath) const {
    outPath.clear();
    outPath.push_back(root_);

    const my::Array<std::string> parts = path::normalize(currentSegments(), path);

    Node* node = root_;
    for (std::uint64_t i = 0; i < parts.size(); ++i) {
        Node* child = findChildByName(node, parts[i]);
        if (child == nullptr) {
            my::Array<std::string> prefix;
            for (std::uint64_t j = 0; j <= i; ++j) prefix.push_back(parts[j]);
            throw nary_tree::NodeNotFoundException("no such file or directory: " + path::join(prefix));
        }
        outPath.push_back(child);
        node = child;
    }
    return node;
}

FileTree::Node* FileTree::resolveNode(const std::string& path) const {
    my::Array<Node*> ignored;
    return resolveNodeWithPath(path, ignored);
}

FileTree::Node* FileTree::resolveParent(const std::string& path, std::string& childName) const {
    my::Array<std::string> parts = path::normalize(currentSegments(), path);
    if (parts.empty()) {
        throw nary_tree::NaryTreeException("cannot operate on the root itself");
    }
    childName = parts.back();
    parts.pop_back();

    Node* parent = root_;
    for (std::uint64_t i = 0; i < parts.size(); ++i) {
        Node* child = findChildByName(parent, parts[i]);
        if (child == nullptr) {
            my::Array<std::string> prefix;
            for (std::uint64_t j = 0; j <= i; ++j) prefix.push_back(parts[j]);
            throw nary_tree::NodeNotFoundException("no such directory: " + path::join(prefix));
        }
        parent = child;
    }
    return parent;
}

void FileTree::cd(const std::string& path) {
    my::Array<Node*> newPath;
    Node* target = resolveNodeWithPath(path, newPath);
    if (!target->getValue().isDir()) {
        throw nary_tree::InvalidFormatException("not a directory: " + path);
    }
    path_ = newPath;
}

std::string FileTree::pwd() const {
    return path::join(currentSegments());
}

bool FileTree::exists(const std::string& path) const {
    try {
        resolveNode(path);
        return true;
    } catch (const nary_tree::NaryTreeException&) {
        return false;
    }
}

bool FileTree::isDirectory(const std::string& path) const {
    return resolveNode(path)->getValue().isDir();
}

VFSNode FileTree::get(const std::string& path) const {
    return resolveNode(path)->getValue();
}

my::Array<VFSNode> FileTree::ls(const std::string& path) const {
    Node* node = resolveNode(path.empty() ? "." : path);
    if (!node->getValue().isDir()) {
        throw nary_tree::InvalidFormatException("not a directory: " + path);
    }
    my::Array<VFSNode> result;
    for (std::uint64_t i = 0; i < n_; ++i) {
        Node* child = node->getChild(i);
        if (child != nullptr) {
            result.push_back(child->getValue());
        }
    }
    return result;
}

std::string FileTree::parentPath(const std::string& path) const {
    my::Array<std::string> parts = path::normalize(currentSegments(), path);
    if (parts.empty()) {
        throw nary_tree::NaryTreeException("root has no parent");
    }
    parts.pop_back();
    return path::join(parts);
}

my::Array<std::string> FileTree::subtreePaths(const std::string& path) const {
    Node* node = resolveNode(path);
    const my::Array<std::string> parts = path::normalize(currentSegments(), path);
    const std::string start = path::join(parts);

    my::Array<std::string> out;
    collectSubtreePaths(node, start, out);
    return out;
}

void FileTree::collectSubtreePaths(Node* node, const std::string& fullPath, my::Array<std::string>& out) const {
    out.push_back(fullPath);
    for (std::uint64_t i = 0; i < n_; ++i) {
        Node* child = node->getChild(i);
        if (child == nullptr) continue;
        const std::string childPath = (fullPath == "/" ? "" : fullPath) + "/" + child->getValue().name;
        collectSubtreePaths(child, childPath, out);
    }
}

std::string FileTree::absolutePath(const std::string& path) const {
    return path::join(path::normalize(currentSegments(), path));
}

void FileTree::setNode(const std::string& path, const VFSNode& newNode) {
    Node* node = resolveNode(path);
    if (node->getValue().isDir() != newNode.isDir()) {
        throw nary_tree::InvalidFormatException("cannot change node kind: " + path);
    }
    node->setValue(newNode);
}

void FileTree::createEntry(const std::string& path, VFSNode::Kind kind, const std::string& realPath) {
    std::string childName;
    Node* parent = resolveParent(path, childName);
    if (!parent->getValue().isDir()) {
        throw nary_tree::InvalidFormatException("parent is not a directory: " + path);
    }
    if (findChildByName(parent, childName) != nullptr) {
        throw nary_tree::NaryTreeException("already exists: " + path);
    }
    const std::uint64_t slot = findFreeSlot(parent);
    parent->setChild(slot, new Node(VFSNode(kind, childName, realPath), n_));
}

void FileTree::mkdir(const std::string& path) {
    createEntry(path, VFSNode::Kind::Directory, "");
}

void FileTree::attach(const std::string& realPath, const std::string& virtualPath) {
    std::ifstream probe(realPath, std::ios::binary);
    if (!probe) {
        throw nary_tree::NaryTreeException("physical file does not exist: " + realPath);
    }
    createEntry(virtualPath, VFSNode::Kind::File, realPath);
}

std::string FileTree::read(const std::string& path) const {
    const VFSNode n = resolveNode(path)->getValue();
    if (!n.isFile()) {
        throw nary_tree::InvalidFormatException("not a regular file: " + path);
    }
    std::ifstream in(n.realPath, std::ios::binary);
    if (!in) {
        throw nary_tree::NaryTreeException("cannot read physical file: " + n.realPath);
    }
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

void FileTree::rename(const std::string& path, const std::string& newName) {
    if (newName.empty() || newName == "." || newName == ".." || newName.find('/') != std::string::npos
                    || newName.find('\\') != std::string::npos) {
        throw nary_tree::InvalidFormatException("invalid name: \"" + newName + "\"");
    }

    std::string oldName;
    Node* parent = resolveParent(path, oldName);
    Node* node = findChildByName(parent, oldName);
    if (node == nullptr) {
        throw nary_tree::NodeNotFoundException("no such file or directory: " + path);
    }
    if (newName == oldName) return;
    if (findChildByName(parent, newName) != nullptr) {
        throw nary_tree::NaryTreeException("already exists: " + newName);
    }

    VFSNode updated = node->getValue();
    updated.name = newName;
    node->setValue(updated);
}

void FileTree::move(const std::string& path, const std::string& newDirPath) {
    std::string childName;
    Node* oldParent = resolveParent(path, childName);
    Node* node = findChildByName(oldParent, childName);
    if (node == nullptr) {
        throw nary_tree::NodeNotFoundException("no such file or directory: " + path);
    }

    my::Array<Node*> newParentPath;
    Node* newParent = resolveNodeWithPath(newDirPath, newParentPath);
    if (!newParent->getValue().isDir()) {
        throw nary_tree::InvalidFormatException("destination is not a directory: " + newDirPath);
    }
    for (std::uint64_t i = 0; i < newParentPath.size(); ++i) {
        if (newParentPath[i] == node) {
            throw nary_tree::NaryTreeException("cannot move directory into its own subtree");
        }
    }
    if (findChildByName(newParent, childName) != nullptr) {
        throw nary_tree::NaryTreeException("target already has entry: " + childName);
    }

    const std::uint64_t newSlot = findFreeSlot(newParent);

    std::uint64_t oldSlot = n_;
    for (std::uint64_t i = 0; i < n_; ++i) {
        if (oldParent->getChild(i) == node) { oldSlot = i; break; }
    }
    if (oldSlot == n_) {
        throw nary_tree::NaryTreeException("internal: parent lost child");
    }

    oldParent->setChild(oldSlot, nullptr);
    newParent->setChild(newSlot, node);

    for (std::uint64_t i = 0; i < path_.size(); ++i) {
        if (path_[i] != node) continue;

        my::Array<Node*> newPath;
        for (std::uint64_t j = 0; j < newParentPath.size(); ++j) {
            newPath.push_back(newParentPath[j]);
        }
        for (std::uint64_t j = i; j < path_.size(); ++j) {
            newPath.push_back(path_[j]);
        }
        path_ = newPath;
        return;
    }
}

void FileTree::rm(const std::string& path, bool recursive) {
    my::Array<std::string> parts = path::normalize(currentSegments(), path);
    if (parts.empty()) {
        throw nary_tree::NaryTreeException("cannot remove root");
    }
    const std::string childName = parts.back();
    parts.pop_back();

    Node* parent = root_;
    for (std::uint64_t i = 0; i < parts.size(); ++i) {
        Node* child = findChildByName(parent, parts[i]);
        if (child == nullptr) {
            throw nary_tree::NodeNotFoundException("no such file or directory: " + path);
        }
        parent = child;
    }

    Node* node = findChildByName(parent, childName);
    if (node == nullptr) {
        throw nary_tree::NodeNotFoundException("no such file or directory: " + path);
    }

    if (node->getValue().isDir() && !recursive) {
        for (std::uint64_t i = 0; i < n_; ++i) {
            if (node->getChild(i) != nullptr) {
                throw nary_tree::InvalidFormatException("directory not empty: " + path);
            }
        }
    }

    detachIfInPath(node);

    for (std::uint64_t i = 0; i < n_; ++i) {
        if (parent->getChild(i) == node) {
            deleteSubtree(node);
            parent->setChild(i, nullptr);
            return;
        }
    }

    throw nary_tree::NaryTreeException("internal: inconsistent tree state");
}

void FileTree::printTree(std::ostream& os) const {
    if (root_ == nullptr) return;
    os << "/\n";
    printTreeRec(root_, "", os);
}

void FileTree::printTreeRec(Node* node, const std::string& prefix, std::ostream& os) const {
    std::uint64_t lastIdx = 0;
    bool hasAny = false;
    for (std::uint64_t i = 0; i < n_; ++i) {
        if (node->getChild(i) != nullptr) {
            lastIdx = i;
            hasAny = true;
        }
    }
    if (!hasAny) return;

    for (std::uint64_t i = 0; i < n_; ++i) {
        Node* child = node->getChild(i);
        if (child == nullptr) continue;
        const bool last = (i == lastIdx);

        os << prefix << (last ? "└── " : "├── ") << child->getValue().name << '\n';

        printTreeRec(child, prefix + (last ? "    " : "│   "), os);
    }
}

} // namespace vfs