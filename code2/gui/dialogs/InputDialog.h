#ifndef VFS_GUI_INPUT_DIALOG_H
#define VFS_GUI_INPUT_DIALOG_H

#include <windows.h>
#include <string>

namespace vfs_gui {

class InputDialog {
public:
    static bool show(HWND parent, const wchar_t* title, const wchar_t* prompt, const wchar_t* initial,
                     std::wstring& out);
};

} // namespace vfs_gui

#endif // VFS_GUI_INPUT_DIALOG_H