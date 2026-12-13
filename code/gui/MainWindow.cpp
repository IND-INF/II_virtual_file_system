#include "MainWindow.h"
#include "FileSystemController.h"
#include "dialogs/InputDialog.h"

#include "resources/resource.h"

#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>

namespace vfs_gui {

namespace {

constexpr int kToolbarH = 92;
constexpr int kStatusH  = 22;
constexpr int kSplitW   = 4;
constexpr int kBtnW     = 28;
constexpr int kRowH     = 24;

HWND createButton(HWND parent, HINSTANCE hInst, int id, const wchar_t* text, int x, int y, int w, int h) {
    return CreateWindowExW(
        0, L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, w, h, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        hInst, nullptr);
}

}

MainWindow::MainWindow(HINSTANCE hInst) : hInst_(hInst) {}

MainWindow::~MainWindow() {}

bool MainWindow::create(int nCmdShow) {
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = &MainWindow::wndProcStatic;
    wc.hInstance     = hInst_;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"VfsMainWindow";
    wc.hIcon         = LoadIconW(hInst_, MAKEINTRESOURCEW(IDI_APP));
    wc.hIconSm       = wc.hIcon;
    if (!RegisterClassExW(&wc)) return false;

    hwnd_ = CreateWindowExW(
        0, L"VfsMainWindow", L"VFS",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 700,
        nullptr, nullptr, hInst_, this);
    if (!hwnd_) return false;

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
    return true;
}

LRESULT CALLBACK MainWindow::wndProcStatic(HWND hwnd, UINT msg,
                                            WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto* self = reinterpret_cast<MainWindow*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self) {
        self->hwnd_ = hwnd;
        return self->wndProc(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT MainWindow::wndProc(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:    onCreate(); return 0;
        case WM_SIZE:      onSize(LOWORD(lParam), HIWORD(lParam)); return 0;
        case WM_DESTROY:   onDestroy(); return 0;
        case WM_COMMAND:   onCommand(wParam); return 0;
        case WM_NOTIFY:    onNotify(lParam); return 0;
        case WM_MOUSEMOVE: onMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)); return 0;
        case WM_LBUTTONUP: onLButtonUp(); return 0;
        case WM_SETCURSOR: onSetCursor(reinterpret_cast<HWND>(wParam)); return TRUE;
    }
    return DefWindowProcW(hwnd_, msg, wParam, lParam);
}

void MainWindow::onCreate() {
    const int row1Y = 4;
    const int row2Y = 4 + kRowH + 4;
    const int row3Y = 4 + 2 * (kRowH + 4);
    const int btnH  = kRowH;
    const int step  = kBtnW + 4;

    hBack_    = createButton(hwnd_, hInst_, ID_BACK,    L"\u2190", 4,          row1Y, kBtnW, btnH);
    hForward_ = createButton(hwnd_, hInst_, ID_FORWARD, L"\u2192", 4 + step,   row1Y, kBtnW, btnH);
    hUp_      = createButton(hwnd_, hInst_, ID_UP,      L"\u2191", 4 + step*2, row1Y, kBtnW, btnH);
    hRefresh_ = createButton(hwnd_, hInst_, ID_REFRESH, L"\u27F3", 4 + step*3, row1Y, kBtnW, btnH);

    const int actionsX = 4 + step*4 + 12;
    hAttach_    = createButton(hwnd_, hInst_, ID_ATTACH,     L"+ Attach", actionsX,       row1Y, 86, btnH);
    hNewFolder_ = createButton(hwnd_, hInst_, ID_NEW_FOLDER, L"+ Folder", actionsX + 90,  row1Y, 80, btnH);
    hRename_    = createButton(hwnd_, hInst_, ID_RENAME,     L"Rename",   actionsX + 174, row1Y, 70, btnH);
    hMove_      = createButton(hwnd_, hInst_, ID_MOVE,       L"Move",     actionsX + 248, row1Y, 60, btnH);
    hDelete_    = createButton(hwnd_, hInst_, ID_DELETE,     L"Delete",   actionsX + 312, row1Y, 70, btnH);
    hEditTags_  = createButton(hwnd_, hInst_, ID_EDIT_TAGS,  L"Tags",     actionsX + 386, row1Y, 60, btnH);

    hBreadcrumb_ = CreateWindowExW(
        0, L"STATIC", L"/",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | WS_BORDER,
        4, row2Y, 400, btnH, hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BREADCRUMB)),
        hInst_, nullptr);

    CreateWindowExW(0, L"STATIC", L"Find:",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        4, row3Y, 40, btnH, hwnd_, nullptr, hInst_, nullptr);

    hSearchEdit_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        48, row3Y, 260, btnH, hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SEARCH_EDIT)),
        hInst_, nullptr);

    hSearchMode_ = CreateWindowExW(
        0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        316, row3Y, 120, 120, hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SEARCH_MODE)),
        hInst_, nullptr);
    SendMessageW(hSearchMode_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Name"));
    SendMessageW(hSearchMode_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Prefix"));
    SendMessageW(hSearchMode_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Tag"));
    SendMessageW(hSearchMode_, CB_SETCURSEL, 0, 0);

    hSearchGo_    = createButton(hwnd_, hInst_, ID_SEARCH_GO,    L"Find",  444, row3Y, 60, btnH);
    hClearSearch_ = createButton(hwnd_, hInst_, ID_CLEAR_SEARCH, L"Clear", 510, row3Y, 60, btnH);

    hSidebar_ = CreateWindowExW(
        0, WC_TREEVIEWW, L"",
        WS_CHILD | WS_VISIBLE | TVS_HASLINES | TVS_HASBUTTONS | TVS_LINESATROOT,
        0, 0, 0, 0, hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SIDEBAR)),
        hInst_, nullptr);

    hContent_ = CreateWindowExW(
        0, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 0, 0, hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_CONTENT)),
        hInst_, nullptr);
    ListView_SetExtendedListViewStyle(hContent_,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

    hPreview_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
        0, 0, 0, 0, hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_PREVIEW)),
        hInst_, nullptr);

    hSplit1_ = CreateWindowExW(0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_NOTIFY,
        0, 0, 0, 0, hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SPLIT1)),
        hInst_, nullptr);
    hSplit2_ = CreateWindowExW(0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_NOTIFY,
        0, 0, 0, 0, hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SPLIT2)),
        hInst_, nullptr);

    hStatus_ = CreateWindowExW(0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | WS_BORDER,
        0, 0, 0, 0, hwnd_, nullptr, hInst_, nullptr);

    fs_ = new vfs::FileSystem(64);
    ctrl_ = new FileSystemController(*fs_, hSidebar_, hContent_, hPreview_);
    ctrl_->initialLoad();
    updateBreadcrumb();
}

void MainWindow::onSize(int w, int h) {
    layoutChildren(w, h);
}

void MainWindow::layoutChildren(int w, int h) {
    if (w <= 0 || h <= 0) return;

    const int minPanel = 120;
    if (cxSidebar_ < minPanel) cxSidebar_ = minPanel;
    if (cxPreview_ < minPanel) cxPreview_ = minPanel;
    if (cxSidebar_ + cxPreview_ + 2 * kSplitW > w - minPanel) {
        cxPreview_ = w - minPanel - 2 * kSplitW - cxSidebar_;
        if (cxPreview_ < minPanel) cxPreview_ = minPanel;
    }

    if (hBreadcrumb_) {
        SetWindowPos(hBreadcrumb_, nullptr, 4, 4 + kRowH + 4, w - 8, kRowH,
                     SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
    }

    const int top = kToolbarH;
    const int panelH = h - kToolbarH - kStatusH;
    const int x1 = cxSidebar_;
    const int x2 = w - cxPreview_ - kSplitW;

    const UINT flags = SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW;

    SetWindowPos(hSidebar_, nullptr, 0, top, cxSidebar_, panelH, flags);
    SetWindowPos(hSplit1_,  nullptr, x1, top, kSplitW, panelH, flags);
    SetWindowPos(hContent_, nullptr, x1 + kSplitW, top, (x2 - x1 - kSplitW), panelH, flags);
    SetWindowPos(hSplit2_,  nullptr, x2, top, kSplitW, panelH, flags);
    SetWindowPos(hPreview_, nullptr, x2 + kSplitW, top, cxPreview_, panelH, flags);
    SetWindowPos(hStatus_,  nullptr, 0, h - kStatusH, w, kStatusH, flags);

    InvalidateRect(hSidebar_, nullptr, TRUE);
    InvalidateRect(hContent_, nullptr, TRUE);
    InvalidateRect(hPreview_, nullptr, TRUE);
    InvalidateRect(hStatus_,  nullptr, TRUE);
}

void MainWindow::onDestroy() {
    delete ctrl_; ctrl_ = nullptr;
    delete fs_;   fs_   = nullptr;
    PostQuitMessage(0);
}

void MainWindow::onCommand(WPARAM wParam) {
    try {
        const int id = LOWORD(wParam);
        if (id == ID_SPLIT1) { dragging_ = 1; SetCapture(hwnd_); return; }
        if (id == ID_SPLIT2) { dragging_ = 2; SetCapture(hwnd_); return; }
        if (!ctrl_) return;

        switch (id) {
            case ID_BACK:       ctrl_->onBack();    updateBreadcrumb(); break;
            case ID_FORWARD:    ctrl_->onForward(); updateBreadcrumb(); break;
            case ID_UP:         ctrl_->onUp();      updateBreadcrumb(); break;
            case ID_REFRESH:    ctrl_->onRefresh(); updateBreadcrumb(); break;
            case ID_ATTACH:     onAttachFile();     updateBreadcrumb(); break;
            case ID_NEW_FOLDER: onNewFolder();      updateBreadcrumb(); break;
            case ID_RENAME:     onRename();         updateBreadcrumb(); break;
            case ID_MOVE:       onMove();           updateBreadcrumb(); break;
            case ID_DELETE:     onDelete();         updateBreadcrumb(); break;
            case ID_EDIT_TAGS:  onEditTags();       updateBreadcrumb(); break;
            case ID_SEARCH_GO:    onSearch();       break;
            case ID_CLEAR_SEARCH: onClearSearch();  updateBreadcrumb(); break;
        }
    } catch (const std::exception& e) {
        showError(L"Unexpected error", e);
    }
}

void MainWindow::onNotify(LPARAM lParam) {
    try {
        auto* hdr = reinterpret_cast<NMHDR*>(lParam);
        if (!hdr || !ctrl_) return;

        if (hdr->hwndFrom == hSidebar_ && hdr->code == TVN_SELCHANGEDW) {
            auto* tv = reinterpret_cast<NMTREEVIEWW*>(lParam);
            ctrl_->onSidebarSelect(tv->itemNew.hItem, tv->itemNew.lParam);
            updateBreadcrumb();
        } else if (hdr->hwndFrom == hContent_ && hdr->code == NM_DBLCLK) {
            auto* nm = reinterpret_cast<NMITEMACTIVATE*>(lParam);
            if (nm->iItem >= 0) {
                ctrl_->onContentActivate(nm->iItem);
                updateBreadcrumb();
            }
        }
    } catch (const std::exception& e) {
        showError(L"Unexpected error", e);
    }
}

void MainWindow::onMouseMove(int x, int) {
    if (dragging_ == 0 || GetCapture() != hwnd_) return;

    if (dragging_ == 1) {
        if (x == cxSidebar_) return;
        cxSidebar_ = x;
    } else if (dragging_ == 2) {
        RECT rc{}; GetClientRect(hwnd_, &rc);
        const int newPreview = rc.right - x - kSplitW;
        if (newPreview == cxPreview_) return;
        cxPreview_ = newPreview;
    } else {
        return;
    }

    RECT rc{}; GetClientRect(hwnd_, &rc);
    layoutChildren(rc.right, rc.bottom);
}

void MainWindow::onLButtonUp() {
    if (dragging_ != 0) {
        dragging_ = 0;
        ReleaseCapture();
    }
}

void MainWindow::onSetCursor(HWND) {
    const POINT pt = [] {
        POINT p{};
        GetCursorPos(&p);
        return p;
    }();
    POINT client = pt;
    ScreenToClient(hwnd_, &client);

    if (dragging_ == 1 || dragging_ == 2) {
        SetCursor(LoadCursorW(nullptr, IDC_SIZEWE));
        return;
    }

    RECT rc{};
    GetClientRect(hwnd_, &rc);
    const int x1 = cxSidebar_;
    const int x2 = rc.right - cxPreview_ - kSplitW;

    if ((client.x >= x1 && client.x < x1 + kSplitW) ||
        (client.x >= x2 && client.x < x2 + kSplitW)) {
        SetCursor(LoadCursorW(nullptr, IDC_SIZEWE));
        return;
    }
    SetCursor(LoadCursorW(nullptr, IDC_ARROW));
}

void MainWindow::onAttachFile() {
    wchar_t buf[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner   = hwnd_;
    ofn.lpstrFile   = buf;
    ofn.nMaxFile    = MAX_PATH;
    ofn.lpstrFilter = L"All files\0*.*\0";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return;

    const std::wstring wReal(buf);
    const int need = WideCharToMultiByte(CP_UTF8, 0, wReal.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string real(static_cast<std::size_t>(need) - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wReal.c_str(), -1, &real[0], need, nullptr, nullptr);

    const std::size_t slash = real.find_last_of("\\/");
    const std::string name = (slash == std::string::npos) ? real : real.substr(slash + 1);

    try {
        fs_->attach(real, name);
        ctrl_->onRefresh();
    } catch (const std::exception& e) {
        showError(L"Attach failed", e);
    }
}

void MainWindow::onNewFolder() {
    std::wstring name;
    if (!InputDialog::show(hwnd_, L"New Folder", L"Folder name:", L"", name)) {
        return;
    }
    if (name.empty()) {
        return;
    }

    const int need = WideCharToMultiByte(CP_UTF8, 0, name.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string aName(static_cast<std::size_t>(need) - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, name.c_str(), -1, &aName[0], need, nullptr, nullptr);

    try {
        fs_->mkdir(aName);
        ctrl_->onRefresh();
    } catch (const std::exception& e) {
        showError(L"mkdir failed", e);
    }
}

void MainWindow::onRename() {
    const vfs::VFSNode* sel = ctrl_->selectedNode();
    if (!sel) {
        MessageBoxW(hwnd_, L"Nothing selected.", L"Rename", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const std::string absPath = ctrl_->selectedAbsolutePath();
    const std::string oldName = sel->name;

    const int need0 = MultiByteToWideChar(CP_UTF8, 0, oldName.c_str(), -1, nullptr, 0);
    std::wstring wOld(static_cast<std::size_t>(need0) - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, oldName.c_str(), -1, &wOld[0], need0);

    std::wstring wNew;
    if (!InputDialog::show(hwnd_, L"Rename", L"New name:", wOld.c_str(), wNew)) {
        return;
    }
    if (wNew.empty()) {
        return;
    }

    const int need = WideCharToMultiByte(CP_UTF8, 0, wNew.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string newName(static_cast<std::size_t>(need) - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wNew.c_str(), -1, &newName[0], need, nullptr, nullptr);

    try {
        fs_->rename(absPath, newName);
        ctrl_->onRefresh();
    } catch (const std::exception& e) {
        showError(L"Rename failed", e);
    }
}

void MainWindow::onMove() {
    const vfs::VFSNode* sel = ctrl_->selectedNode();
    if (!sel) {
        MessageBoxW(hwnd_, L"Nothing selected.", L"Move", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const std::string absPath = ctrl_->selectedAbsolutePath();
    const std::string oldName = sel->name;

    std::wstring wDest;
    if (!InputDialog::show(hwnd_, L"Move", L"Destination path (relative or absolute):", L"", wDest)) {
        return;
    }

    const int need = WideCharToMultiByte(CP_UTF8, 0, wDest.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string dest(static_cast<std::size_t>(need) - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wDest.c_str(), -1, &dest[0], need, nullptr, nullptr);

    try {
        fs_->move(absPath, dest);
        ctrl_->onRefresh();
    } catch (const std::exception& e) {
        showError(L"Move failed", e);
    }
}

void MainWindow::onDelete() {
    const vfs::VFSNode* sel = ctrl_->selectedNode();
    if (!sel) {
        MessageBoxW(hwnd_, L"Nothing selected.", L"Delete", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const std::string absPath = ctrl_->selectedAbsolutePath();
    const std::string name = sel->name;

    if (MessageBoxW(hwnd_, L"Remove from virtual filesystem?\n" L"(The physical file on disk is NOT deleted.)",
                    L"Delete", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    try {
        fs_->rm(absPath, false);
    } catch (const nary_tree::InvalidFormatException&) {
        if (MessageBoxW(hwnd_, L"Directory is not empty. Delete recursively?", L"Delete",
                        MB_YESNO | MB_ICONWARNING) != IDYES) {
            return;
        }
        try {
            fs_->rm(absPath, true);
        } catch (const std::exception& e) {
            showError(L"Delete failed", e);
        }
    } catch (const std::exception& e) {
        showError(L"Delete failed", e);
        return;
    }
    ctrl_->onRefresh();
}

void MainWindow::onEditTags() {
    const vfs::VFSNode* sel = ctrl_->selectedNode();
    if (!sel) {
        MessageBoxW(hwnd_, L"Nothing selected.", L"Tags", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const std::string absPath = ctrl_->selectedAbsolutePath();
    const std::string name = sel->name;

    std::string csvOld;
    for (std::size_t i = 0; i < sel->tags.size(); ++i) {
        if (i > 0) csvOld += ",";
        csvOld += sel->tags[i];
    }

    auto toW = [](const std::string& s) {
        if (s.empty()) return std::wstring();
        const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        std::wstring w(static_cast<std::size_t>(n) - 1, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
        return w;
    };
    auto toA = [](const std::wstring& w) {
        if (w.empty()) return std::string();
        const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string s(static_cast<std::size_t>(n) - 1, '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
        return s;
    };

    const std::wstring wOld = toW(csvOld);
    std::wstring wNew;
    if (!InputDialog::show(hwnd_, L"Tags", L"Comma-separated tags (empty = no tags):", wOld.c_str(), wNew)) {
        return;
    }

    const std::string csvNew = toA(wNew);
    my::Array<std::string> tags;
    std::string tok;
    for (std::size_t i = 0; i < csvNew.size(); ++i) {
        const char c = csvNew[i];
        if (c == ',') {
            if (!tok.empty()) { tags.push_back(tok); tok.clear(); }
        } else if (c != ' ' && c != '\t') {
            tok += c;
        }
    }
    if (!tok.empty()) tags.push_back(tok);

    try {
        fs_->setTags(absPath, tags);
        ctrl_->onRefresh();
    } catch (const std::exception& e) {
        showError(L"Tags failed", e);
    }
}

void MainWindow::onSearch() {
    if (!ctrl_) return;

    wchar_t buf[256] = L"";
    GetWindowTextW(hSearchEdit_, buf, 256);
    if (!*buf) {
        MessageBoxW(hwnd_, L"Enter search query.", L"Search", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const std::wstring wq(buf);
    const int need = WideCharToMultiByte(CP_UTF8, 0, wq.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string q(static_cast<std::size_t>(need) - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wq.c_str(), -1, &q[0], need, nullptr, nullptr);

    const int mode = static_cast<int>(SendMessageW(hSearchMode_, CB_GETCURSEL, 0, 0));

    try {
        my::Array<std::string> paths;
        if (mode == 0)      paths = fs_->find(q);
        else if (mode == 1) paths = fs_->findPrefix(q);
        else                paths = fs_->findByTag(q);

        ctrl_->showSearchResults(paths, q, mode);
        if (hStatus_) {
            std::wstring s = L"Search: " + std::to_wstring(paths.size()) + L" result(s)";
            SetWindowTextW(hStatus_, s.c_str());
        }
    } catch (const std::exception& e) {
        showError(L"Search failed", e);
    }
}

void MainWindow::onClearSearch() {
    if (!ctrl_) return;
    ctrl_->clearSearch();
    SetWindowTextW(hSearchEdit_, L"");
}

void MainWindow::updateBreadcrumb() {
    if (!hBreadcrumb_ || !ctrl_) return;
    SetWindowTextW(hBreadcrumb_, ctrl_->currentPathW().c_str());
    if (hStatus_ && !ctrl_->isSearchMode()) {
        SetWindowTextW(hStatus_, ctrl_->currentPathW().c_str());
    }
}

void MainWindow::showError(const wchar_t* title, const std::exception& e) {
    const std::string what = e.what();
    const int need = MultiByteToWideChar(CP_UTF8, 0, what.c_str(), -1, nullptr, 0);
    std::wstring wWhat(static_cast<std::size_t>(need) - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, what.c_str(), -1, &wWhat[0], need);
    MessageBoxW(hwnd_, wWhat.c_str(), title, MB_OK | MB_ICONERROR);
}

} // namespace vfs_gui