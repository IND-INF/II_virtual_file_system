#ifndef VFS_FILE_SYSTEM_H
#define VFS_FILE_SYSTEM_H

#include "FileTree.h"
#include "SearchIndex.h"

namespace vfs {

class FileSystem {
public:
    explicit FileSystem(std::uint64_t arity = 64);
    ~FileSystem();

    FileSystem(const FileSystem&) = delete;
    FileSystem& operator=(const FileSystem&) = delete;

    void cd(const std::string& path);
    std::string pwd() const;
    my::Array<VFSNode> ls(const std::string& path = "") const;

    void mkdir(const std::string& path, const my::Array<std::string>& tags = my::Array<std::string>());
    void attach(const std::string& realPath, const std::string& virtualPath,
                const my::Array<std::string>& tags = my::Array<std::string>());
    std::string read(const std::string& path) const;
    void rm(const std::string& path, bool recursive = false);
    void rename(const std::string& path, const std::string& newName);
    void move(const std::string& path, const std::string& newDirPath);
    void setTags(const std::string& path, const my::Array<std::string>& tags);

    my::Array<std::string> find(const std::string& name) const;
    my::Array<std::string> findPrefix(const std::string& prefix) const;
    my::Array<std::string> findByTag(const std::string& tag) const;

    void printTree(std::ostream& os) const;
    const FileTree& tree() const { return *tree_; }

private:
    FileTree* tree_;
    SearchIndex index_;

    void registerCreated(const std::string& path, const my::Array<std::string>& tags);
};

} // namespace vfs

#endif // VFS_FILE_SYSTEM_H