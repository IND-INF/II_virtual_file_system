#ifndef VFS_PATH_UTILS_H
#define VFS_PATH_UTILS_H

#include <string>
#include "../containers/Array.h"

namespace vfs {
    
namespace path {

my::Array<std::string> split(const std::string& p);

my::Array<std::string> normalize(const my::Array<std::string>& current, const std::string& input);

std::string join(const my::Array<std::string>& parts);

bool isAbsolute(const std::string& p);

} // namespace path

} // namespace vfs

#endif // VFS_PATH_UTILS_H