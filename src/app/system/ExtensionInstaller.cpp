// VKey - Extension Installer & Downloader
// SPDX-License-Identifier: GPL-3.0-only

#include "system/ExtensionInstaller.h"
#include "core/ReleaseAssetName.h"
#include "core/Version.h"
#include "core/Debug.h"
#include "core/Strings.h"
#include "core/security/ExtensionTrust.h"

#ifdef _WIN32
#include "system/StartupHelper.h"
#include <urlmon.h>
#include <shellapi.h>

#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "shell32.lib")
#endif

namespace NextKey {

namespace {
Security::ExtensionBinary TrustKind(ExtensionType type) noexcept {
    return type == ExtensionType::Watchdog
        ? Security::ExtensionBinary::Watchdog
        : Security::ExtensionBinary::BrowserHost;
}
}

std::wstring ExtensionInstaller::GetExtensionExeName(ExtensionType type) noexcept {
    switch (type) {
        case ExtensionType::Watchdog:
            return L"VKeyWatchdog.exe";
        case ExtensionType::BrowserHost:
            return L"VKeyBrowserHost.exe";
        default:
            return L"";
    }
}

std::wstring ExtensionInstaller::GetExtensionPath(ExtensionType type) noexcept {
#ifdef _WIN32
    const std::wstring dir = GetInstallDirectory();
    if (dir.empty()) return GetExtensionExeName(type);
    return dir + L"\\" + GetExtensionExeName(type);
#else
    return GetExtensionExeName(type);
#endif
}

std::wstring ExtensionInstaller::GetExtensionDownloadUrl(ExtensionType type) {
#ifdef VKEY_LITE_MODE
    const std::wstring_view stem = type == ExtensionType::Watchdog
        ? L"VKeyClassicWatchdog" : L"VKeyClassicBrowserHost";
#else
    const std::wstring_view stem = type == ExtensionType::Watchdog
        ? L"VKeyWatchdog" : L"VKeyBrowserHost";
#endif
    return L"https://github.com/phatMT97/VKey/releases/download/"
           L"v" VKEY_VERSION_WSTR L"/" + ArchReleaseAssetName(stem, L".exe");
}

std::wstring ExtensionInstaller::GetReleasePageUrl() {
    return L"https://github.com/phatMT97/VKey/releases/tag/v" VKEY_VERSION_WSTR;
}

bool ExtensionInstaller::IsInstalledAndTrusted(ExtensionType type) noexcept {
    const std::wstring path = GetExtensionPath(type);
    return Security::IsExtensionTrusted(path, TrustKind(type));
}

#ifdef _WIN32
bool ExtensionInstaller::EnsureInstalledWithUi(ExtensionType type, HWND parentHwnd,
                                               bool* declined) noexcept {
    if (declined) *declined = false;
    const std::wstring exeName = GetExtensionExeName(type);
    const std::wstring path = GetExtensionPath(type);

    // 1. If already present and trusted, nothing more to do
    if (Security::IsExtensionTrusted(path, TrustKind(type))) {
        return true;
    }

    // 2. Check if file is present on disk but failed verification (tampered/fake)
    const bool fileExists = (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES);
    if (fileExists) {
        std::wstring reason;
        (void)Security::VerifyExtensionBinary(path, TrustKind(type), &reason);

        const std::wstring warnMsg = exeName + Localized(
                L" hiện có không khớp với phiên bản VKey này (thường gặp ngay sau khi cập nhật):\n",
                L" does not match this VKey version (common right after an update):\n") +
            reason + Localized(
                L"\n\nBạn có muốn tải lại phiên bản chính thức từ GitHub Release không?",
                L"\n\nDownload the official version again from GitHub Releases?");

        int choice = MessageBoxW(parentHwnd, warnMsg.c_str(),
                                 Localized(L"Cảnh báo an toàn VKey", L"VKey security warning"),
                                 MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON1);
        if (choice != IDYES) {
            if (declined) *declined = true;
            return false;
        }
    } else {
        // File does not exist: prompt to download
        const std::wstring featureName = S(type == ExtensionType::Watchdog
            ? StringId::MENU_EXT_WATCHDOG : StringId::MENU_EXT_BROWSER);

        const std::wstring promptMsg =
            Localized(L"Tiện ích mở rộng \"", L"The extension \"") + featureName +
            Localized(L"\" chưa được cài đặt.\n\nBạn có muốn tải về tệp ",
                      L"\" is not installed.\n\nDownload the official ") + exeName +
            Localized(L" chính thức từ GitHub Release không?", L" from GitHub Releases?");

        int choice = MessageBoxW(parentHwnd, promptMsg.c_str(),
                                 Localized(L"Tiện ích mở rộng VKey", L"VKey extension"),
                                 MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON1);
        if (choice != IDYES) {
            if (declined) *declined = true;
            return false;
        }
    }

    // 3. Download to staging file
    const std::wstring staging = path + L".download.tmp";
    const std::wstring url = GetExtensionDownloadUrl(type);

    NEXTKEY_LOG(L"ExtensionInstaller: downloading %ls from %ls to %ls",
                exeName.c_str(), url.c_str(), staging.c_str());

    HRESULT hr = URLDownloadToFileW(nullptr, url.c_str(), staging.c_str(), 0, nullptr);
    if (FAILED(hr)) {
        DeleteFileW(staging.c_str());
        NEXTKEY_LOG(L"ExtensionInstaller: download failed for %ls (hr=0x%lx)", exeName.c_str(), hr);

        int choice = MessageBoxW(parentHwnd,
            Localized(
                L"Không thể tải về tệp tiện ích mở rộng từ GitHub (lỗi kết nối hoặc phiên bản chưa phát hành).\n\n"
                L"Bạn có muốn mở trang GitHub Releases trên trình duyệt để kiểm tra không?",
                L"Could not download the extension from GitHub (no connection, or this version is not released yet).\n\n"
                L"Open the GitHub Releases page in your browser to check?"),
            Localized(L"Tải tiện ích thất bại", L"Extension download failed"),
            MB_YESNO | MB_ICONERROR | MB_DEFBUTTON1);
        if (choice == IDYES) {
            ShellExecuteW(nullptr, L"open", GetReleasePageUrl().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }
        return false;
    }

    // 4. Verify integrity and signature of downloaded staging file
    std::wstring reason;
    auto trust = Security::VerifyExtensionBinary(staging, TrustKind(type), &reason);
    if (trust != Security::ExtensionTrustResult::Trusted &&
        trust != Security::ExtensionTrustResult::DevBypass) {
        DeleteFileW(staging.c_str());
        NEXTKEY_LOG(L"ExtensionInstaller: staging verification failed for %ls: %ls",
                    exeName.c_str(), reason.c_str());

        MessageBoxW(parentHwnd,
            (Localized(L"Tệp tải về không vượt qua kiểm tra an toàn:\n",
                       L"The downloaded file did not pass the security check:\n") + reason +
             Localized(L"\n\nĐã hủy cài đặt để bảo vệ máy tính của bạn.",
                       L"\n\nThe installation was cancelled to protect your computer.")).c_str(),
            Localized(L"Xác thực thất bại", L"Verification failed"), MB_OK | MB_ICONERROR);
        return false;
    }

    // The browser can still be running the previous companion. A running image can
    // be renamed but not replaced; CleanupOldUpdateFiles() deletes the renamed file.
    if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES &&
        !DeleteFileW(path.c_str())) {
        const std::wstring parked = path.substr(0, path.size() - 4) + L"_old.exe";
        (void)MoveFileExW(path.c_str(), parked.c_str(), MOVEFILE_REPLACE_EXISTING);
    }

    // 5. Activate staging file into destination
    if (!MoveFileExW(staging.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) {
        DeleteFileW(staging.c_str());
        NEXTKEY_LOG(L"ExtensionInstaller: MoveFileExW failed for %ls (err=%lu)",
                    path.c_str(), GetLastError());
        MessageBoxW(parentHwnd,
                    Localized(L"Không thể ghi tệp vào thư mục ứng dụng (vui lòng kiểm tra quyền ghi).",
                              L"Could not write the file to the VKey folder (please check the write permission)."),
                    Localized(L"Lỗi cài đặt", L"Installation error"), MB_OK | MB_ICONERROR);
        return false;
    }

    NEXTKEY_LOG(L"ExtensionInstaller: %ls installed and verified successfully", exeName.c_str());
    return true;
}
#endif // _WIN32

}  // namespace NextKey
