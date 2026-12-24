#include "FileSystemController.h"

#include <filesystem>

namespace vfs_gui {

namespace {

std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

std::string wideToUtf8(const std::wstring& w) {
    if (w.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr);
    return s;
}

}

FileSystemController::FileSystemController(vfs::FileSystem& fs, HWND hSidebar, HWND hContent, HWND hPreview)
    : fs_(fs), hSidebar_(hSidebar), hContent_(hContent), hPreview_(hPreview) {}

FileSystemController::~FileSystemController() {
    clearSidebarPaths();
}

std::wstring FileSystemController::toW(const std::string& s) const {
    return utf8ToWide(s);
}

std::string FileSystemController::toA(const std::wstring& w) const {
    return wideToUtf8(w);
}

std::wstring FileSystemController::currentPathW() const {
    return toW(current_.empty() ? fs_.pwd() : current_);
}

const vfs::VFSNode* FileSystemController::selectedNode() const {
    const int idx = ListView_GetNextItem(hContent_, -1, LVNI_SELECTED);
    if (idx < 0) return nullptr;
    const std::uint64_t i = static_cast<std::uint64_t>(idx);
    if (i >= contentEntries_.size()) return nullptr;
    return &contentEntries_[i];
}

std::string FileSystemController::selectedAbsolutePath() const {
    const int idx = ListView_GetNextItem(hContent_, -1, LVNI_SELECTED);
    if (idx < 0) return std::string();
    const std::uint64_t i = static_cast<std::uint64_t>(idx);
    if (i >= contentEntries_.size()) return std::string();

    if (searchMode_) {
        if (i >= searchPaths_.size()) return std::string();
        return searchPaths_[i];
    }
    const std::string& name = contentEntries_[i].name;
    const std::string pwd = fs_.pwd();
    return (pwd == "/" ? "" : pwd) + "/" + name;
}

void FileSystemController::showSearchResults(const my::Array<std::string>& paths, const std::string& query, int mode) {
    searchMode_ = true;
    lastSearchQuery_ = query;
    lastSearchMode_ = mode;

    SendMessageW(hContent_, WM_SETREDRAW, FALSE, 0);
    contentEntries_.clear();
    searchPaths_.clear();

    for (std::uint64_t i = 0; i < paths.size(); ++i) {
        try {
            const vfs::VFSNode n = fs_.tree().get(paths[i]);
            contentEntries_.push_back(n);
            searchPaths_.push_back(paths[i]);
        } catch (...) {}
    }
    fillContentList();

    SendMessageW(hContent_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hContent_, nullptr, TRUE);
}

void FileSystemController::clearSearch() {
    if (!searchMode_) return;
    lastSearchQuery_.clear();
    lastSearchMode_ = 0;
    refreshContent();
}

bool FileSystemController::isSearchMode() const {
    return searchMode_;
}

void FileSystemController::initialLoad() {
    current_ = fs_.pwd();
    refreshSidebar();
    refreshContent();
    SetWindowTextW(hPreview_, L"");
}

void FileSystemController::onRefresh() {
    if (searchMode_ && !lastSearchQuery_.empty()) {
        my::Array<std::string> paths;
        try {
            if (lastSearchMode_ == 0)      paths = fs_.find(lastSearchQuery_);
            else if (lastSearchMode_ == 1) paths = fs_.findPrefix(lastSearchQuery_);
            else                           paths = fs_.findByTag(lastSearchQuery_);
        } catch (...) {
            return;
        }
        showSearchResults(paths, lastSearchQuery_, lastSearchMode_);
        return;
    }
    refreshSidebar();
    refreshContent();
}

void FileSystemController::fillContentList() {
    ListView_DeleteAllItems(hContent_);

    if (ListView_GetHeader(hContent_) != nullptr &&
        Header_GetItemCount(ListView_GetHeader(hContent_)) == 0) {
        struct { const wchar_t* name; int width; } cols[] = {
            { L"Name", 420 }, { L"Size", 100 }, { L"Tags", 260 }
        };
        for (int i = 0; i < 3; ++i) {
            LVCOLUMNW c{};
            c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            c.pszText = const_cast<LPWSTR>(cols[i].name);
            c.cx = cols[i].width;
            c.iSubItem = i;
            ListView_InsertColumn(hContent_, i, &c);
        }
    }

    for (std::uint64_t i = 0; i < contentEntries_.size(); ++i) {
        const vfs::VFSNode& n = contentEntries_[i];

        std::wstring display;
        display += n.isDir() ? L"\U0001F4C1 " : L"\U0001F4C4 ";
        if (searchMode_ && i < searchPaths_.size()) {
            display += toW(searchPaths_[i]);
        } else {
            display += toW(n.name);
        }

        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<LPWSTR>(display.c_str());
        item.lParam = static_cast<LPARAM>(i);
        ListView_InsertItem(hContent_, &item);

        std::wstring sizeStr;
        if (n.isFile()) {
            std::error_code ec;
            const auto sz = std::filesystem::file_size(toW(n.realPath), ec);
            if (ec) sizeStr = L"<missing>";
            else    sizeStr = std::to_wstring(sz) + L" B";
        } else {
            sizeStr = L"<dir>";
        }
        ListView_SetItemText(hContent_, static_cast<int>(i), 1, const_cast<LPWSTR>(sizeStr.c_str()));

        std::wstring tagsStr;
        for (std::uint64_t t = 0; t < n.tags.size(); ++t) {
            if (t > 0) tagsStr += L", ";
            tagsStr += toW(n.tags[t]);
        }
        ListView_SetItemText(hContent_, static_cast<int>(i), 2, const_cast<LPWSTR>(tagsStr.c_str()));
    }
}

void FileSystemController::navigate(const std::string& path) {
    if (path == current_) return;
    try {
        fs_.cd(path);
    } catch (...) {
        return;
    }
    back_.push_back(current_);
    current_ = fs_.pwd();
    forward_.clear();
    refreshContent();
    syncSidebarSelection(); 
    SetWindowTextW(hPreview_, L"");
}

void FileSystemController::onSidebarSelect(HTREEITEM, LPARAM pathPtr) {
    if (pathPtr == 0) return;
    auto* wpath = reinterpret_cast<std::wstring*>(pathPtr);
    navigate(toA(*wpath));
}

void FileSystemController::onContentActivate(int index) {
    if (index < 0) return;
    const std::uint64_t i = static_cast<std::uint64_t>(index);
    if (i >= contentEntries_.size()) return;

    if (searchMode_) {
        if (i >= searchPaths_.size()) return;
        const std::string& abs = searchPaths_[i];
        const std::size_t slash = abs.find_last_of('/');
        const std::string parent =
            (slash == 0 || slash == std::string::npos)
                ? "/" : abs.substr(0, slash);
        try { fs_.cd(parent); } catch (...) { return; }
        current_ = fs_.pwd();
        refreshContent();
        syncSidebarSelection(); 
        SetWindowTextW(hPreview_, L"");
        return;
    }

    const vfs::VFSNode& n = contentEntries_[i];
    if (n.isDir()) {
        navigate(n.name.empty() ? "/" : n.name);
    } else {
        refreshPreview(n);
    }
}

void FileSystemController::onBack() {
    if (back_.size() == 0) return;
    forward_.push_back(current_);
    const std::string prev = back_.back();
    back_.pop_back();
    try { fs_.cd(prev); } catch (...) { return; }
    current_ = fs_.pwd();
    refreshContent();
    syncSidebarSelection(); 
    SetWindowTextW(hPreview_, L"");
}

void FileSystemController::onForward() {
    if (forward_.size() == 0) return;
    back_.push_back(current_);
    const std::string next = forward_.back();
    forward_.pop_back();
    try { fs_.cd(next); } catch (...) { return; }
    current_ = fs_.pwd();
    refreshContent();
    syncSidebarSelection(); 
    SetWindowTextW(hPreview_, L"");
}

void FileSystemController::onUp() {
    if (current_ == "/") return;
    try {
        const std::string parent = fs_.tree().parentPath(current_);
        navigate(parent);
    } catch (...) {
        navigate("/");
    }
}

void FileSystemController::clearSidebarPaths() {
    for (std::uint64_t i = 0; i < sidebarPaths_.size(); ++i) {
        delete sidebarPaths_[i];
    }
    sidebarPaths_.clear();
}

void FileSystemController::syncSidebarSelection() {
    HTREEITEM root = TreeView_GetRoot(hSidebar_);
    if (!root) return;

    HTREEITEM found = nullptr;
    struct Frame { HTREEITEM item; };
    my::Array<HTREEITEM> queue;
    queue.push_back(root);
    std::uint64_t head = 0;
    while (head < queue.size()) {
        HTREEITEM cur = queue[head++];
        TVITEMW tvi{};
        tvi.mask = TVIF_PARAM | TVIF_HANDLE;
        tvi.hItem = cur;
        if (TreeView_GetItem(hSidebar_, &tvi)) {
            auto* wpath = reinterpret_cast<std::wstring*>(tvi.lParam);
            if (wpath && toA(*wpath) == current_) {
                found = cur;
                break;
            }
        }
        HTREEITEM child = TreeView_GetChild(hSidebar_, cur);
        while (child) {
            queue.push_back(child);
            child = TreeView_GetNextSibling(hSidebar_, child);
        }
    }
    if (found) {
        TreeView_SelectItem(hSidebar_, found);
        TreeView_EnsureVisible(hSidebar_, found);
    }
}

void FileSystemController::refreshSidebar() {
    SendMessageW(hSidebar_, WM_SETREDRAW, FALSE, 0);

    TreeView_DeleteAllItems(hSidebar_);
    clearSidebarPaths();

    my::Array<std::string> paths;
    try {
        paths = fs_.tree().subtreePaths("/");
    } catch (...) {
        return;
    }

    my::HashMap<std::string, HTREEITEM> itemOf;

    for (std::uint64_t i = 0; i < paths.size(); ++i) {
        const std::string& p = paths[i];
        bool isDir = false;
        try { isDir = fs_.tree().isDirectory(p); } catch (...) { continue; }
        if (!isDir) continue;

        HTREEITEM parentItem = TVI_ROOT;
        if (p != "/") {
            const std::size_t slash = p.find_last_of('/');
            const std::string parent = (slash == 0) ? "/" : p.substr(0, slash);
            if (itemOf.has(parent)) parentItem = itemOf.at(parent);
        }

        std::wstring label;
        if (p == "/") label = L"/";
        else {
            const std::size_t slash = p.find_last_of('/');
            label = toW(slash == std::string::npos ? p : p.substr(slash + 1));
        }

        auto* wpath = new std::wstring(toW(p));
        sidebarPaths_.push_back(wpath);

        TVINSERTSTRUCTW ins{};
        ins.hParent = parentItem;
        ins.hInsertAfter = TVI_LAST;
        ins.item.mask = TVIF_TEXT | TVIF_PARAM;
        ins.item.pszText = const_cast<LPWSTR>(label.c_str());
        ins.item.lParam = reinterpret_cast<LPARAM>(wpath);

        HTREEITEM h = TreeView_InsertItem(hSidebar_, &ins);
        if (h) itemOf.put(p, h);
    }

    for (std::uint64_t i = 0; i < paths.size(); ++i) {
        if (itemOf.has(paths[i])) TreeView_Expand(hSidebar_, itemOf.at(paths[i]), TVE_EXPAND);
    }
    
    SendMessageW(hSidebar_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hSidebar_, nullptr, TRUE);
}

void FileSystemController::refreshContent() {
    searchMode_ = false;
    searchPaths_.clear();

    SendMessageW(hContent_, WM_SETREDRAW, FALSE, 0);
    contentEntries_.clear();

    try {
        contentEntries_ = fs_.ls("");
    } catch (...) {
        SendMessageW(hContent_, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(hContent_, nullptr, TRUE);
        return;
    }

    fillContentList();

    SendMessageW(hContent_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hContent_, nullptr, TRUE);
}

void FileSystemController::refreshPreview(const vfs::VFSNode& n) {
    if (!n.isFile()) {
        SetWindowTextW(hPreview_, L"");
        return;
    }

    std::wstring text;
    text += L"Virtual: " + toW(n.name) + L"\r\n";
    text += L"Physical: " + toW(n.realPath) + L"\r\n";

    std::error_code ec;
    const auto sz = std::filesystem::file_size(toW(n.realPath), ec);
    if (ec) {
        text += L"Status: PHYSICAL FILE MISSING\r\n";
        SetWindowTextW(hPreview_, text.c_str());
        return;
    }
    text += L"Size: " + std::to_wstring(sz) + L" bytes\r\n";

    constexpr std::uintmax_t kMaxPreview = 256 * 1024;
    if (sz > kMaxPreview) {
        text += L"(content not shown — file too large for preview)";
        SetWindowTextW(hPreview_, text.c_str());
        return;
    }

    try {
        const std::string abs = fs_.tree().absolutePath(n.name);
        text += L"----\r\n";
        text += toW(fs_.read(abs));
    } catch (const std::exception& e) {
        text += L"Cannot read: ";
        text += toW(e.what());
    }
    SetWindowTextW(hPreview_, text.c_str());
}

} // namespace vfs_gui