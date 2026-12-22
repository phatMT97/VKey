// VKey - Pure decision for adopting V/E mode changes made through SharedState
// SPDX-License-Identifier: GPL-3.0-only
//
// SharedState carries the EFFECTIVE mode: English inside an excluded app,
// Vietnamese inside an app locked to it. HookEngine keeps the user's own mode
// separately and must not read its published value back as a user toggle, or a
// visit to an excluded app turns the next app English.

#pragma once

#include <cstdint>

namespace NextKey {

constexpr std::int8_t kNoPublishedMode = -1;

/// True when another process (the TSF DLL) changed the shared mode.
///
/// `published` is what HookEngine last wrote; `effective` is what it would write
/// now. Both are needed: while leaving an excluded app the flags have moved but
/// the new mode is not published yet, and right after publishing the opposite
/// holds. In either window the shared value still matches one of the two.
[[nodiscard]] constexpr bool ShouldAdoptSharedMode(
    bool shared, std::int8_t published, bool effective) noexcept {
    const bool matchesPublished =
        published != kNoPublishedMode && shared == (published != 0);
    return shared != effective && !matchesPublished;
}

}  // namespace NextKey
