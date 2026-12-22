// VKey - Watchdog Controller implementation
// SPDX-License-Identifier: GPL-3.0-only

#include "system/WatchdogController.h"

#ifdef _WIN32

#include "core/SystemConfig.h"
#include "core/Strings.h"
#include "core/Debug.h"
#include "core/config/ConfigManager.h"
#include "core/security/ExtensionTrust.h"
#include "system/StartupHelper.h"
#include "system/ExtensionInstaller.h"

#include <string>

namespace NextKey {

namespace {
constexpr const wchar_t* kAppTitle = L"VKey";
}  // namespace

WatchdogController::~WatchdogController() {
    if (watchdogProcess_) CloseHandle(watchdogProcess_);
}

void WatchdogController::Init(const SystemConfig& systemConfig) {
    if (!systemConfig.watchdogEnabled) return;

    // Watchdog has its own single-instance mutex — duplicate launch is a
    // no-op. Re-launch on every startup means the user doesn't have to log
    // out/in to recover the watchdog after enabling.
    if (!heartbeat_.Start()) {
        NEXTKEY_LOG(L"HeartbeatPublisher start failed — watchdog auto-respawn disabled");
        return;
    }
    // The tray menu must not claim protection that is not running: after an
    // update the companion on disk no longer matches this build's pinned hash.
    enabled_.store(LaunchWatchdogProcess(&watchdogProcess_), std::memory_order_relaxed);
}

void WatchdogController::OfferReinstall(HWND notifyHwnd) {
    if (enabled_.load(std::memory_order_relaxed) ||
        !ConfigManager::LoadSystemConfigOrDefault().watchdogEnabled) {
        return;
    }
    bool declined = false;
    if (!ExtensionInstaller::EnsureInstalledWithUi(ExtensionType::Watchdog, notifyHwnd, &declined)) {
        // No means off. Left on, every later update would ask again.
        // The logon task stays: removing it asks for admin rights, and it exits
        // at once while the setting is off.
        if (declined) TurnOff();
        return;
    }
    enabled_.store(LaunchWatchdogProcess(&watchdogProcess_), std::memory_order_relaxed);
}

void WatchdogController::TurnOff() {
    heartbeat_.SignalGracefulShutdown();
    KillWatchdogProcess();
    if (watchdogProcess_) {
        CloseHandle(watchdogProcess_);
        watchdogProcess_ = nullptr;
    }

    auto cfg = ConfigManager::LoadSystemConfigOrDefault();
    cfg.watchdogEnabled = false;
    (void)ConfigManager::SaveSystemConfig(ConfigManager::GetConfigPath(), cfg);
    enabled_.store(false, std::memory_order_relaxed);

    // Heartbeat consumer is gone — release named events + thread.
    // Stop() joins within ≤100 ms (Sleep granularity in Publisher::Run).
    heartbeat_.Stop();
}

void WatchdogController::Toggle(HWND notifyHwnd) {
    if (enabled_.load(std::memory_order_relaxed)) {
        TurnOff();
        RemoveWatchdogScheduledTask();
        MessageBoxW(notifyHwnd,
                    S(StringId::WATCHDOG_STOPPED_BODY),
                    kAppTitle, MB_OK | MB_ICONINFORMATION);
    } else {
        // Ensure VKeyWatchdog.exe is installed and verified
        if (!ExtensionInstaller::EnsureInstalledWithUi(ExtensionType::Watchdog, notifyHwnd)) {
            return;
        }

        // Task Scheduler register prompts UAC. If user denies, leave the
        // config flag false (menu still reads "Bật…") and bail.
        if (!CreateWatchdogScheduledTask()) {
            NEXTKEY_LOG(L"Watchdog enable: Task Scheduler register failed (UAC denied?)");
            return;
        }

        auto cfg = ConfigManager::LoadSystemConfigOrDefault();
        cfg.watchdogEnabled = true;
        (void)ConfigManager::SaveSystemConfig(ConfigManager::GetConfigPath(), cfg);
        enabled_.store(true, std::memory_order_relaxed);

        if (!heartbeat_.Start()) {
            NEXTKEY_LOG(L"HeartbeatPublisher start failed on toggle ON — watchdog auto-respawn disabled");
        }

        (void)LaunchWatchdogProcess(&watchdogProcess_);

        MessageBoxW(notifyHwnd,
                    S(StringId::WATCHDOG_ENABLED_BODY),
                    kAppTitle, MB_OK | MB_ICONINFORMATION);
    }
}

void WatchdogController::SignalGracefulShutdown() noexcept {
    heartbeat_.SignalGracefulShutdown();
    // Keep the publisher's event handles alive until our child has observed
    // quit, including a quit immediately after CreateProcess. Never leave a
    // newly scheduled supervisor to start after the last publisher handle dies.
    if (watchdogProcess_ && WaitForSingleObject(watchdogProcess_, 3000) == WAIT_TIMEOUT) {
        (void)TerminateProcess(watchdogProcess_, 0);
        (void)WaitForSingleObject(watchdogProcess_, 1000);
    }
}

int WatchdogController::RunScheduledTask() noexcept {
    const auto cfg = ConfigManager::LoadSystemConfigOrDefault();
    if (!cfg.watchdogEnabled) return 0;
    return LaunchWatchdogProcess() ? 0 : 1;
}

bool WatchdogController::LaunchWatchdogProcess(HANDLE* processHandle) noexcept {
    std::wstring dir = GetInstallDirectory();
    if (dir.empty()) {
        return false;
    }
    std::wstring wdPath = dir + L"\\VKeyWatchdog.exe";
    if (!Security::IsExtensionTrusted(wdPath, Security::ExtensionBinary::Watchdog)) {
        NEXTKEY_LOG(L"LaunchWatchdogProcess: untrusted or invalid binary at %ls — aborted",
                    wdPath.c_str());
        return false;
    }

    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (CreateProcessW(wdPath.c_str(), nullptr, nullptr, nullptr, FALSE,
                       0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        if (processHandle) {
            if (*processHandle) CloseHandle(*processHandle);
            *processHandle = pi.hProcess;
        } else {
            CloseHandle(pi.hProcess);
        }
        return true;
    }
    return false;
}

void WatchdogController::KillWatchdogProcess() noexcept {
    // Same-user same-session — no UAC required for taskkill.
    // TODO(perf): WaitForSingleObject(3000) blocks the tray-menu thread —
    // up to 3 s UI freeze on toggle-off. Move to a worker thread when the
    // UI-thread budget on tray menus becomes a priority.
    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    wchar_t cmd[] = L"taskkill /F /IM VKeyWatchdog.exe";
    if (CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE,
                       CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 3000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

}  // namespace NextKey

#endif  // _WIN32
