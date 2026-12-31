// MemoryRest.h - when the typing process gives back memory that typing does not need.
// SPDX-License-Identifier: GPL-3.0-only
//
// Pure C++, Linux-portable. A process keeps every page that it has touched until
// Windows runs short of memory. The start, a settings reload and the tray menu
// touch far more than a key does. When one of them is over, all pages go back
// once, and the process gets again what it touches from then on.
//
// What typing has touched stays, however long the user pauses. A page that went
// back stays in RAM only until somebody else needs the room, a game that loads
// for example. Then the first key after the pause would wait for the disk, and
// it would do so inside the keyboard hook.

#pragma once

#include <cstdint>

#ifdef _WIN32
#include <Windows.h>
#endif

namespace NextKey {

/// The start, or a reload of the settings, is over after this if nobody types.
inline constexpr std::uint64_t kRestAfterWorkMs = 5'000;

/// By then everything is over that the start has set going: VKey looks for an update
/// after 30 s, and Windows ends a helper thread when it had nothing to do for some
/// time, which wakes every DLL once more.
inline constexpr std::uint64_t kStartIsOverMs = 120'000;

/// So long after the tray menu has closed, when the command from it is done.
inline constexpr std::uint32_t kRestAfterMenuMs = 3'000;

/// With less RAM than this left for everybody, the pages stay where they are: they
/// would be gone too soon.
inline constexpr std::uint64_t kRestNeedsFreeBytes = std::uint64_t{1} << 30;

/// Tells when memory goes back: soon after the start and once more when all of it is
/// over, and once after every reload. On the worker thread only.
class RestClock {
public:
    /// Something has just touched much more than a key does.
    constexpr void NoteWork(std::uint64_t nowMs) noexcept {
        workedAtMs_ = nowMs;
        hasWorked_ = true;
    }

    /// Asked at every tick. `lastActivityMs` begins with the time of the launch.
    [[nodiscard]] constexpr bool IsDue(std::uint64_t nowMs, std::uint64_t lastActivityMs) noexcept {
        if (startedAtMs_ == 0) startedAtMs_ = nowMs;
        if (!isStartOver_ && nowMs >= startedAtMs_ + kStartIsOverMs) {
            isStartOver_ = true;
            NoteWork(nowMs);
        }
        const std::uint64_t since = lastActivityMs > workedAtMs_ ? lastActivityMs : workedAtMs_;
        if (!hasWorked_ || nowMs < since + kRestAfterWorkMs) return false;
        hasWorked_ = false;
        return true;
    }

private:
    std::uint64_t startedAtMs_ = 0;
    std::uint64_t workedAtMs_ = 0;
    bool hasWorked_ = true;  // the start
    bool isStartOver_ = false;
};

#ifdef _WIN32
/// Callable from any thread but the hook thread, which has better things to do.
inline void GiveMemoryBack() noexcept {
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (!GlobalMemoryStatusEx(&memory) || memory.ullAvailPhys < kRestNeedsFreeBytes) return;
    // Both sizes at their largest value ask for exactly this and leave the limits as they are.
    (void)SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
}
#endif

}  // namespace NextKey
