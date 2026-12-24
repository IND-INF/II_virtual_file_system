#include "FileSystem.h"
#include "PathUtils.h"

namespace vfs {

FileSystem::FileSystem(std::uint64_t arity) : tree_(new FileTree(arity)), index_() {}

FileSystem::~FileSystem() {
    delete tree_;
}

void FileSystem::cd(const std::string& path) {
    tree_->cd(path);
}

std::string FileSystem::pwd() const {
    return tree_->pwd();
}

my::Array<VFSNode> FileSystem::ls(const std::string& path) const {
    return tree_->ls(path);
}

void FileSystem::registerCreated(const std::string& path, const my::Array<std::string>& tags) {
    const std::string abs = tree_->absolutePath(path);

    VFSNode node = tree_->get(abs);
    node.tags = tags;
    tree_->setNode(abs, node);

    index_.add(abs, node);
}

void FileSystem::mkdir(const std::string& path, const my::Array<std::string>& tags) {
    tree_->mkdir(path);
    registerCreated(path, tags);
}

void FileSystem::attach(const std::string& realPath, const std::string& virtualPath,
                        const my::Array<std::string>& tags) {
    tree_->attach(realPath, virtualPath);
    registerCreated(virtualPath, tags);
}

std::string FileSystem::read(const std::string& path) const {
    return tree_->read(path);
}

void FileSystem::rm(const std::string& path, bool recursive) {
    const my::Array<std::string> paths = tree_->subtreePaths(path);

    tree_->rm(path, recursive);
    index_.removeSubtree(paths);
}

void FileSystem::rename(const std::string& path, const std::string& newName) {
    const std::string oldAbs = tree_->absolutePath(path);
    const std::string parentAbs = tree_->parentPath(oldAbs);
    const std::string newAbs = (parentAbs == "/" ? "" : parentAbs) + "/" + newName;

    const my::Array<std::string> oldPaths = tree_->subtreePaths(oldAbs);

    tree_->rename(path, newName);

    const my::Array<std::string> newPaths = tree_->subtreePaths(newAbs);

    for (std::uint64_t i = 0; i < oldPaths.size(); ++i) {
        index_.remove(oldPaths[i]);
    }
    for (std::uint64_t i = 0; i < newPaths.size(); ++i) {
        index_.add(newPaths[i], tree_->get(newPaths[i]));
    }
}

void FileSystem::move(const std::string& path, const std::string& newDirPath) {
    const std::string oldAbs = tree_->absolutePath(path);

    const my::Array<std::string> oldParts = path::split(oldAbs);
    if (oldParts.empty()) {
        throw nary_tree::NaryTreeException("cannot move root");
    }
    const std::string childName = oldParts.back();

    const std::string newParentAbs = tree_->absolutePath(newDirPath);
    const std::string newAbs = (newParentAbs == "/" ? "" : newParentAbs) + "/" + childName;

    const my::Array<std::string> oldPaths = tree_->subtreePaths(oldAbs);

    tree_->move(path, newDirPath);

    const my::Array<std::string> newPaths = tree_->subtreePaths(newAbs);

    for (std::uint64_t i = 0; i < oldPaths.size(); ++i) {
        index_.remove(oldPaths[i]);
    }
    for (std::uint64_t i = 0; i < newPaths.size(); ++i) {
        index_.add(newPaths[i], tree_->get(newPaths[i]));
    }
}

void FileSystem::setTags(const std::string& path, const my::Array<std::string>& tags) {
    const std::string abs = tree_->absolutePath(path);

    VFSNode node = tree_->get(abs);
    node.tags = tags;
    tree_->setNode(abs, node);

    index_.remove(abs);
    index_.add(abs, node);
}

my::Array<std::string> FileSystem::find(const std::string& name) const {
    return index_.byName(name);
}

my::Array<std::string> FileSystem::findPrefix(const std::string& prefix) const {
    return index_.byPrefix(prefix);
}

my::Array<std::string> FileSystem::findByTag(const std::string& tag) const {
    return index_.byTag(tag);
}

void FileSystem::printTree(std::ostream& os) const {
    tree_->printTree(os);
}

} // namespace vfs