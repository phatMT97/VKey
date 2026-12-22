// VKey - Tells browser native-messaging processes apart from the app (Windows-only)
// SPDX-License-Identifier: GPL-3.0-only
//
// Browsers launch VKey.exe itself as the native-messaging host and keep it alive
// for as long as the extension is connected. By name and path it is identical to
// the running app, so the updater waited for it until it timed out and the
// watchdog took it for a live VKey after a crash.

#pragma once

#ifdef _WIN32
#include <Windows.h>

#include <string>

namespace NextKey {

[[nodiscard]] inline std::wstring NativeHostMarkerName(DWORD processId) {
    return L"Local\\VKeyNativeHost." + std::to_wstring(processId);
}

/// Held by a native-messaging process for its whole lifetime.
class NativeHostMarker {
public:
    NativeHostMarker()
        : event_(CreateEventW(nullptr, TRUE, FALSE,
                              NativeHostMarkerName(GetCurrentProcessId()).c_str())) {}
    ~NativeHostMarker() {
        if (event_) CloseHandle(event_);
    }
    NativeHostMarker(const NativeHostMarker&) = delete;
    NativeHostMarker& operator=(const NativeHostMarker&) = delete;

private:
    HANDLE event_ = nullptr;
};

[[nodiscard]] inline bool IsNativeHostProcess(DWORD processId) {
    HANDLE event = OpenEventW(SYNCHRONIZE, FALSE, NativeHostMarkerName(processId).c_str());
    if (!event) return false;
    CloseHandle(event);
    return true;
}

}  // namespace NextKey
#endif
