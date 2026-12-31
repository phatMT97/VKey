// VKey - Setting Metadata Table
// Shared mapping for dual-UI (Sciter + Classic Win32) settings binding
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "core/config/TypingConfig.h"
#include "core/SystemConfig.h"

namespace NextKey {

/// What kind of control this setting maps to
enum class SettingType : uint8_t {
    Toggle,    // Checkbox (bool)
    Dropdown,  // Combo box (enum)
    Action     // Button (no backing field)
};

/// Which config struct owns this field
enum class SettingOwner : uint8_t {
    Typing,  // TypingConfig
    Hotkey,  // HotkeyConfig
    System,  // SystemConfig
    UI       // UI-only (no persistent field)
};

/// Metadata for one user-configurable setting
struct SettingMeta {
    const wchar_t* id;         // Sciter DOM id (e.g. L"spell-check")
    SettingType    type;        // Toggle, Dropdown, Action
    SettingOwner   owner;       // Typing, Hotkey, System, UI
    ptrdiff_t      offset;      // offsetof(OwnerStruct, field)
    const wchar_t* label;       // Vietnamese label
    const wchar_t* labelEn;     // English label
    const wchar_t* tooltip;     // Vietnamese tooltip (nullptr = none)
    const wchar_t* tooltipEn;   // English tooltip (nullptr = none)
    uint16_t       win32Id;     // IDC_ control ID (0 = no control)
    uint8_t        tab;         // 0=Cơ bản, 1=Phím tắt, 2=Hệ thống
    uint8_t        column;      // 0=left, 1=right
    // Dropdown items, null-terminated parallel arrays. nullptr for non-dropdowns.
    const wchar_t* const* itemsVi = nullptr;
    const wchar_t* const* itemsEn = nullptr;
    const wchar_t* parentId = nullptr;  // Non-null for an indented child toggle
};

// ── Dropdown item arrays (null-terminated) ─────────────────────────
inline constexpr const wchar_t* kIconStyleItemsVi[] = {
    L"Màu mặc định", L"Nền tối", L"Nền sáng", L"Tự chọn", L"Tự động", nullptr
};
inline constexpr const wchar_t* kIconStyleItemsEn[] = {
    L"Default color", L"Dark", L"Light", L"Custom", L"Auto", nullptr
};
inline constexpr const wchar_t* kStartupModeItemsVi[] = {
    L"Tiếng Việt", L"Tiếng Anh", nullptr
};
inline constexpr const wchar_t* kStartupModeItemsEn[] = {
    L"Vietnamese", L"English", nullptr
};
inline constexpr const wchar_t* kStartupDelayItemsVi[] = {
    L"0 giây", L"3 giây", L"5 giây", L"10 giây", L"15 giây", L"30 giây", L"60 giây", nullptr
};
inline constexpr const wchar_t* kStartupDelayItemsEn[] = {
    L"0 seconds", L"3 seconds", L"5 seconds", L"10 seconds", L"15 seconds", L"30 seconds", L"60 seconds", nullptr
};
inline constexpr uint8_t kStartupDelayValues[] = {
    0, 3, 5, 10, 15, 30, 60
};
// ── Helper macros to reduce verbosity ──────────────────────────────
// Master macro — every setting kind funnels through here.
#define NK_SETTING(type_, owner_, cfg, id, field, vi, en, tip, tipE, idc, tab, col, itemsV, itemsE) \
    { L##id, ::NextKey::SettingType::type_, ::NextKey::SettingOwner::owner_, \
      static_cast<ptrdiff_t>(offsetof(::NextKey::cfg, field)),                \
      L##vi, L##en, tip, tipE, idc, tab, col, itemsV, itemsE }

#define NK_TYPING(id, field, vi, en, tip, tipE, idc, tab, col) \
    NK_SETTING(Toggle, Typing, TypingConfig, id, field, vi, en, tip, tipE, idc, tab, col, nullptr, nullptr)

#define NK_TYPING_CHILD(id, field, vi, en, tip, tipE, idc, tab, col, parent) \
    { L##id, ::NextKey::SettingType::Toggle, ::NextKey::SettingOwner::Typing, \
      static_cast<ptrdiff_t>(offsetof(::NextKey::TypingConfig, field)),       \
      L##vi, L##en, tip, tipE, idc, tab, col, nullptr, nullptr, L##parent }

#define NK_HOTKEY(id, field, vi, en, tip, tipE, idc, tab, col) \
    NK_SETTING(Toggle, Hotkey, HotkeyConfig, id, field, vi, en, tip, tipE, idc, tab, col, nullptr, nullptr)

#define NK_SYSTEM(id, field, vi, en, tip, tipE, idc, tab, col) \
    NK_SETTING(Toggle, System, SystemConfig, id, field, vi, en, tip, tipE, idc, tab, col, nullptr, nullptr)

#define NK_DROPDOWN(id, field, vi, en, tip, tipE, idc, tab, col, itemsV, itemsE) \
    NK_SETTING(Dropdown, System, SystemConfig, id, field, vi, en, tip, tipE, idc, tab, col, itemsV, itemsE)

#define NK_TYPING_DROPDOWN(id, field, vi, en, tip, tipE, idc, tab, col, itemsV, itemsE) \
    NK_SETTING(Dropdown, Typing, TypingConfig, id, field, vi, en, tip, tipE, idc, tab, col, itemsV, itemsE)

#define NK_ACTION(id, vi, en, tip, tipE, idc, tab, col) \
    { L##id, ::NextKey::SettingType::Action, ::NextKey::SettingOwner::UI, \
      0, L##vi, L##en, tip, tipE, idc, tab, col, nullptr, nullptr }

/// All toggle settings, ordered by tab → column → visual position
inline constexpr SettingMeta kSettings[] = {

    // ── Tab 0: Bảng gõ — Left column (col 0) ──
    NK_TYPING("modern-ortho",         modernOrtho,
              "Đặt dấu kiểu mới (oà, uý)", "New diacritics style (oà, uý)",
              nullptr, nullptr,                                          2202, 0, 0),
    NK_TYPING("allow-english-bypass", allowEnglishBypass,
              "Gõ tự do",             "Bypass English blocking",
              L"Đặt dấu được lên cả từ VKey cho là tiếng Anh. Khi bật, gõ tiếng Anh dễ bị sai (class → clas).",
              L"Lets you add marks even to words VKey takes for English. While on, English words are easily changed (class → clas).",  2208, 0, 0),
    NK_TYPING("auto-caps",            autoCaps,
              "Viết hoa chữ cái đầu", "Auto capitalize",
              nullptr, nullptr,                                          2203, 0, 0),
    NK_TYPING("allow-zwjf",           allowZwjf,
              "Cho phép z, w, j, f",  "Allow z, w, j, f",
              L"Gõ dấu được cho từ bắt đầu bằng z, w, j, f (zaajy → zậy). Khi tắt kiểm tra chính tả thì luôn gõ được.",
              L"Lets you add Vietnamese marks to words starting with z, w, j or f (zaajy → zậy). Always possible when spell check is off.",
                                                                         2204, 0, 0),
    NK_TYPING("restore-key",          autoRestoreEnabled,
              "Tự khôi phục phím sai","Restore key on invalid",
              nullptr, nullptr,                                          2205, 0, 0),
    NK_TYPING("cjk-auto-switch",      cjkAutoSwitch,
              "Tự tắt khi bàn phím CJK", "Auto-disable on CJK layout",
              L"Tự sang E khi đang dùng bàn phím Trung/Nhật/Hàn.",
              L"Switches to E when a Chinese/Japanese/Korean layout is active.",
                                                                         2209, 0, 0),

    // ── Tab 0: Bảng gõ — Right column (col 1) ──
    NK_TYPING("beep-sound",           beepOnSwitch,
              "Tiếng bíp khi chuyển",   "Beep on switch",
              L"Phát tiếng bíp khi chuyển giữa tiếng Việt (V) và tiếng Anh (E).",
              L"Beeps when you switch between Vietnamese (V) and English (E).",                     2211, 0, 1),
    NK_TYPING("suggest-keep-chars",   suggestKeepChars,
              "Không chèn ký tự mồi", "No bait character",
              L"Chỉ dùng cho chế độ Hook. Bật nếu bị mất ký tự trong ô Email, OTP hoặc số điện thoại trên trình duyệt. Khi bật, gõ dấu trên thanh địa chỉ đang hiện gợi ý có thể sai (naa → naâ).",
              L"Hook mode only. Turn on if characters go missing in email, OTP or phone fields in a browser. While on, marks typed in an address bar that is showing a suggestion can come out wrong (naa → naâ).",
                                                                         2220, 0, 1),
    NK_TYPING("smart-switch",         smartSwitch,
              "Lưu chế độ gõ theo app",   "Remember E/V mode per app",
              L"Nhớ V hay E của từng ứng dụng và tự chuyển lại khi quay về ứng dụng đó.",
              L"Remembers V or E for each app and switches back when you return to that app.",                       2206, 0, 1),
    NK_TYPING("exclude-apps",         excludeApps,
              "Khoá chế độ E/V theo app",        "Lock E/V mode per app",
              L"Khoá cứng chế độ gõ E hoặc V cho từng ứng dụng (vô hiệu hoá phím chuyển khi ở trong ứng dụng đó).",
              L"Locks E or V typing mode for each application (the V/E switch key does nothing inside the app).",                     2207, 0, 1),
    NK_ACTION("btn-exclude-apps",     "...", "",
              nullptr, nullptr,                                          2502, 0, 1),
    NK_TYPING("tsf-apps",             tsfApps,
              "Dùng TSF cho danh sách", "Use TSF for listed apps",
              L"Ứng dụng trong danh sách sẽ gõ bằng TSF thay vì Hook. Thêm vào khi ứng dụng đó gõ bằng Hook bị lỗi.",
              L"Listed apps type through TSF instead of the Hook. Add an app when typing in it through the Hook goes wrong.",        2210, 0, 1),
    NK_ACTION("btn-tsf-apps",         "...", "",
              nullptr, nullptr,                                          2507, 0, 1),
    NK_TYPING_CHILD("hide-preedit-underline", hidePreeditUnderline,
              "Tắt gạch chân preedit", "Hide preedit underline",
              L"Ẩn gạch chân dưới chữ đang gõ trong ứng dụng dùng TSF. Một số ứng dụng vẫn hiện.",
              L"Hides the underline below the word being typed in apps that use TSF. Some apps still show it.",          2221, 0, 1,
              "tsf-apps"),
    // ── Action buttons (grouped at bottom) ──
    NK_ACTION("btn-app-overrides",    "Cấu hình từng ứng dụng", "Per-app config",
              nullptr, nullptr,                                          2500, 0, 1),
    NK_ACTION("btn-spell-exclusions", "Loại trừ chính tả...", "Spell exclusions...",
              L"Chữ viết tắt không bị kiểm tra chính tả (đcđt, đkkd).",
              L"Abbreviations that skip spell check (đcđt, đkkd).",      2801, 0, 1),
    NK_ACTION("btn-hotkeys",          "Cấu hình phím tắt", "Configure hotkeys",
              L"Quản lý phím gắn với các chức năng: huỷ từ đang gõ, bỏ qua gõ tắt, tạm tắt bộ gõ, chế độ game.",
              L"Hotkeys for: cancel composition, skip macro, temporarily disable IME, game mode.",
                                                                         2506, 0, 1),

    // ── Tab 1: Gõ tắt (col 0) ──
    NK_TYPING("use-macro",            macroEnabled,
              "Cho phép gõ tắt",      "Enable macros",
              nullptr, nullptr,                                          2212, 1, 0),
    NK_TYPING("macro-english",        macroInEnglish,
              "Gõ tắt khi tắt tiếng việt", "Macros in English mode",
              nullptr, nullptr,                                          2213, 1, 0),
    NK_TYPING("auto-caps-macro",      autoCapsMacro,
              "Tự động viết hoa theo phím", "Auto capitalize macros",
              nullptr, nullptr,                                          2219, 1, 0),
    NK_TYPING_CHILD("macro-title-case", macroTitleCase,
              "Viết hoa đầu từng từ", "Capitalize each word",
              L"Gõ Bbh → Bún Bò Huế. Khi tắt: Bbh → Bún bò Huế. Không áp dụng cho viết hoa đầu câu tự động.",
              L"Type Bbh → Bún Bò Huế. When off: Bbh → Bún bò Huế. Does not affect sentence auto-caps.",
                                                                         2222, 1, 0,
              "auto-caps-macro"),
    NK_TYPING("macro-undo-backspace", macroUndoOnBackspace,
              "Khôi phục bằng Backspace", "Undo macro on Backspace",
              L"Sau khi bung: Backspace lần 1 xoá dấu cách hoặc dấu câu, lần 2 trả lại từ gõ tắt. Giữ Backspace thì chỉ xoá như thường.",
              L"After a shortcut expands: the first Backspace deletes the space or punctuation, the second brings back the shortcut. Holding Backspace just deletes as usual.",
                                                                         2223, 1, 0),
    NK_ACTION("btn-macro-table",      "Bảng gõ tắt", "Macro Table",
              nullptr, nullptr,                                          2503, 1, 0),

    // ── Hotkeys (rendered in Compact mode, logically attached to Settings) ──
    NK_HOTKEY("key-ctrl",             ctrl,
              "Ctrl",                  "Ctrl",
              nullptr, nullptr,                                          2301, 1, 0),
    NK_HOTKEY("key-shift",            shift,
              "Shift",                 "Shift",
              nullptr, nullptr,                                          2302, 1, 0),
    NK_HOTKEY("key-alt",              alt,
              "Alt",                   "Alt",
              nullptr, nullptr,                                          2303, 1, 0),
    NK_HOTKEY("key-win",              win,
              "Win",                   "Win",
              nullptr, nullptr,                                          2304, 1, 0),

    // ── Tab 1: Gõ tắt (col 1) ──
    NK_TYPING("quick-telex",          quickConsonant,
              "Gõ nhanh phụ âm kép",  "Quick double consonant",
              L"cc→ch, gg→gi, kk→kh, nn→ng, qq→qu, pp→ph, tt→th, uu→ươ",
              L"cc→ch, gg→gi, kk→kh, nn→ng, qq→qu, pp→ph, tt→th, uu→ươ", 2214, 1, 1),
    NK_TYPING("quick-start",          quickStartConsonant,
              "Gõ tắt phụ âm đầu",    "Quick start consonant",
              L"f→ph, j→gi, w→qu",
              L"f→ph, j→gi, w→qu",                       2215, 1, 1),
    NK_TYPING("quick-end",            quickEndConsonant,
              "Gõ tắt phụ âm cuối",   "Quick end consonant",
              L"g→ng, h→nh, k→ch",
              L"g→ng, h→nh, k→ch",                       2216, 1, 1),

    // ── Tab 2: Hệ thống — Left column (col 0) ──
    NK_SYSTEM("run-startup",          runAtStartup,
              "Khởi động cùng Windows", "Run at startup",
              nullptr, nullptr,                                          2401, 2, 0),
    NK_DROPDOWN("startup-mode",       startupMode,
              "Chế độ mặc định",      "Default mode",
              L"Chế độ gõ khi mở VKey.",
              L"Typing mode when VKey starts.",                            2409, 2, 0,
              kStartupModeItemsVi, kStartupModeItemsEn),
    NK_DROPDOWN("startup-delay",      startupDelay,
              "Trì hoãn khởi động",   "Startup delay",
              L"Trì hoãn một khoảng thời gian khi khởi động cùng Windows để tránh xung đột phím với các phần mềm khác. 0 giây = không trễ.",
              L"Waits before starting with Windows, so that VKey does not clash with other keyboard software. 0 seconds = no delay.", 2413, 2, 0,
              kStartupDelayItemsVi, kStartupDelayItemsEn),
    NK_SYSTEM("show-on-startup",      showOnStartup,
              "Bật bảng này khi khởi động", "Show window on startup",
              nullptr, nullptr,                                          2403, 2, 0),
    NK_SYSTEM("run-admin",            runAsAdmin,
              "Chạy với quyền admin",  "Run as admin",
              nullptr, nullptr,                                          2402, 2, 0),
    NK_SYSTEM("desktop-shortcut",     desktopShortcut,
              "Tạo biểu tượng desktop","Desktop shortcut",
              nullptr, nullptr,                                          2404, 2, 0),

    NK_SYSTEM("english-ui",           language,
              "Giao diện tiếng Anh",  "English interface",
              L"Chuyển giao diện, menu và thông báo sang tiếng Anh.",
              L"Switches the interface, menus and notifications to English.",            2407, 2, 0),

    // ── Tab 2: Hệ thống — Right column (col 1) ──
    NK_SYSTEM("floating-icon",        showFloatingIcon,
              "Icon V/E nổi",          "Floating icon",
              L"Hiện icon V/E nhỏ luôn nổi trên màn hình. Có thể giảm FPS trong game toàn màn hình.",
              L"Shows a small V/E icon floating on the screen. May reduce FPS in fullscreen games.", 2405, 2, 1),
    NK_ACTION("btn-reset-floating-icon",
              "Đặt lại",              "Reset",
              L"Đặt lại vị trí của icon nổi về góc mặc định.",
              L"Resets the floating icon to its default corner.",    2508, 2, 1),
    NK_SYSTEM("tsf-indicator",        showTsfIndicator,
              "Hiện icon chữ T cho app TSF", "Show \"T\" icon for TSF apps",
              L"Khi ứng dụng dùng TSF, hiện icon chữ T (nét ngang cam = V, xanh = E) thay vì icon V/E thường. Tắt để luôn thấy V/E.",
              L"When an app uses TSF, shows a \"T\" icon (orange bar = V, blue bar = E) instead of the usual V/E icon. Turn off to always see V/E.",
                                                                         2412, 2, 1),
    NK_DROPDOWN("custom-icon-style",  iconStyle,
              "Tuỳ chỉnh icon",       "Icon Style",
              nullptr, nullptr,                                          2408, 2, 1,
              kIconStyleItemsVi, kIconStyleItemsEn),
    NK_SYSTEM("check-update",         autoCheckUpdate,
              "Tự kiểm tra cập nhật", "Auto check update",
              L"Tự động kiểm tra phiên bản mới khi mở VKey.",
              L"Checks for a new version when VKey starts.",                  2406, 2, 1),
    NK_ACTION("btn-check-update",     "Kiểm tra", "Check",
              nullptr, nullptr,                                          2504, 2, 1),
    NK_SYSTEM("force-light-theme",    forceLightTheme,
              "Luôn dùng giao diện sáng", "Always use light theme",
              L"Bỏ qua chế độ tối của Windows, luôn hiển thị giao diện sáng.",
              L"Ignores Windows dark mode and always shows the light theme.",     2410, 2, 1),
    NK_TYPING("debug-log",            debugLogEnabled,
              "Bật debug log",        "Enable debug log",
              L"Ghi log chi tiết để gửi kèm khi báo lỗi. Log có cả phím đã gõ: đừng nhập mật khẩu khi đang bật, và nhớ tắt khi xong.",
              L"Writes a detailed log to attach when you report a bug. The log includes the keys you type: do not enter passwords while it is on, and turn it off when you are done.",
                                                                         2411, 2, 1),
    NK_ACTION("btn-open-log-folder",  "Mở log", "Log folder",
              L"Mở thư mục chứa file log.",
              L"Opens the folder with the log files.",                                        2505, 2, 1),
};

#undef NK_SETTING
#undef NK_TYPING
#undef NK_TYPING_CHILD
#undef NK_TYPING_DROPDOWN
#undef NK_HOTKEY
#undef NK_SYSTEM
#undef NK_DROPDOWN
#undef NK_ACTION

/// Total number of entries
inline constexpr size_t kSettingsCount = sizeof(kSettings) / sizeof(kSettings[0]);

// ── Lookup functions ───────────────────────────────────────────────

/// Find setting by Win32 control ID. Returns nullptr if not found.
[[nodiscard]] inline constexpr const SettingMeta* FindSettingByControlId(uint16_t controlId) noexcept {
    if (controlId == 0) return nullptr;
    for (size_t i = 0; i < kSettingsCount; ++i) {
        if (kSettings[i].win32Id == controlId) return &kSettings[i];
    }
    return nullptr;
}

}  // namespace NextKey
