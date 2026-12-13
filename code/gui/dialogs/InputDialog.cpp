#include "InputDialog.h"

namespace vfs_gui {

namespace {

constexpr wchar_t kClassName[] = L"VfsInputDialog";

struct Ctx {
    HWND hEdit = nullptr;
    bool ok = false;
    bool done = false;
    std::wstring* out = nullptr;
};

LRESULT CALLBACK dlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* ctx = reinterpret_cast<Ctx*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_NCCREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return TRUE;
        }
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            Ctx* c = reinterpret_cast<Ctx*>(cs->lpCreateParams);

            CreateWindowExW(0, L"STATIC", cs->lpszName,
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                12, 12, 360, 20,
                hwnd, nullptr, nullptr, nullptr);

            c->hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                12, 38, 360, 24,
                hwnd, nullptr, nullptr, nullptr);

            CreateWindowExW(0, L"BUTTON", L"OK",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                206, 74, 78, 26,
                hwnd, reinterpret_cast<HMENU>(1), nullptr, nullptr);

            CreateWindowExW(0, L"BUTTON", L"Cancel",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                294, 74, 78, 26,
                hwnd, reinterpret_cast<HMENU>(2), nullptr, nullptr);

            return 0;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            if (id == 1) {                          // OK
                wchar_t buf[512] = L"";
                GetWindowTextW(ctx->hEdit, buf, 512);
                *(ctx->out) = buf;
                ctx->ok = true;
                ctx->done = true;
                PostMessageW(hwnd, WM_NULL, 0, 0);
                return 0;
            }
            if (id == 2) {
                ctx->ok = false;
                ctx->done = true;
                PostMessageW(hwnd, WM_NULL, 0, 0);
                return 0;
            }
            return 0;
        }
        case WM_SYSCOMMAND: {
            if ((wParam & 0xFFF0) == SC_CLOSE) {
                ctx->ok = false;
                ctx->done = true;
                PostMessageW(hwnd, WM_NULL, 0, 0);
                return 0;
            }
            break;
        }
        case WM_CLOSE: {
            ctx->ok = false;
            ctx->done = true;
            PostMessageW(hwnd, WM_NULL, 0, 0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

bool InputDialog::show(HWND parent, const wchar_t* title, const wchar_t* prompt, const wchar_t* initial,
                       std::wstring& out) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = &dlgProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);

    Ctx ctx;
    ctx.out = &out;
    ctx.done = false;

    RECT parentRect{};
    GetWindowRect(parent, &parentRect);
    const int w = 400;
    const int h = 150;
    const int x = parentRect.left + (parentRect.right - parentRect.left - w) / 2;
    const int y = parentRect.top + (parentRect.bottom - parentRect.top - h) / 2;

    HWND hwnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        kClassName, title,
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, w, h,
        parent, nullptr, wc.hInstance,
        &ctx);

    if (!hwnd) return false;

    if (initial && *initial) SetWindowTextW(ctx.hEdit, initial);
    SendMessageW(ctx.hEdit, EM_SETSEL, 0, -1);

    EnableWindow(parent, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    SetFocus(ctx.hEdit);

    MSG msg{};
    while (!ctx.done && IsWindow(hwnd) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    EnableWindow(parent, TRUE);
    SetForegroundWindow(parent);
    if (IsWindow(hwnd)) {
        DestroyWindow(hwnd);
    }

    return ctx.ok;
}

} // namespace vfs_gui