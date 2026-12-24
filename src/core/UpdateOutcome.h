// VKey - Consume installer outcomes independently of housekeeping.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

namespace NextKey {

enum class UpdateOutcome { None, Succeeded, Failed };
inline constexpr auto kUpdateFailedMarker = "_update_failed";
inline constexpr auto kUpdateSucceededMarker = "_update_succeeded";

// The installer records the installed EXE's digest, not merely the presence of
// backup files. A rollback always wins over a stale success receipt.
[[nodiscard]] inline UpdateOutcome ConsumeUpdateOutcome(
    const std::filesystem::path& directory, std::string_view runningExeHash) noexcept {
    try {
        const auto failed = directory / kUpdateFailedMarker;
        const auto succeeded = directory / kUpdateSucceededMarker;
        std::error_code ec;
        if (std::filesystem::exists(failed, ec)) {
            std::filesystem::remove(failed, ec);
            std::filesystem::remove(succeeded, ec);
            return UpdateOutcome::Failed;
        }
        if (ec) return UpdateOutcome::None;
        std::ifstream receipt(succeeded);
        if (!receipt) return UpdateOutcome::None;
        std::string expectedHash;
        std::getline(receipt, expectedHash);
        receipt.close();
        std::filesystem::remove(succeeded, ec);
        if (runningExeHash.size() == 64 && expectedHash == runningExeHash) {
            return UpdateOutcome::Succeeded;
        }
        return UpdateOutcome::Failed;
    } catch (...) {
        return UpdateOutcome::None;
    }
}

/// Whether `fileName` is a binary VKey itself renamed to "*_old" because it was
/// still running. Everything else in the folder belongs to the user.
[[nodiscard]] inline bool IsParkedBinaryName(std::wstring_view fileName) noexcept {
    constexpr std::wstring_view kParked = L"_old";
    const auto matches = [](std::wstring_view text, std::wstring_view expected) {
        return std::equal(text.begin(), text.end(), expected.begin(), expected.end(),
                          [](wchar_t a, wchar_t b) { return towlower(a) == towlower(b); });
    };
    const size_t dot = fileName.rfind(L'.');
    if (dot == std::wstring_view::npos || dot < kParked.size() ||
        !matches(fileName.substr(dot - kParked.size(), kParked.size()), kParked)) {
        return false;
    }
    const std::wstring_view extension = fileName.substr(dot);
    const std::wstring_view name = fileName.substr(0, dot - kParked.size());
    if (matches(extension, L".exe")) {
        // NexusKey_old.exe comes from the updater of the versions with that name.
        return matches(name, L"VKey") || matches(name, L"VKeyClassic") || matches(name, L"NexusKey") ||
               matches(name, L"VKeyWatchdog") || matches(name, L"VKeyBrowserHost");
    }
    // The engine carries MakeParkedDllTimestamp(): several hosts can each keep an old copy.
    constexpr std::wstring_view kEngine = L"vkey_engine_";
    const bool isEngine = name.size() > kEngine.size() && matches(name.substr(0, kEngine.size()), kEngine) &&
        std::all_of(name.begin() + kEngine.size(), name.end(),
                    [](wchar_t c) { return c == L'_' || iswxdigit(c); });
    return matches(extension, L".dll") && (matches(name, L"sciter") || isEngine);
}

}  // namespace NextKey
