// VKey - Pure decision functions for the per-app mode lock (hard-E / hard-V)
// and the Smart Switch list.
// SPDX-License-Identifier: GPL-3.0-only
//
// "Excluded apps" historically forced English by making the IME fully
// transparent (hook passthrough + TSF dormant). The per-app mode lock
// generalizes this: each listed app is locked to EITHER ForceEnglish (the
// legacy excluded/transparent behaviour) OR ForceVietnamese (force V on focus
// and block the V/E toggle while focused).
//
// Resolution is a pure function of the app's membership in the two config sets
// so it is unit-testable on Linux. FocusOwner::Classify (the Win32 caller)
// feeds the two booleans in and maps the result onto
// FocusClassification::isExcluded / ::isForcedVietnamese.
//
// Precedence: ForceEnglish (excluded) WINS over ForceVietnamese. A corrupted or
// hand-edited config that lists an exe in both sets can never double-lock —
// transparent is the safer default (the user is never locked out of English).
// ConfigSnapshotBuilder also drops any such exe from the forced-V set at build
// time so the two snapshot sets stay disjoint; this precedence is the
// belt-and-suspenders runtime guarantee.

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace NextKey {

enum class PerAppMode : std::uint8_t {
    None,             // no per-app lock — normal V/E (global flag, smart-switch, CJK apply)
    ForceEnglish,     // excluded: transparent passthrough, toggle blocked
    ForceVietnamese,  // force Vietnamese on focus, toggle blocked
};

/// Pure: resolve the per-app lock from set membership. No I/O, no syscalls.
[[nodiscard]] inline PerAppMode DecidePerAppMode(
        bool inExcludedSet, bool inForcedVietnameseSet) noexcept {
    if (inExcludedSet)         return PerAppMode::ForceEnglish;
    if (inForcedVietnameseSet) return PerAppMode::ForceVietnamese;
    return PerAppMode::None;
}

/// Smart Switch: records the mode `exe` was left in. False when the list already
/// says so, as on most window switches: publishing and saving it again would only
/// rewrite config.toml with the same content. A full list is cleared and learned
/// anew, but only to make room for a new app.
[[nodiscard]] inline bool RememberAppMode(
        std::unordered_map<std::wstring, bool>& modes, const std::wstring& exe,
        bool vietnamese, std::size_t maxApps) {
    const auto known = modes.find(exe);
    if (known != modes.end() && known->second == vietnamese) return false;
    if (known == modes.end() && modes.size() >= maxApps) modes.clear();
    modes[exe] = vietnamese;
    return true;
}

}  // namespace NextKey
