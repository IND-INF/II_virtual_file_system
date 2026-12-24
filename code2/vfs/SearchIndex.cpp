#include "SearchIndex.h"
#include "PathUtils.h"
#include "../containers/HashSet.h"

namespace vfs {

void SearchIndex::appendTo(Index& index, const std::string& key, const std::string& value) {
    if (index.has(key)) {
        index.at(key).push_back(value);
    } else {
        my::Array<std::string> arr;
        arr.push_back(value);
        index.put(key, arr);
    }
}

void SearchIndex::clear() {
    byName_.clear();
    byTag_.clear();
    pathToTags_.clear();
}

void SearchIndex::add(const std::string& fullPath, const VFSNode& node) {
    if (node.name.empty()) return;

    if (pathToTags_.has(fullPath)) return;

    appendTo(byName_, node.name, fullPath);

    my::Array<std::string> uniqueTags;
    my::HashSet<std::string> seen;
    for (std::uint64_t i = 0; i < node.tags.size(); ++i) {
        const std::string& tag = node.tags[i];
        if (seen.has(tag)) continue;
        seen.add(tag);
        uniqueTags.push_back(tag);
        appendTo(byTag_, tag, fullPath);
    }
    
    pathToTags_.put(fullPath, uniqueTags);
}

void SearchIndex::remove(const std::string& fullPath) {
    if (!pathToTags_.has(fullPath)) return;

    const my::Array<std::string> parts = path::split(fullPath);
    if (!parts.empty()) {
        removeFromIndex(byName_, parts.back(), fullPath);
    }

    const my::Array<std::string> tags = pathToTags_.at(fullPath);
    for (std::uint64_t i = 0; i < tags.size(); ++i) {
        removeFromIndex(byTag_, tags[i], fullPath);
    }

    pathToTags_.remove(fullPath);
}

void SearchIndex::removeSubtree(const my::Array<std::string>& paths) {
    if (paths.size() == 0) return;

    my::HashSet<std::string> toRemove;
    for (std::uint64_t i = 0; i < paths.size(); ++i) {
        toRemove.add(paths[i]);
    }

    my::HashSet<std::string> affectedTags;
    for (std::uint64_t i = 0; i < paths.size(); ++i) {
        if (!pathToTags_.has(paths[i])) continue;
        const my::Array<std::string> tags = pathToTags_.at(paths[i]);
        for (std::uint64_t j = 0; j < tags.size(); ++j) {
            affectedTags.add(tags[j]);
        }
    }

    const my::Array<std::string> tags = affectedTags.toArray();
    for (std::uint64_t t = 0; t < tags.size(); ++t) {
        const std::string& tag = tags[t];
        if (!byTag_.has(tag)) continue;

        my::Array<std::string>& arr = byTag_.at(tag);
        std::uint64_t write = 0;
        for (std::uint64_t read = 0; read < arr.size(); ++read) {
            if (!toRemove.has(arr[read])) {
                arr[write++] = arr[read];
            }
        }
        arr.pop_back(arr.size() - write);

        if (arr.empty()) byTag_.remove(tag);
    }

    my::HashSet<std::string> affectedNames;
    for (std::uint64_t i = 0; i < paths.size(); ++i) {
        const my::Array<std::string> parts = path::split(paths[i]);
        if (!parts.empty()) affectedNames.add(parts.back());
    }

    const my::Array<std::string> names = affectedNames.toArray();
    for (std::uint64_t n = 0; n < names.size(); ++n) {
        const std::string& name = names[n];
        if (!byName_.has(name)) continue;

        my::Array<std::string>& arr = byName_.at(name);
        std::uint64_t write = 0;
        for (std::uint64_t read = 0; read < arr.size(); ++read) {
            if (!toRemove.has(arr[read])) {
                arr[write++] = arr[read];
            }
        }
        arr.pop_back(arr.size() - write);

        if (arr.empty()) byName_.remove(name);
    }

    for (std::uint64_t i = 0; i < paths.size(); ++i) {
        pathToTags_.remove(paths[i]);
    }
}

my::Array<std::string> SearchIndex::byName(const std::string& name) const {
    if (byName_.has(name)) {
        return byName_.at(name);
    }
    return my::Array<std::string>();
}

my::Array<std::string> SearchIndex::byPrefix(const std::string& prefix) const {
    my::Array<std::string> out;
    const my::Array<std::string> names = byName_.keys();
    for (std::uint64_t i = 0; i < names.size(); ++i) {
        const std::string& name = names[i];
        if (name.size() < prefix.size()) continue;
        if (name.substr(0, prefix.size()) != prefix) continue;

        const my::Array<std::string>& paths = byName_.at(name);
        for (std::uint64_t j = 0; j < paths.size(); ++j) {
            out.push_back(paths[j]);
        }
    }
    return out;
}

my::Array<std::string> SearchIndex::byTag(const std::string& tag) const {
    if (byTag_.has(tag)) {
        return byTag_.at(tag);
    }
    return my::Array<std::string>();
}

std::uint64_t SearchIndex::size() const {
    return pathToTags_.size();
}

void SearchIndex::removeFromIndex(Index& index, const std::string& key, const std::string& path) {
    if (!index.has(key)) return;
    my::Array<std::string>& arr = index.at(key);

    for (std::uint64_t i = 0; i < arr.size(); ++i) {
        if (arr[i] == path) {
            for (std::uint64_t j = i; j + 1 < arr.size(); ++j) {
                arr[j] = arr[j + 1];
            }
            arr.pop_back();
            break;
        }
    }

    if (arr.empty()) {
        index.remove(key);
    }
}

} // namespace vfs