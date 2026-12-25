// VKey - Localized String Dictionary
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>

namespace NextKey {

/// UI display language
enum class Language : uint8_t { Vietnamese = 0, English = 1 };

/// String table identifiers
enum class StringId : uint16_t {
    // Shared by several dialogs and menus
    BUTTON_ADD,
    BUTTON_DELETE,
    BUTTON_CLOSE,
    BUTTON_PICK_WINDOW,
    BUTTON_IMPORT_FILE,
    BUTTON_EXPORT_FILE,
    ERROR_TITLE,
    OPTION_DEFAULT,
    INPUT_METHOD_USER_DEFINED,
    CODE_TABLE_CP1258,
    SPELL_CHECK_OFF,
    SPELL_CHECK_STANDARD,
    SPELL_CHECK_ADVANCED,
    HOTKEY_NOT_SET,
    APP_LIST_COLUMN,
    APP_LIST_IMPORT_TITLE,
    APP_LIST_EXPORT_TITLE,
    APP_FILE_FILTER,             // GetOpenFileName filter: holds embedded NULs
    ICON_SETTINGS_WINDOW_TITLE,

    // Tray menu
    MENU_TOGGLE_VIET,
    MENU_SPELL_CHECK,
    MENU_SMART_SWITCH,
    MENU_MACRO_TOGGLE,
    MENU_MACRO_CONFIG,
    MENU_CONVERT_TOOL,
    MENU_QUICK_CONVERT,
    MENU_INPUT_METHOD,
    MENU_CODE_TABLE,
    MENU_UNICODE_COMPOUND,
    MENU_SETTINGS,
    MENU_ABOUT,
    MENU_RESTART,
    MENU_EXIT,
    MENU_STOP_WATCHDOG,
    MENU_ENABLE_WATCHDOG,
    MENU_EXTENSIONS,
    MENU_EXT_BROWSER,
    MENU_EXT_WATCHDOG,

    // Tooltips
    TIP_VIETNAMESE,
    TIP_ENGLISH,

    // About dialog
    ABOUT_TITLE,
    ABOUT_BODY,

    // Update
    UPDATE_TITLE,
    UPDATE_AVAILABLE_TITLE,
    UPDATE_AVAILABLE_BODY,
    UPDATE_NOW,
    UPDATE_SKIP,
    UPDATE_LATEST,
    UPDATE_FAILED,
    UPDATE_DOWNLOADING,
    UPDATE_CHANGELOG,
    UPDATE_SUCCESS,
    UPDATE_INSTALL_FAILED,
    UPDATE_CHECK_NOW,
    UPDATE_CHECKING,
    UPDATE_DOWNLOAD_FAILED,

    // Update-restart banner (hybrid TSF DLL update)
    UPDATE_BANNER_PENDING,
    UPDATE_BANNER_MISMATCH,
    UPDATE_BANNER_RESTART_NOW,
    UPDATE_BANNER_LATER,
    UPDATE_BANNER_CONFIRM,       // final reboot confirmation prompt

    // Convert tool
    CONVERT_NO_SOURCE_FILE,
    CONVERT_READ_ERROR,
    CONVERT_CLIPBOARD_EMPTY,
    CONVERT_NO_DEST_FILE,
    CONVERT_WRITE_ERROR,
    CONVERT_CLIPBOARD_WRITE_ERROR,
    CONVERT_SUCCESS,
    CONVERT_CHARS_LOST,
    CONVERT_NOT_TEXT,
    CONVERT_RTF_FONT_HINT,       // appended to the result of a .rtf conversion
    CONVERT_RTF_WRONG_SOURCE,
    CONVERT_SOURCE_TITLE,
    CONVERT_DEST_TITLE,

    // TSF registration
    TSF_REGISTER_SUCCESS,
    TSF_REGISTER_FAILED,
    TSF_UNREGISTER_SUCCESS,
    TSF_UNREGISTER_FAILED,
    TSF_CANNOT_SELF,

    // Excluded apps
    EXCLUDED_CANNOT_SELF,

    // Import/Export shared prompts
    IMPORT_MODE_PROMPT,
    IMPORT_MODE_APPEND,
    IMPORT_MODE_REPLACE,
    IMPORT_MODE_CANCEL,
    IMPORT_FILE_OPEN_FAILED,
    IMPORT_NOTHING_VALID,
    EXPORT_FILE_WRITE_FAILED,

    // Hotkeys dialog
    HOTKEYS_WINDOW_TITLE,
    HOTKEY_MODIFIER_TAP,         // suffix of a modifier bound on its own

    // Lexicon & spell exclusions dialog
    LEXICON_LOAD_FAILED,
    LEXICON_DICT_FULL,
    LEXICON_DICT_DUPLICATE,
    LEXICON_EXCL_FULL,
    LEXICON_EXCL_DUPLICATE,
    LEXICON_FILE_OPEN_FAILED,
    LEXICON_FILE_OPEN_TITLE,
    LEXICON_INVALID_DATA_TITLE,
    LEXICON_DICT_IMPORTED,
    LEXICON_EXCL_IMPORTED,
    LEXICON_EXPORT_FAILED,
    LEXICON_EXPORT_DONE,
    LEXICON_DONE_TITLE,
    LEXICON_NOT_LOADED,
    LEXICON_READ_ERROR_TITLE,
    LEXICON_EXCL_INVALID,
    LEXICON_SAVE_FAILED,
    LEXICON_SAVE_FAILED_TITLE,
    LEXICON_NOT_APPLIED,
    LEXICON_NOT_APPLIED_TITLE,

    // Lexicon validation (every number is a size_t: %zu)
    LEXICON_LINE_PREFIX,
    LEXICON_WORD_BAD_SURROGATE,
    LEXICON_WORD_EMPTY,
    LEXICON_WORD_WHITESPACE,
    LEXICON_WORD_CONTROL_CHAR,
    LEXICON_WORD_BAD_UNICODE,
    LEXICON_WORD_TOO_LONG,
    LEXICON_WORD_CONVERT_FAILED,
    LEXICON_WORD_NORMALIZE_FAILED,
    LEXICON_WORD_TOO_LONG_NORMALIZED,
    LEXICON_EXCL_TOO_SHORT,
    LEXICON_EXCL_TOO_LONG,
    LEXICON_EXCL_BAD_CHAR,
    LEXICON_LINE_NOT_UTF8,
    LEXICON_LINE_DECODE_FAILED,
    LEXICON_DICT_TOO_MANY,
    LEXICON_DICT_TOO_LARGE,
    LEXICON_EXCL_TOO_MANY,

    // Admin restart
    ADMIN_DEELEVATION_FAILED,

    // Watchdog
    WATCHDOG_STOPPED_BODY,
    WATCHDOG_ENABLED_BODY,
    BROWSER_EXT_STOPPED_BODY,
    BROWSER_EXT_ENABLED_BODY,
    UPDATE_BACKUP_SUCCESS,
#ifdef VKEY_USE_RUST_ENGINE
    // Absent from Rust-free builds, so using one there fails to compile.
    SPELL_ADVANCED_REQUIRED_TITLE,
    SPELL_ADVANCED_DOWNLOAD_PROMPT,
    SPELL_ADVANCED_DOWNLOAD_AUTO,
    SPELL_ADVANCED_INSTALL_MANUAL,
    SPELL_ADVANCED_USE_STANDARD,
    SPELL_ADVANCED_NOT_ENABLED_TITLE,
    SPELL_ADVANCED_MANUAL_TITLE,
    SPELL_ADVANCED_MANUAL_BODY,
    SPELL_ADVANCED_MANUAL_FINISH,
    SPELL_ADVANCED_MANUAL_LINK,
    SPELL_ADVANCED_OPEN_FOLDER,
    SPELL_ADVANCED_OPEN_TARGET_FAILED,
    SPELL_ADVANCED_FALLBACK_CHOICE,
    SPELL_ADVANCED_FAILURE_FALLBACK_CHOICE,
    SPELL_ADVANCED_DOWNLOADING,
    SPELL_ADVANCED_NETWORK_FAILED,
    SPELL_ADVANCED_VERIFY_FAILED,
    SPELL_ADVANCED_INSTALL_FAILED,
    SPELL_ADVANCED_CLOSE_APP,
    SPELL_ADVANCED_LOAD_APP,
#endif
    MACRO_CONFIRM_DELETE,
    MACRO_CONFIRM_DELETE_MULTI,

    _COUNT
};

/// Set the active UI language (thread-safe)
void SetLanguage(Language lang) noexcept;

/// Get the active UI language (thread-safe)
[[nodiscard]] Language GetLanguage() noexcept;

/// Look up a localized string by ID (zero-overhead array lookup)
[[nodiscard]] const wchar_t* S(StringId id) noexcept;

/// Same, in a given language instead of the active one
[[nodiscard]] const wchar_t* S(StringId id, Language lang) noexcept;

/// For a text that only one place shows: whichever fits the active language
[[nodiscard]] inline const wchar_t* Localized(const wchar_t* vietnamese,
                                              const wchar_t* english) noexcept {
    return GetLanguage() == Language::English ? english : vietnamese;
}

}  // namespace NextKey
