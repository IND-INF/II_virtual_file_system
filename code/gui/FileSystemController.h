#ifndef VFS_GUI_FS_CONTROLLER_H
#define VFS_GUI_FS_CONTROLLER_H

#include <windows.h>
#include <commctrl.h>

#include "../vfs/FileSystem.h"

namespace vfs_gui {

class FileSystemController {
public:
    FileSystemController(vfs::FileSystem& fs, HWND hSidebar, HWND hContent, HWND hPreview);
    ~FileSystemController();

    FileSystemController(const FileSystemController&) = delete;
    FileSystemController& operator=(const FileSystemController&) = delete;

    void initialLoad();

    void onSidebarSelect(HTREEITEM item, LPARAM pathPtr);
    void onContentActivate(int index);

    void onBack();
    void onForward();
    void onUp();
    void onRefresh();

    std::wstring currentPathW() const;
    
    const vfs::VFSNode* selectedNode() const;
    std::string selectedAbsolutePath() const;

    void showSearchResults(const my::Array<std::string>& paths, const std::string& query, int mode);
    void clearSearch();

    bool isSearchMode() const;

private:
    vfs::FileSystem& fs_;
    HWND hSidebar_;
    HWND hContent_;
    HWND hPreview_;

    my::Array<std::string> back_;
    my::Array<std::string> forward_;
    std::string current_;

    my::Array<std::wstring*> sidebarPaths_;
    my::Array<vfs::VFSNode> contentEntries_;
    my::Array<std::string> searchPaths_;
    bool searchMode_ = false;
    std::string lastSearchQuery_;
    int lastSearchMode_ = 0;

    void fillContentList();

    void navigate(const std::string& path);
    void refreshSidebar();
    void refreshContent();
    void refreshPreview(const vfs::VFSNode& n);
    void clearSidebarPaths();
    void syncSidebarSelection();

    static std::wstring toW(const std::string& s);
    static std::string  toA(const std::wstring& w);
};

} // namespace vfs_gui

#endif // VFS_GUI_FS_CONTROLLER_H