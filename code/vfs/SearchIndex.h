#ifndef VFS_SEARCH_INDEX_H
#define VFS_SEARCH_INDEX_H

#include "VFSNode.h"
#include "../containers/HashMap.h"

namespace vfs {

class SearchIndex {
public:
    void clear();

    void add(const std::string& fullPath, const VFSNode& node);
    void remove(const std::string& fullPath);
    void removeSubtree(const my::Array<std::string>& paths);

    my::Array<std::string> byName(const std::string& name) const;
    my::Array<std::string> byPrefix(const std::string& prefix) const;
    my::Array<std::string> byTag(const std::string& tag) const;

    std::size_t size() const;

private:
    using Index = my::HashMap<std::string, my::Array<std::string>>;

    Index byName_;
    Index byTag_;
    Index pathToTags_;
    
    static void appendTo(Index& index, const std::string& key, const std::string& value);

    static void removeFromIndex(Index& index, const std::string& key, const std::string& path);
};

} // namespace vfs

#endif // VFS_SEARCH_INDEX_H