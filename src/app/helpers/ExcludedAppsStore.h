// VKey - Excluded / Forced-VN app list store
// SPDX-License-Identifier: GPL-3.0-only
//
// Pure data logic for the per-app E/V list, shared by the Sciter dialog
// (ExcludedAppsDialog) and the Classic dialog (ClassicExcludedAppsDialog).
// The TSF app dialogs share the import-file parsing.
// UI reactions (message boxes, list controls, prompts) stay per call site —
// same split as the ParseConfigLines note in AppHelpers.h.

#pragma once

#include "core/config/ConfigManager.h"
#include "core/PathUtil.h"
#include "core/WinStrings.h"
#include "helpers/AppHelpers.h"

#include <algorithm>
#include <cstddef>
#include <istream>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace NextKey {

/// (exe basename, lowercase, mode). Mode values match the dialogs'
/// kModeE / kModeV: 0 = E (excluded/English), 1 = force-Vietnamese.
using TaggedAppList = std::vector<std::pair<std::wstring, int>>;

inline constexpr int kTaggedModeE = 0;
inline constexpr int kTaggedModeV = 1;

/// True for any of VKey's own exe names — never allowed in app lists
/// (Sciter + Lite + Classic; VKeyLite ships with OUTPUT_NAME=VKeyClassic).
[[nodiscard]] inline bool IsVKeyOwnExe(const std::wstring& lowerName) noexcept {
    return lowerName == L"vkey.exe" || lowerName == L"vkeylite.exe" ||
           lowerName == L"vkeyclassic.exe";
}

/// Load excluded (E) + forced-VN (V) apps as one tagged list, disjoint by
/// name (excluded wins — mirror ConfigSnapshotBuilder), sorted by name.
[[nodiscard]] inline TaggedAppList LoadTaggedAppList() {
    const auto path = ConfigManager::GetConfigPath();
    TaggedAppList list;
    for (auto& e : ConfigManager::LoadAllExcludedApps(path)) {
        list.emplace_back(std::move(e), kTaggedModeE);
    }
    for (auto& v : ConfigManager::LoadForcedVnApps(path)) {
        bool dup = false;
        for (auto& a : list) { if (a.first == v) { dup = true; break; } }
        if (!dup) list.emplace_back(std::move(v), kTaggedModeV);
    }
    std::sort(list.begin(), list.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    return list;
}

/// Partition the tagged list back into the two TOML arrays, save both,
/// and signal the running engine.
inline void SaveTaggedAppList(const TaggedAppList& list) {
    std::vector<std::wstring> excluded, forcedVn;
    for (auto& app : list) {
        (app.second == kTaggedModeV ? forcedVn : excluded).push_back(app.first);
    }
    const auto path = ConfigManager::GetConfigPath();
    (void)ConfigManager::SaveExcludedApps(path, excluded);
    (void)ConfigManager::SaveForcedVnApps(path, forcedVn);
    SignalConfigChange();
}

/// Lowercase exe name in one import-file line (a name or a path); empty when the line
/// cannot name a file, as in a file that is not an app list.
[[nodiscard]] inline std::wstring AppNameFromImportLine(const std::string& utf8Line) {
    if (HasControlChar(utf8Line)) return {};
    std::wstring name = ToLowerAscii(AppNameFromInput(Utf8ToWide(utf8Line)));
    if (name.find_first_of(L"<>:|?*") != std::wstring::npos) return {};
    return name;
}

/// Merge one import-file line into the list; false when it holds no app name.
/// Per-app mode tag (D4):
/// "name|V" → force-V, plain "name" → E — untagged lines stay E so files
/// exported before this feature import unchanged. Dedup by name → update mode.
inline bool MergeTaggedAppLine(TaggedAppList& list, const std::string& utf8Line) {
    std::string entry = utf8Line;
    int mode = kTaggedModeE;
    auto bar = entry.find_last_of('|');
    if (bar != std::string::npos) {
        const std::string tag = entry.substr(bar + 1);
        if (tag == "V" || tag == "v") mode = kTaggedModeV;
        entry.erase(bar);
    }
    std::wstring lower = AppNameFromImportLine(entry);
    if (lower.empty()) return false;
    for (auto& a : list) {
        if (a.first == lower) { a.second = mode; return true; }
    }
    list.emplace_back(std::move(lower), mode);
    return true;
}

/// Merge every line of an import file; returns how many held an app name.
[[nodiscard]] inline size_t ImportTaggedApps(std::istream& input, TaggedAppList& list) {
    size_t count = 0;
    ParseConfigLines(input, [&](const std::string& line) {
        if (MergeTaggedAppLine(list, line)) ++count;
    });
    return count;
}

/// The same for a list without modes (the TSF apps).
[[nodiscard]] inline size_t ImportAppNames(std::istream& input, std::vector<std::wstring>& list) {
    size_t count = 0;
    ParseConfigLines(input, [&](const std::string& line) {
        std::wstring name = AppNameFromImportLine(line);
        if (name.empty()) return;
        ++count;
        if (std::find(list.begin(), list.end(), name) == list.end()) list.push_back(std::move(name));
    });
    return count;
}

/// Write the export-file format: comment header + sorted "name" / "name|V" lines.
inline void WriteTaggedAppList(std::ostream& out, TaggedAppList list) {
    out << ";VKey Excluded Apps (name = English/excluded, name|V = force Vietnamese)\n";
    std::sort(list.begin(), list.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    for (auto& app : list) {
        out << WideToUtf8(app.first);
        if (app.second == kTaggedModeV) out << "|V";
        out << "\n";
    }
}

}  // namespace NextKey
