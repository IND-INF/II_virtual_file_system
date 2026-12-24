#ifndef VFS_FILE_TREE_H
#define VFS_FILE_TREE_H

#include "../nary_tree/NaryTree.h"
#include "VFSNode.h"

namespace vfs {

class FileTree : public nary_tree::NaryTree<VFSNode> {
public:
    explicit FileTree(std::uint64_t arity);

    void cd(const std::string& path);

    std::string pwd() const;

    bool exists(const std::string& path) const;
    bool isDirectory(const std::string& path) const;

    VFSNode get(const std::string& path) const;
    my::Array<VFSNode> ls(const std::string& path = "") const;
    std::string parentPath(const std::string& path) const;
    my::Array<std::string> subtreePaths(const std::string& path) const;
    std::string absolutePath(const std::string& path) const;
    void setNode(const std::string& path, const VFSNode& newNode);
    
    void mkdir(const std::string& path);
    void attach(const std::string& realPath, const std::string& virtualPath);
    std::string read(const std::string& path) const;
    void rename(const std::string& path, const std::string& newName);
    void move(const std::string& path, const std::string& newDirPath);
    void rm(const std::string& path, bool recursive = false);

    void printTree(std::ostream& os) const;

private:
    my::Array<Node*> path_;

    Node* currentNode() const;
    my::Array<std::string> currentSegments() const;

    Node* resolveNode(const std::string& path) const;
    Node* resolveNodeWithPath(const std::string& path, my::Array<Node*>& outPath) const;
    Node* resolveParent(const std::string& path, std::string& childName) const;

    Node* findChildByName(Node* parent, const std::string& name) const;
    std::uint64_t findFreeSlot(Node* parent) const;

    void collectSubtreePaths(Node* node, const std::string& fullPath, my::Array<std::string>& out) const;

    void detachIfInPath(Node* removed);

    void createEntry(const std::string& path, VFSNode::Kind kind, const std::string& realPath);

    void printTreeRec(Node* node, const std::string& prefix, std::ostream& os) const;
};

} // namespace vfs

#endif // VFS_FILE_TREE_H