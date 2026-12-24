#ifndef VFS_GUI_MAIN_WINDOW_H
#define VFS_GUI_MAIN_WINDOW_H

#include <windows.h>
#include <exception>

namespace vfs { class FileSystem; }
namespace vfs_gui { class FileSystemController; }

namespace vfs_gui {
    
LRESULT CALLBACK mainWndProc(HWND, UINT, WPARAM, LPARAM);

class MainWindow {
public:
    explicit MainWindow(HINSTANCE hInst);
    ~MainWindow();

    bool create(int nCmdShow);
    HWND hwnd() const { return hwnd_; }

private:
    friend LRESULT CALLBACK mainWndProc(HWND, UINT, WPARAM, LPARAM);

    LRESULT wndProc(UINT msg, WPARAM wParam, LPARAM lParam);

    void onCreate();
    void onSize(int w, int h);
    void onDestroy();
    void onCommand(WPARAM wParam);
    void onNotify(LPARAM lParam);
    void onMouseMove(int x, int y);
    void onLButtonUp();
    void onSetCursor(HWND hwndCursor);

    void onAttachFile();
    void onNewFolder();
    void onRename();
    void onMove();
    void onDelete();
    void onEditTags();
    void onSearch();
    void onClearSearch();

    void layoutChildren(int w, int h);
    void updateBreadcrumb();
    void showError(const wchar_t* title, const std::exception& e);

    HINSTANCE hInst_;
    HWND hwnd_;

    HWND hBack_ = nullptr;
    HWND hForward_ = nullptr;
    HWND hUp_ = nullptr;
    HWND hRefresh_ = nullptr;

    HWND hAttach_ = nullptr;
    HWND hNewFolder_ = nullptr;
    HWND hRename_ = nullptr;
    HWND hMove_ = nullptr;
    HWND hDelete_ = nullptr;
    HWND hEditTags_ = nullptr;
    HWND hSearchEdit_ = nullptr;
    HWND hSearchMode_ = nullptr;
    HWND hSearchGo_   = nullptr;
    HWND hClearSearch_ = nullptr;

    HWND hBreadcrumb_ = nullptr;
    HWND hSidebar_ = nullptr;
    HWND hContent_ = nullptr;
    HWND hPreview_ = nullptr;
    HWND hSplit1_ = nullptr;
    HWND hSplit2_ = nullptr;
    HWND hStatus_ = nullptr;

    int cxSidebar_ = 220;
    int cxPreview_ = 320;
    int dragging_ = 0;

    vfs::FileSystem* fs_ = nullptr;
    FileSystemController* ctrl_ = nullptr;
};

} // namespace vfs_gui

#endif // VFS_GUI_MAIN_WINDOW_H