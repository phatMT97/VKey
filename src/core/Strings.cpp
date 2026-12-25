// VKey - Localized String Dictionary Implementation
// SPDX-License-Identifier: GPL-3.0-only

#include "Strings.h"
#include <atomic>

namespace NextKey {

static std::atomic<Language> g_language{Language::Vietnamese};

// Vietnamese string table (readable UTF-8 source literals)
static const wchar_t* const kVietnamese[] = {
    L"Thêm",                                         // BUTTON_ADD
    L"Xoá",                                          // BUTTON_DELETE
    L"Đóng",                                         // BUTTON_CLOSE
    L"Chọn cửa sổ",                                  // BUTTON_PICK_WINDOW
    L"Nhập file",                                    // BUTTON_IMPORT_FILE
    L"Xuất file",                                    // BUTTON_EXPORT_FILE
    L"Lỗi",                                          // ERROR_TITLE
    L"Mặc định",                                     // OPTION_DEFAULT
    L"Tự định nghĩa",                                // INPUT_METHOD_USER_DEFINED
    L"Việt (CP 1258)",                               // CODE_TABLE_CP1258
    L"Tắt",                                          // SPELL_CHECK_OFF
    L"Cơ bản",                                       // SPELL_CHECK_STANDARD
    L"Nâng cao",                                     // SPELL_CHECK_ADVANCED
    L"— Chưa đặt —",                                 // HOTKEY_NOT_SET
    L"Ứng dụng (tên .exe)",                          // APP_LIST_COLUMN
    L"Nhập danh sách ứng dụng",                      // APP_LIST_IMPORT_TITLE
    L"Xuất danh sách ứng dụng",                      // APP_LIST_EXPORT_TITLE
    L"Ứng dụng (*.exe)\0*.exe\0Tất cả (*.*)\0*.*\0", // APP_FILE_FILTER
    L"VKey - Tùy chỉnh icon",                        // ICON_SETTINGS_WINDOW_TITLE
    L"Bật Tiếng Việt",                               // MENU_TOGGLE_VIET
    L"Bật kiểm tra chính tả",                        // MENU_SPELL_CHECK
    L"Lưu chế độ gõ theo app",                       // MENU_SMART_SWITCH
    L"Bật gõ tắt",                                   // MENU_MACRO_TOGGLE
    L"Cấu hình gõ tắt...",                           // MENU_MACRO_CONFIG
    L"Công cụ chuyển mã...",                          // MENU_CONVERT_TOOL
    L"Chuyển mã nhanh",                               // MENU_QUICK_CONVERT
    L"Kiểu gõ",                                      // MENU_INPUT_METHOD
    L"Bảng mã",                                      // MENU_CODE_TABLE
    L"Unicode tổ hợp",                               // MENU_UNICODE_COMPOUND
    L"Bảng điều khiển...",                            // MENU_SETTINGS
    L"Giới thiệu VKey",                          // MENU_ABOUT
    L"Khởi động lại",                                // MENU_RESTART
    L"Thoát",                                        // MENU_EXIT
    L"Tắt tự khởi động lại",                         // MENU_STOP_WATCHDOG
    L"Bật tự khởi động lại",                         // MENU_ENABLE_WATCHDOG
    L"Tiện ích mở rộng",                             // MENU_EXTENSIONS
    L"Hỗ trợ trình duyệt (Browser Host)",            // MENU_EXT_BROWSER
    L"Tự khởi động lại khi crash (Watchdog)",        // MENU_EXT_WATCHDOG
    L"VKey - Tiếng Việt",                        // TIP_VIETNAMESE
    L"VKey - English",                            // TIP_ENGLISH
    L"Giới thiệu VKey",                          // ABOUT_TITLE
    L"VKey - Bộ gõ Tiếng Việt\n"                 // ABOUT_BODY
    L"Giải pháp gõ Tiếng Việt hiện đại cho Windows.\n\n"
    L"SPDX-License-Identifier: GPL-3.0-only",
    L"Cập nhật",                                     // UPDATE_TITLE
    L"Có phiên bản mới!",                            // UPDATE_AVAILABLE_TITLE
    L"Phiên bản mới %s đã sẵn sàng.\n\nVKey sẽ tải và xác minh gói cập nhật, sau đó đóng ứng dụng, cài đặt và khởi động lại.", // UPDATE_AVAILABLE_BODY
    L"Cập nhật ngay",                // UPDATE_NOW
    L"Bỏ qua",                                      // UPDATE_SKIP
    L"Bạn đang dùng phiên bản mới nhất!",           // UPDATE_LATEST
    L"Không thể kiểm tra cập nhật.",                 // UPDATE_FAILED
    L"Đang tải cập nhật...",                         // UPDATE_DOWNLOADING
    L"Xem thay đổi",                                // UPDATE_CHANGELOG
    L"Cập nhật thành công!",                         // UPDATE_SUCCESS
    L"Cập nhật thất bại.",                           // UPDATE_INSTALL_FAILED
    L"Kiểm tra ngay",                                // UPDATE_CHECK_NOW
    L"Đang kiểm tra...",                             // UPDATE_CHECKING
    L"Tải cập nhật thất bại.",                       // UPDATE_DOWNLOAD_FAILED
    L"Cập nhật chưa hoàn tất. Khởi động lại Windows để áp dụng phiên bản TSF mới.", // UPDATE_BANNER_PENDING
    L"Một vài ứng dụng đang chạy phiên bản cũ. Khởi động lại Windows để đồng bộ.",  // UPDATE_BANNER_MISMATCH
    L"Khởi động lại ngay",                           // UPDATE_BANNER_RESTART_NOW
    L"Để sau",                                       // UPDATE_BANNER_LATER
    L"Khởi động lại Windows ngay để hoàn tất cập nhật VKey?", // UPDATE_BANNER_CONFIRM
    L"Chưa chọn file nguồn.",                       // CONVERT_NO_SOURCE_FILE
    L"Không thể đọc file nguồn.",                    // CONVERT_READ_ERROR
    L"Clipboard trống.",                             // CONVERT_CLIPBOARD_EMPTY
    L"Chưa chọn file đích.",                         // CONVERT_NO_DEST_FILE
    L"Không thể ghi file đích.",                     // CONVERT_WRITE_ERROR
    L"Không thể ghi vào clipboard.",                 // CONVERT_CLIPBOARD_WRITE_ERROR
    L"Chuyển mã thành công!",                        // CONVERT_SUCCESS
    L"Đã chuyển mã, nhưng %u ký tự không có trong bảng mã đích nên được ghi thành dấu \"?\".", // CONVERT_CHARS_LOST
    L"VKey chỉ chuyển mã được file văn bản thường (.txt) và file .rtf.\nVới file Word, hãy lưu thành .rtf rồi chuyển mã.", // CONVERT_NOT_TEXT
    L"\n\nĐịnh dạng được giữ nguyên, kể cả font. Hãy mở file và đổi sang font của bảng mã đích (Unicode: Times New Roman, VNI: VNI-Times, TCVN3: .VnTime).", // CONVERT_RTF_FONT_HINT
    L"File không có chữ nào thuộc bảng mã nguồn đã chọn, hoặc đã được chuyển mã rồi.\nTrong file .rtf, chữ dùng font .Vn… là TCVN3, font VNI-… là VNI, các font khác là Unicode.", // CONVERT_RTF_WRONG_SOURCE
    L"Chọn file nguồn",                              // CONVERT_SOURCE_TITLE
    L"Chọn file đích",                               // CONVERT_DEST_TITLE
    L"Đã đăng ký TSF thành công.\n"                  // TSF_REGISTER_SUCCESS
    L"Cần khởi động lại các ứng dụng đang mở để thay đổi có hiệu lực.",
    L"Không thể đăng ký TSF.\n"                      // TSF_REGISTER_FAILED
    L"Vui lòng chạy với quyền Administrator.",
    L"Đã gỡ đăng ký TSF thành công.\n"               // TSF_UNREGISTER_SUCCESS
    L"Cần khởi động lại các ứng dụng đang mở để thay đổi có hiệu lực.",
    L"Không thể gỡ đăng ký TSF.\n"                   // TSF_UNREGISTER_FAILED
    L"Vui lòng chạy với quyền Administrator.",
    L"Không thể thêm VKey vào danh sách TSF.",       // TSF_CANNOT_SELF
    L"Không thể thêm VKey vào danh sách loại trừ.",  // EXCLUDED_CANNOT_SELF
    L"Thêm vào danh sách hiện tại hay thay thế toàn bộ?", // IMPORT_MODE_PROMPT
    L"Thêm vào",                                     // IMPORT_MODE_APPEND
    L"Thay thế",                                     // IMPORT_MODE_REPLACE
    L"Hủy",                                          // IMPORT_MODE_CANCEL
    L"Không thể mở file để nạp dữ liệu.",                // IMPORT_FILE_OPEN_FAILED
    L"Không đọc được mục hợp lệ nào trong file.\nDữ liệu hiện tại được giữ nguyên.", // IMPORT_NOTHING_VALID
    L"Không thể ghi file để xuất dữ liệu.",              // EXPORT_FILE_WRITE_FAILED
    L"VKey - Phím tắt",                              // HOTKEYS_WINDOW_TITLE
    L" (giữ-thả)",                                   // HOTKEY_MODIFIER_TAP
    L"Không thể nạp từ điển và cấu hình. Hãy đóng và mở lại cửa sổ.", // LEXICON_LOAD_FAILED
    L"Từ điển cá nhân đã đạt giới hạn 1.024 từ.",    // LEXICON_DICT_FULL
    L"Từ này đã có trong từ điển cá nhân.",          // LEXICON_DICT_DUPLICATE
    L"Danh sách ngoại lệ đã đạt tối đa 8 từ.",       // LEXICON_EXCL_FULL
    L"Từ viết tắt này đã có trong danh sách ngoại lệ.", // LEXICON_EXCL_DUPLICATE
    L"Không thể mở file được chọn.",                 // LEXICON_FILE_OPEN_FAILED
    L"Lỗi mở file",                                  // LEXICON_FILE_OPEN_TITLE
    L"Lỗi dữ liệu",                                  // LEXICON_INVALID_DATA_TITLE
    L"Nhập từ điển thành công!",                     // LEXICON_DICT_IMPORTED
    L"Nhập ngoại lệ thành công!",                    // LEXICON_EXCL_IMPORTED
    L"Không thể tạo file xuất dữ liệu.",             // LEXICON_EXPORT_FAILED
    L"Xuất danh sách thành công.",                   // LEXICON_EXPORT_DONE
    L"Thành công",                                   // LEXICON_DONE_TITLE
    L"Chưa nạp được từ điển và cấu hình. Hãy đóng và mở lại cửa sổ.", // LEXICON_NOT_LOADED
    L"Lỗi đọc dữ liệu",                              // LEXICON_READ_ERROR_TITLE
    L"Ngoại lệ viết tắt không hợp lệ: ",             // LEXICON_EXCL_INVALID
    L"Lỗi khi thực hiện giao dịch lưu từ điển và cấu hình.", // LEXICON_SAVE_FAILED
    L"Lỗi giao dịch",                                // LEXICON_SAVE_FAILED_TITLE
    L"Đã lưu dữ liệu nhưng chưa thể áp dụng ngay. Vui lòng khởi động lại VKey.", // LEXICON_NOT_APPLIED
    L"Chưa thể áp dụng",                             // LEXICON_NOT_APPLIED_TITLE
    L"Dòng %zu: ",                                   // LEXICON_LINE_PREFIX
    L"Từ chứa mã UTF-16 surrogate không hợp lệ.",    // LEXICON_WORD_BAD_SURROGATE
    L"Từ không được để trống.",                      // LEXICON_WORD_EMPTY
    L"Từ không được chứa khoảng trắng.",             // LEXICON_WORD_WHITESPACE
    L"Từ chứa ký tự điều khiển không hợp lệ.",       // LEXICON_WORD_CONTROL_CHAR
    L"Từ chứa ký tự Unicode không hợp lệ (U+FFFD).", // LEXICON_WORD_BAD_UNICODE
    L"Độ dài từ vượt quá %zu ký tự (hiện có %zu ký tự).", // LEXICON_WORD_TOO_LONG
    L"Không thể chuyển đổi sang UTF-16.",            // LEXICON_WORD_CONVERT_FAILED
    L"Lỗi chuẩn hoá Unicode.",                       // LEXICON_WORD_NORMALIZE_FAILED
    L"Độ dài từ vượt quá %zu ký tự sau chuẩn hoá.",  // LEXICON_WORD_TOO_LONG_NORMALIZED
    L"Ngoại lệ chính tả phải có ít nhất 2 ký tự.",   // LEXICON_EXCL_TOO_SHORT
    L"Ngoại lệ chính tả vượt quá 128 ký tự.",        // LEXICON_EXCL_TOO_LONG
    L"Ngoại lệ chính tả chứa ký tự không hợp lệ.",   // LEXICON_EXCL_BAD_CHAR
    L"Dòng không phải UTF-8 hợp lệ.",                // LEXICON_LINE_NOT_UTF8
    L"Lỗi giải mã UTF-16.",                          // LEXICON_LINE_DECODE_FAILED
    L"Danh sách từ cá nhân vượt quá giới hạn tối đa (%zu từ). Sau khi nhập sẽ có %zu từ.", // LEXICON_DICT_TOO_MANY
    L"Tổng kích thước danh sách từ cá nhân vượt quá giới hạn (%zu đơn vị UTF-16).", // LEXICON_DICT_TOO_LARGE
    L"Danh sách ngoại lệ chính tả vượt quá giới hạn tối đa (%zu từ). Sau khi nhập sẽ có %zu từ.", // LEXICON_EXCL_TOO_MANY
    L"Không thể tự khởi động lại để bỏ quyền Admin.\n"   // ADMIN_DEELEVATION_FAILED
    L"Vui lòng thoát và khởi động lại VKey thủ công.",
    L"Đã tắt tự khởi động lại. VKey sẽ không tự bật lại nếu thoát đột ngột.", // WATCHDOG_STOPPED_BODY
    L"Đã bật tự khởi động lại. VKey sẽ tự bật lại nếu thoát đột ngột.", // WATCHDOG_ENABLED_BODY
    L"Đã tắt tiện ích Hỗ trợ trình duyệt (Browser Host).", // BROWSER_EXT_STOPPED_BODY
    L"Đã bật tiện ích Hỗ trợ trình duyệt (Browser Host).\nCác trình duyệt được hỗ trợ sẽ tự động kết nối với VKey.", // BROWSER_EXT_ENABLED_BODY
    L"Cấu hình hiện tại đã được sao lưu thành công tại:\n%s\n\nỨng dụng sẽ tự động đóng để tiến hành cập nhật.", // UPDATE_BACKUP_SUCCESS
#ifdef VKEY_USE_RUST_ENGINE
    L"Cần VKey Engine",                              // SPELL_ADVANCED_REQUIRED_TITLE
    L"Chế độ Nâng cao cần vkey_engine.dll đúng phiên bản. VKey luôn kiểm tra tính toàn vẹn của file trước khi nạp.", // SPELL_ADVANCED_DOWNLOAD_PROMPT
    L"Tải và cài đặt tự động\nTải đúng engine từ GitHub và xác minh trước khi sử dụng.", // SPELL_ADVANCED_DOWNLOAD_AUTO
    L"Cài đặt thủ công\nMở trang phát hành bằng trình duyệt; phù hợp khi firewall chặn truy cập Internet của VKey.", // SPELL_ADVANCED_INSTALL_MANUAL
    L"Tiếp tục dùng chế độ Cơ bản\nKhông tải và không hỏi lại khi VKey khởi động.", // SPELL_ADVANCED_USE_STANDARD
    L"Không thể bật chế độ Nâng cao",                // SPELL_ADVANCED_NOT_ENABLED_TITLE
    L"Cài đặt VKey Engine thủ công",                 // SPELL_ADVANCED_MANUAL_TITLE
    L"1. VKey vừa mở trang GitHub Releases trên trình duyệt. Hãy tải cả 2 file vkey_engine.dll và vkey_engine.dll.sig tương ứng với phiên bản này. Nếu trình duyệt cảnh báo file .dll, hãy chọn Giữ lại (Keep).\n\n2. Đặt cả 2 file vừa tải vào thư mục chứa VKey.exe:\n", // SPELL_ADVANCED_MANUAL_BODY
    L"3. Quay lại VKey và chọn Kiểm tra chính tả: Nâng cao lần nữa. VKey sẽ xác minh file trước khi nạp.", // SPELL_ADVANCED_MANUAL_FINISH
    L"Mở lại trang GitHub Releases bằng trình duyệt", // SPELL_ADVANCED_MANUAL_LINK
    L"Mở thư mục VKey",                              // SPELL_ADVANCED_OPEN_FOLDER
    L"Windows không thể mở mục này. Hãy sao chép liên kết hoặc đường dẫn bên dưới và mở thủ công:", // SPELL_ADVANCED_OPEN_TARGET_FAILED
    L"Chọn Yes để tải tự động, No để cài thủ công hoặc Cancel để tiếp tục dùng chế độ Cơ bản.", // SPELL_ADVANCED_FALLBACK_CHOICE
    L"Chọn Yes để cài thủ công hoặc No để tiếp tục dùng chế độ Cơ bản.", // SPELL_ADVANCED_FAILURE_FALLBACK_CHOICE
    L"Đang tải và xác minh VKey Engine...",          // SPELL_ADVANCED_DOWNLOADING
    L"Không thể tải VKey Engine. Hãy kiểm tra kết nối mạng rồi thử lại.", // SPELL_ADVANCED_NETWORK_FAILED
    L"File VKey Engine tải về không khớp bản tin cậy. Chế độ Nâng cao chưa được bật.", // SPELL_ADVANCED_VERIFY_FAILED
    L"Không thể cài vkey_engine.dll cạnh VKey. Hãy đóng các phiên bản VKey khác và kiểm tra quyền ghi của thư mục rồi thử lại.", // SPELL_ADVANCED_INSTALL_FAILED
    L"Bạn cần khởi động lại VKey để giải phóng VKey Engine khỏi bộ nhớ.\nBạn có muốn khởi động lại VKey ngay?",  // SPELL_ADVANCED_CLOSE_APP
    L"Chế độ Nâng cao sử dụng VKey Engine (Rust).\nKhởi động lại VKey để engine được nạp cho cả những ứng dụng đang mở.\nBạn có muốn khởi động lại VKey ngay?",  // SPELL_ADVANCED_LOAD_APP
#endif
    L"Bạn có muốn xóa gõ tắt này không?",             // MACRO_CONFIRM_DELETE
    L"Bạn có chắc chắn muốn xóa %d từ gõ tắt đã chọn?", // MACRO_CONFIRM_DELETE_MULTI
};

// English string table
static const wchar_t* const kEnglish[] = {
    L"Add",                                          // BUTTON_ADD
    L"Delete",                                       // BUTTON_DELETE
    L"Close",                                        // BUTTON_CLOSE
    L"Pick window",                                  // BUTTON_PICK_WINDOW
    L"Import file",                                  // BUTTON_IMPORT_FILE
    L"Export file",                                  // BUTTON_EXPORT_FILE
    L"Error",                                        // ERROR_TITLE
    L"Default",                                      // OPTION_DEFAULT
    L"User-defined",                                 // INPUT_METHOD_USER_DEFINED
    L"Vietnamese (CP 1258)",                         // CODE_TABLE_CP1258
    L"Off",                                          // SPELL_CHECK_OFF
    L"Standard",                                     // SPELL_CHECK_STANDARD
    L"Advanced",                                     // SPELL_CHECK_ADVANCED
    L"— Not set —",                                  // HOTKEY_NOT_SET
    L"Application (.exe name)",                      // APP_LIST_COLUMN
    L"Import application list",                      // APP_LIST_IMPORT_TITLE
    L"Export application list",                      // APP_LIST_EXPORT_TITLE
    L"Applications (*.exe)\0*.exe\0All files (*.*)\0*.*\0", // APP_FILE_FILTER
    L"VKey - Customize icon",                        // ICON_SETTINGS_WINDOW_TITLE
    L"Enable Vietnamese",                             // MENU_TOGGLE_VIET
    L"Enable spell check",                            // MENU_SPELL_CHECK
    L"Remember E/V mode per app",                     // MENU_SMART_SWITCH
    L"Enable macro typing",                           // MENU_MACRO_TOGGLE
    L"Macro settings...",                             // MENU_MACRO_CONFIG
    L"Convert tool...",                               // MENU_CONVERT_TOOL
    L"Quick convert",                                 // MENU_QUICK_CONVERT
    L"Input method",                                  // MENU_INPUT_METHOD
    L"Code table",                                    // MENU_CODE_TABLE
    L"Unicode Compound",                              // MENU_UNICODE_COMPOUND
    L"Settings...",                                   // MENU_SETTINGS
    L"About VKey",                                // MENU_ABOUT
    L"Restart",                                       // MENU_RESTART
    L"Exit",                                          // MENU_EXIT
    L"Stop auto-restart",                             // MENU_STOP_WATCHDOG
    L"Enable auto-restart",                           // MENU_ENABLE_WATCHDOG
    L"Extensions",                                    // MENU_EXTENSIONS
    L"Browser Integration (Browser Host)",            // MENU_EXT_BROWSER
    L"Auto-restart on crash (Watchdog)",              // MENU_EXT_WATCHDOG
    L"VKey - Vietnamese",                         // TIP_VIETNAMESE
    L"VKey - English",                            // TIP_ENGLISH
    L"About VKey",                                // ABOUT_TITLE
    L"VKey Vietnamese Input\n"                    // ABOUT_BODY
    L"A modern Vietnamese typing solution for Windows.\n\n"
    L"SPDX-License-Identifier: GPL-3.0-only",
    L"Update",                                       // UPDATE_TITLE
    L"Update available!",                            // UPDATE_AVAILABLE_TITLE
    L"Version %s is available.\n\nVKey will download and verify the update package, then close, install the update, and restart.", // UPDATE_AVAILABLE_BODY
    L"Update now",              // UPDATE_NOW
    L"Skip",                                         // UPDATE_SKIP
    L"You're on the latest version!",                // UPDATE_LATEST
    L"Unable to check for updates.",                 // UPDATE_FAILED
    L"Downloading update...",                        // UPDATE_DOWNLOADING
    L"View changelog",                               // UPDATE_CHANGELOG
    L"Update successful!",                           // UPDATE_SUCCESS
    L"Update failed.",                               // UPDATE_INSTALL_FAILED
    L"Check now",                                    // UPDATE_CHECK_NOW
    L"Checking...",                                  // UPDATE_CHECKING
    L"Download failed.",                             // UPDATE_DOWNLOAD_FAILED
    L"Update not finished. Restart Windows to apply the new TSF version.", // UPDATE_BANNER_PENDING
    L"Some apps still run the old version. Restart Windows to sync.",      // UPDATE_BANNER_MISMATCH
    L"Restart now",                                  // UPDATE_BANNER_RESTART_NOW
    L"Later",                                        // UPDATE_BANNER_LATER
    L"Restart Windows now to finish the VKey update?", // UPDATE_BANNER_CONFIRM
    L"No source file selected.",                     // CONVERT_NO_SOURCE_FILE
    L"Cannot read source file.",                     // CONVERT_READ_ERROR
    L"Clipboard is empty.",                          // CONVERT_CLIPBOARD_EMPTY
    L"No destination file selected.",                // CONVERT_NO_DEST_FILE
    L"Cannot write destination file.",               // CONVERT_WRITE_ERROR
    L"Cannot write to clipboard.",                   // CONVERT_CLIPBOARD_WRITE_ERROR
    L"Conversion successful!",                       // CONVERT_SUCCESS
    L"Converted, but %u character(s) do not exist in the target encoding and were written as \"?\".", // CONVERT_CHARS_LOST
    L"VKey can only convert plain text (.txt) and .rtf files.\nSave a Word document as .rtf first.", // CONVERT_NOT_TEXT
    L"\n\nAll formatting is kept, fonts included. Open the file and switch the text to a font of the target code table (Unicode: Times New Roman, VNI: VNI-Times, TCVN3: .VnTime).", // CONVERT_RTF_FONT_HINT
    L"No text in this file uses the selected source encoding, or it was converted already.\nIn an .rtf file, text in .Vn… fonts is TCVN3, text in VNI-… fonts is VNI, and all other text is Unicode.", // CONVERT_RTF_WRONG_SOURCE
    L"Select source file",                           // CONVERT_SOURCE_TITLE
    L"Select destination file",                      // CONVERT_DEST_TITLE
    L"TSF registered successfully.\n"                // TSF_REGISTER_SUCCESS
    L"Please restart open applications for changes to take effect.",
    L"Unable to register TSF.\n"                     // TSF_REGISTER_FAILED
    L"Please run as Administrator.",
    L"TSF unregistered successfully.\n"              // TSF_UNREGISTER_SUCCESS
    L"Please restart open applications for changes to take effect.",
    L"Unable to unregister TSF.\n"                   // TSF_UNREGISTER_FAILED
    L"Please run as Administrator.",
    L"Cannot add VKey to the TSF list.",             // TSF_CANNOT_SELF
    L"Cannot add VKey to the exclusion list.",   // EXCLUDED_CANNOT_SELF
    L"Add to the current list, or replace it?",      // IMPORT_MODE_PROMPT
    L"Add",                                          // IMPORT_MODE_APPEND
    L"Replace",                                      // IMPORT_MODE_REPLACE
    L"Cancel",                                       // IMPORT_MODE_CANCEL
    L"Could not open file for import.",              // IMPORT_FILE_OPEN_FAILED
    L"No valid entry was found in the file.\nYour current data was kept.", // IMPORT_NOTHING_VALID
    L"Could not write file for export.",             // EXPORT_FILE_WRITE_FAILED
    L"VKey - Hotkeys",                               // HOTKEYS_WINDOW_TITLE
    L" (tap)",                                       // HOTKEY_MODIFIER_TAP
    L"Could not load the dictionary and settings. Close this window and open it again.", // LEXICON_LOAD_FAILED
    L"The User Dictionary is full (1,024 words).",   // LEXICON_DICT_FULL
    L"This word is already in the User Dictionary.", // LEXICON_DICT_DUPLICATE
    L"The exclusion list is full (8 words).",        // LEXICON_EXCL_FULL
    L"This abbreviation is already in the exclusion list.", // LEXICON_EXCL_DUPLICATE
    L"Could not open the selected file.",            // LEXICON_FILE_OPEN_FAILED
    L"Cannot open file",                             // LEXICON_FILE_OPEN_TITLE
    L"Invalid data",                                 // LEXICON_INVALID_DATA_TITLE
    L"Dictionary imported!",                         // LEXICON_DICT_IMPORTED
    L"Exclusions imported!",                         // LEXICON_EXCL_IMPORTED
    L"Could not create the export file.",            // LEXICON_EXPORT_FAILED
    L"List exported.",                               // LEXICON_EXPORT_DONE
    L"Done",                                         // LEXICON_DONE_TITLE
    L"The dictionary and settings are not loaded. Close this window and open it again.", // LEXICON_NOT_LOADED
    L"Cannot read data",                             // LEXICON_READ_ERROR_TITLE
    L"Invalid exclusion: ",                          // LEXICON_EXCL_INVALID
    L"Could not save the dictionary and settings.",  // LEXICON_SAVE_FAILED
    L"Save failed",                                  // LEXICON_SAVE_FAILED_TITLE
    L"Your changes were saved but could not be applied yet. Please restart VKey.", // LEXICON_NOT_APPLIED
    L"Not applied yet",                              // LEXICON_NOT_APPLIED_TITLE
    L"Line %zu: ",                                   // LEXICON_LINE_PREFIX
    L"The word contains an invalid UTF-16 surrogate.", // LEXICON_WORD_BAD_SURROGATE
    L"The word cannot be empty.",                    // LEXICON_WORD_EMPTY
    L"The word cannot contain spaces.",              // LEXICON_WORD_WHITESPACE
    L"The word contains an invalid control character.", // LEXICON_WORD_CONTROL_CHAR
    L"The word contains an invalid Unicode character (U+FFFD).", // LEXICON_WORD_BAD_UNICODE
    L"The word is longer than %zu characters (it has %zu).", // LEXICON_WORD_TOO_LONG
    L"Could not convert the word to UTF-16.",        // LEXICON_WORD_CONVERT_FAILED
    L"Unicode normalization failed.",                // LEXICON_WORD_NORMALIZE_FAILED
    L"The word is longer than %zu characters after normalization.", // LEXICON_WORD_TOO_LONG_NORMALIZED
    L"An exclusion must have at least 2 characters.", // LEXICON_EXCL_TOO_SHORT
    L"The exclusion is longer than 128 characters.", // LEXICON_EXCL_TOO_LONG
    L"The exclusion contains a space or an invalid character.", // LEXICON_EXCL_BAD_CHAR
    L"The line is not valid UTF-8.",                 // LEXICON_LINE_NOT_UTF8
    L"UTF-16 decoding failed.",                      // LEXICON_LINE_DECODE_FAILED
    L"The User Dictionary is over its limit of %zu words. It would have %zu words.", // LEXICON_DICT_TOO_MANY
    L"The User Dictionary is too large (limit: %zu UTF-16 units).", // LEXICON_DICT_TOO_LARGE
    L"The exclusion list is over its limit of %zu words. It would have %zu words.", // LEXICON_EXCL_TOO_MANY
    L"Could not auto-restart to drop admin rights.\n"  // ADMIN_DEELEVATION_FAILED
    L"Please exit and relaunch VKey manually.",
    L"Auto-restart stopped. VKey will not relaunch on crash.", // WATCHDOG_STOPPED_BODY
    L"Auto-restart enabled. VKey will relaunch on crash.", // WATCHDOG_ENABLED_BODY
    L"Browser Integration (Browser Host) disabled.", // BROWSER_EXT_STOPPED_BODY
    L"Browser Integration (Browser Host) enabled.\nSupported browsers will automatically connect to VKey.", // BROWSER_EXT_ENABLED_BODY
    L"Your current configuration has been backed up at:\n%s\n\nThe application will automatically close to perform the update.", // UPDATE_BACKUP_SUCCESS
#ifdef VKEY_USE_RUST_ENGINE
    L"VKey Engine required",                         // SPELL_ADVANCED_REQUIRED_TITLE
    L"Advanced mode requires the correct version of vkey_engine.dll. VKey always verifies the file's integrity before loading it.", // SPELL_ADVANCED_DOWNLOAD_PROMPT
    L"Download and install automatically\nDownload the exact engine from GitHub and verify it before use.", // SPELL_ADVANCED_DOWNLOAD_AUTO
    L"Install manually\nOpen the release page in your browser; suitable when a firewall blocks VKey's Internet access.", // SPELL_ADVANCED_INSTALL_MANUAL
    L"Continue with Standard mode\nDo not download or ask again when VKey starts.", // SPELL_ADVANCED_USE_STANDARD
    L"Unable to enable Advanced mode",               // SPELL_ADVANCED_NOT_ENABLED_TITLE
    L"Install VKey Engine manually",                 // SPELL_ADVANCED_MANUAL_TITLE
    L"1. VKey just opened the GitHub Releases page in your browser. Please download both vkey_engine.dll and vkey_engine.dll.sig matching this version. If your browser warns about the .dll, choose Keep.\n\n2. Place both downloaded files in the folder containing VKey.exe:\n", // SPELL_ADVANCED_MANUAL_BODY
    L"3. Return to VKey and select Spell check: Advanced again. VKey will verify the file before loading it.", // SPELL_ADVANCED_MANUAL_FINISH
    L"Open GitHub Releases in your browser again",   // SPELL_ADVANCED_MANUAL_LINK
    L"Open VKey folder",                             // SPELL_ADVANCED_OPEN_FOLDER
    L"Windows could not open this item. Copy the link or path below and open it manually:", // SPELL_ADVANCED_OPEN_TARGET_FAILED
    L"Choose Yes to download automatically, No to install manually, or Cancel to continue with Standard mode.", // SPELL_ADVANCED_FALLBACK_CHOICE
    L"Choose Yes to install manually or No to continue with Standard mode.", // SPELL_ADVANCED_FAILURE_FALLBACK_CHOICE
    L"Downloading and verifying VKey Engine...",     // SPELL_ADVANCED_DOWNLOADING
    L"Unable to download VKey Engine. Check your network connection and try again.", // SPELL_ADVANCED_NETWORK_FAILED
    L"The downloaded VKey Engine does not match the trusted build. Advanced mode was not enabled.", // SPELL_ADVANCED_VERIFY_FAILED
    L"Unable to install vkey_engine.dll next to VKey. Close other VKey instances, check the folder's write permission, and try again.", // SPELL_ADVANCED_INSTALL_FAILED
    L"VKey needs to restart to release VKey Engine from memory.\nDo you want to restart VKey now?",  // SPELL_ADVANCED_CLOSE_APP
    L"Advanced mode uses VKey Engine (Rust).\nRestart VKey so the engine also loads for apps that are already open.\nDo you want to restart VKey now?",  // SPELL_ADVANCED_LOAD_APP
#endif
    L"Delete this shortcut?",                        // MACRO_CONFIRM_DELETE
    L"Delete the %d selected shortcuts?",            // MACRO_CONFIRM_DELETE_MULTI
};

static_assert(sizeof(kVietnamese) / sizeof(kVietnamese[0]) == static_cast<size_t>(StringId::_COUNT),
              "Vietnamese string table size mismatch");
static_assert(sizeof(kEnglish) / sizeof(kEnglish[0]) == static_cast<size_t>(StringId::_COUNT),
              "English string table size mismatch");

void SetLanguage(Language lang) noexcept {
    g_language.store(lang, std::memory_order_relaxed);
}

Language GetLanguage() noexcept {
    return g_language.load(std::memory_order_relaxed);
}

const wchar_t* S(StringId id) noexcept {
    return S(id, GetLanguage());
}

const wchar_t* S(StringId id, Language lang) noexcept {
    auto index = static_cast<uint16_t>(id);
    if (index >= static_cast<uint16_t>(StringId::_COUNT)) return L"";

    return lang == Language::English ? kEnglish[index] : kVietnamese[index];
}

}  // namespace NextKey
