// VKey - Per-architecture release asset names
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <string>
#include <string_view>

namespace NextKey {

enum class ReleaseArch { X64, Arm64 };

#if defined(_M_ARM64)
inline constexpr ReleaseArch kBuildReleaseArch = ReleaseArch::Arm64;
#else
inline constexpr ReleaseArch kBuildReleaseArch = ReleaseArch::X64;
#endif

// One release carries every loose asset once per architecture. x64 keeps the
// unsuffixed names it has always shipped under, because v4.4.0 and older
// clients request them by exactly that name.
[[nodiscard]] inline std::wstring ArchReleaseAssetName(std::wstring_view stem,
                                                       std::wstring_view extension,
                                                       ReleaseArch arch = kBuildReleaseArch) {
    std::wstring name(stem);
    if (arch == ReleaseArch::Arm64) name += L"-arm64";
    name += extension;
    return name;
}

} // namespace NextKey
