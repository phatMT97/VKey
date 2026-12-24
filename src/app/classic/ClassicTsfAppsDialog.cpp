// VKey Classic — TSF Apps Dialog Implementation
// SPDX-License-Identifier: GPL-3.0-only

#include "ClassicTsfAppsDialog.h"
#include "ClassicModal.h"
#include "core/config/ConfigManager.h"
#include "core/CrashLog.h"
#include "app/helpers/AppHelpers.h"
#include "app/helpers/ImportModePrompt.h"
#include "core/PathUtil.h"
#include "core/Strings.h"

#include <windowsx.h>
#include <algorithm>
#include <exception>
#include <sstream>
#include <fstream>

namespace NextKey::Classic {

// Control IDs
enum {
    IDC_LIST_APPS = 3101,
    IDC_COMBO_RUNNING,
    IDC_BTN_ADD,
    IDC_BTN_PICK,
    IDC_BTN_DELETE,
    IDC_BTN_IMPORT,
    IDC_BTN_EXPORT,
};

// ════════════════════════════════════════════════════════════
// Public entry point
// ════════════════════════════════════════════════════════════

bool ClassicTsfAppsDialog::Show(HINSTANCE hInstance, HWND parent, bool forceLightTheme) {
    ClassicTsfAppsDialog dlg;
    if (!dlg.Init(hInstance, parent, forceLightTheme)) return false;

    RunModalLoop(dlg.hwnd_, parent);
    return dlg.modified_;
}

// ════════════════════════════════════════════════════════════
// Initialization
// ════════════════════════════════════════════════════════════

bool ClassicTsfAppsDialog::Init(HINSTANCE hInstance, HWND parent, bool forceLightTheme) {
    hInstance_ = hInstance;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.cbWndExtra = sizeof(void*);
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kClassName;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(101));
    wc.hIconSm = wc.hIcon;
    RegisterClassExW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    hwnd_ = CreateWindowExW(WS_EX_TOPMOST, kClassName, Localized(L"Danh sách app dùng TSF", L"TSF Apps"),
        style, CW_USEDEFAULT, CW_USEDEFAULT, 400, 300,
        parent, nullptr, hInstance, this);
    if (!hwnd_) return false;

    // DPI
    dpi_ = Classic::GetWindowDpi(hwnd_);

    // Resize + center
    int w = Dpi(kWidth), h = Dpi(kHeight);
    RECT rc = {0, 0, w, h};
    AdjustWindowRectEx(&rc, style, FALSE, WS_EX_TOPMOST);
    int aw = rc.right - rc.left, ah = rc.bottom - rc.top;
    POINT pt = NextKey::GetCenteredPos(hwnd_, aw, ah);
    SetWindowPos(hwnd_, nullptr, pt.x, pt.y, aw, ah, SWP_NOZORDER);

    theme_.Init(hwnd_, forceLightTheme);
    theme_.ApplyWindowAttributes(hwnd_);

    LoadData();
    CreateControls();
    PopulateList();

    // Apply theme + font
    EnumChildWindows(hwnd_, [](HWND h, LPARAM lp) -> BOOL {
        auto* self = reinterpret_cast<ClassicTsfAppsDialog*>(lp);
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(self->theme_.Fonts().body), TRUE);
        return TRUE;
    }, reinterpret_cast<LPARAM>(this));
    theme_.ThemeAllChildren(hwnd_);

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    return true;
}

// ════════════════════════════════════════════════════════════
// Controls
// ════════════════════════════════════════════════════════════

void ClassicTsfAppsDialog::CreateControls() {
    int x = Dpi(kPadding), y = Dpi(kPadding);
    int cw = Dpi(kWidth - kPadding * 2);
    int btnH = Dpi(kBtnHeight);
    int gap = Dpi(kBtnGap);

    // ListView
    int listH = Dpi(200);
    listView_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER,
        x, y, cw, listH, hwnd_, reinterpret_cast<HMENU>(IDC_LIST_APPS), hInstance_, nullptr);
    ListView_SetExtendedListViewStyle(listView_, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);

    LVCOLUMNW col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.pszText = const_cast<wchar_t*>(S(StringId::APP_LIST_COLUMN));
    col.cx = cw - Dpi(24);
    ListView_InsertColumn(listView_, 0, &col);
    y += listH + gap;

    // Row: combo running apps + add from list + pick window
    int comboW = cw - Dpi(60 + 80) - gap * 2;
    comboRunning_ = CreateWindowExW(0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | WS_VSCROLL | WS_TABSTOP,
        x, y, comboW, Dpi(200), hwnd_, reinterpret_cast<HMENU>(IDC_COMBO_RUNNING), hInstance_, nullptr);

    // Populate running apps
    auto running = GetRunningApps();
    for (auto& app : running) {
        ComboBox_AddString(comboRunning_, app.c_str());
    }

    btnAdd_ = CreateWindowExW(0, L"BUTTON", S(StringId::BUTTON_ADD),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        x + comboW + gap, y, Dpi(60), btnH,
        hwnd_, reinterpret_cast<HMENU>(IDC_BTN_ADD), hInstance_, nullptr);

    btnPick_ = CreateWindowExW(0, L"BUTTON", S(StringId::BUTTON_PICK_WINDOW),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        x + comboW + Dpi(60) + gap * 2, y, Dpi(80), btnH,
        hwnd_, reinterpret_cast<HMENU>(IDC_BTN_PICK), hInstance_, nullptr);
    y += btnH + gap * 2;

    // Action buttons row
    int abw = (cw - gap * 2) / 3;
    btnDelete_ = CreateWindowExW(0, L"BUTTON", S(StringId::BUTTON_DELETE),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        x, y, abw, btnH, hwnd_, reinterpret_cast<HMENU>(IDC_BTN_DELETE), hInstance_, nullptr);
    btnImport_ = CreateWindowExW(0, L"BUTTON", S(StringId::BUTTON_IMPORT_FILE),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        x + abw + gap, y, abw, btnH, hwnd_, reinterpret_cast<HMENU>(IDC_BTN_IMPORT), hInstance_, nullptr);
    btnExport_ = CreateWindowExW(0, L"BUTTON", S(StringId::BUTTON_EXPORT_FILE),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        x + (abw + gap) * 2, y, abw, btnH, hwnd_, reinterpret_cast<HMENU>(IDC_BTN_EXPORT), hInstance_, nullptr);
    y += btnH + gap * 2;
}

void ClassicTsfAppsDialog::PopulateList() {
    ListView_DeleteAllItems(listView_);
    for (size_t i = 0; i < appList_.size(); ++i) {
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<wchar_t*>(appList_[i].c_str());
        ListView_InsertItem(listView_, &item);
    }
}

// ════════════════════════════════════════════════════════════
// Actions
// ════════════════════════════════════════════════════════════

void ClassicTsfAppsDialog::AddApp(const std::wstring& name) {
    if (name.empty()) return;

    // #209: normalize a pasted/typed full path to its exe basename (the classifier
    // compares the basename) so native apps — Taskmgr.exe, Windows Search, etc. —
    // can be added by pasting their path into the editable box. No-op for a plain name.
    std::wstring lower = ToLowerAscii(PathBasename(name));

    // Block VKey itself — adding the host process to its own TSF whitelist is meaningless
    if (lower == L"vkey.exe" || lower == L"vkeylite.exe" || lower == L"vkeyclassic.exe") {
        MessageBoxW(hwnd_, S(StringId::TSF_CANNOT_SELF), S(StringId::ERROR_TITLE),
            MB_ICONWARNING);
        return;
    }

    // Dedup
    for (auto& existing : appList_) {
        if (existing == lower) return;
    }

    appList_.push_back(lower);
    std::sort(appList_.begin(), appList_.end());
    PopulateList();
    SaveData();
}

void ClassicTsfAppsDialog::DeleteSelected() {
    int sel = ListView_GetNextItem(listView_, -1, LVNI_SELECTED);
    if (sel < 0 || sel >= static_cast<int>(appList_.size())) return;

    appList_.erase(appList_.begin() + sel);
    PopulateList();
    SaveData();
}

void ClassicTsfAppsDialog::ImportFromFile() {
    auto path = OpenFileDialog(hwnd_,
        L"Text Files (*.txt)\0*.txt\0All Files\0*.*\0",
        S(StringId::APP_LIST_IMPORT_TITLE));
    if (path.empty()) return;

    const ImportMode mode = AskImportMode(hwnd_);
    if (mode == ImportMode::Cancel) return;

    std::ifstream file(path);
    if (!file.is_open()) {
        MessageBoxW(hwnd_, L"Không thể mở file.", L"Lỗi", MB_ICONERROR);
        return;
    }

    if (mode == ImportMode::Replace) appList_.clear();

    ParseConfigLines(file, [&](const std::string& line) {
        std::wstring lower = ToLowerAscii(Utf8ToWide(line));
        if (lower.empty()) return;
        bool dup = false;
        for (auto& e : appList_) { if (e == lower) { dup = true; break; } }
        if (!dup) appList_.push_back(lower);
    });

    std::sort(appList_.begin(), appList_.end());
    PopulateList();
    SaveData();
}

void ClassicTsfAppsDialog::ExportToFile() {
    auto path = SaveFileDialog(hwnd_,
        L"Text Files (*.txt)\0*.txt\0",
        S(StringId::APP_LIST_EXPORT_TITLE), L"txt");
    if (path.empty()) return;

    std::ofstream file(path);
    if (!file.is_open()) {
        MessageBoxW(hwnd_, S(StringId::EXPORT_FILE_WRITE_FAILED), S(StringId::ERROR_TITLE), MB_ICONERROR);
        return;
    }

    file << ";VKey TSF Apps\n";
    auto sorted = appList_;
    std::sort(sorted.begin(), sorted.end());
    for (auto& app : sorted) {
        file << WideToUtf8(app) << "\n";
    }
}

void ClassicTsfAppsDialog::OnPickWindow() {
    picker_.Start(hwnd_, [this](const std::wstring& exeName) {
        SetWindowTextW(comboRunning_, exeName.c_str());
    });
}

// ════════════════════════════════════════════════════════════
// Data I/O
// ════════════════════════════════════════════════════════════

void ClassicTsfAppsDialog::LoadData() {
    appList_ = ConfigManager::LoadTsfApps(ConfigManager::GetConfigPath());
}

void ClassicTsfAppsDialog::SaveData() {
    modified_ = true;
    (void)ConfigManager::SaveTsfApps(ConfigManager::GetConfigPath(), appList_);
    SignalConfigChange();
}

// ════════════════════════════════════════════════════════════
// Helpers
// ════════════════════════════════════════════════════════════

int ClassicTsfAppsDialog::Dpi(int value) const noexcept {
    return Classic::DpiScale(value, dpi_);
}

// ════════════════════════════════════════════════════════════
// Window procedure
// ════════════════════════════════════════════════════════════

LRESULT CALLBACK ClassicTsfAppsDialog::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) try {
    ClassicTsfAppsDialog* self = nullptr;

    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = reinterpret_cast<ClassicTsfAppsDialog*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<ClassicTsfAppsDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (!self) return DefWindowProcW(hwnd, msg, wParam, lParam);

    // Window picker intercepts
    if (self->picker_.HandleMessage(msg, wParam)) return 0;

    switch (msg) {
        case WM_COMMAND: {
            UINT id = LOWORD(wParam);

            switch (id) {
                case IDC_BTN_ADD: {
                    wchar_t buf[256] = {};
                    GetWindowTextW(self->comboRunning_, buf, 256);
                    self->AddApp(buf);
                    SetWindowTextW(self->comboRunning_, L"");
                    SetFocus(self->comboRunning_);
                    return 0;
                }
                case IDC_BTN_PICK:
                    self->OnPickWindow();
                    return 0;
                case IDC_BTN_DELETE:
                    self->DeleteSelected();
                    return 0;
                case IDC_BTN_IMPORT:
                    self->ImportFromFile();
                    return 0;
                case IDC_BTN_EXPORT:
                    self->ExportToFile();
                    return 0;
            }
            break;
        }

        case WM_ERASEBKGND: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, self->theme_.BrushBackground());
            return 1;
        }

        case WM_CTLCOLORSTATIC:
            return reinterpret_cast<LRESULT>(self->theme_.OnCtlColorStatic(
                reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));

        case WM_CTLCOLOREDIT:
            return reinterpret_cast<LRESULT>(self->theme_.OnCtlColorEdit(
                reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));

        case WM_CTLCOLORLISTBOX:
            return reinterpret_cast<LRESULT>(self->theme_.OnCtlColorListBox(
                reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));

        case WM_CTLCOLORBTN:
            return reinterpret_cast<LRESULT>(self->theme_.OnCtlColorBtn(
                reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));

        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            self->theme_.Destroy();
            self->hwnd_ = nullptr;
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
} catch (const std::exception& e) {
    NextKey::CrashLog(L"ClassicTsfAppsDialog::WndProc", e.what());
    return DefWindowProcW(hwnd, msg, wParam, lParam);
} catch (...) {
    NextKey::CrashLog(L"ClassicTsfAppsDialog::WndProc", "(non-std exception)");
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

}  // namespace NextKey::Classic
