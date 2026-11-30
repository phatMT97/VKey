// src/app/output/Internal.cpp
//
// Definitions for the test seams declared in Internal.h. Pointers init
// to real Win32 APIs at static-init time.
#include "Internal.h"

namespace NextKey::Output::Internal {

namespace {

struct ActiveSynthBatch;
thread_local ActiveSynthBatch* activeSynthBatch = nullptr;

struct ActiveSynthBatch {
    const INPUT* events;
    UINT count;
    UINT next = 0;
    ActiveSynthBatch* previous;

    ActiveSynthBatch(const INPUT* input, UINT size) noexcept
        : events(input), count(size), previous(activeSynthBatch) {
        activeSynthBatch = this;
    }
    ~ActiveSynthBatch() noexcept { activeSynthBatch = previous; }
    ActiveSynthBatch(const ActiveSynthBatch&) = delete;
    ActiveSynthBatch& operator=(const ActiveSynthBatch&) = delete;
};

struct NativePrefixFocusCache {
    HWND foreground = nullptr;
    HWND focusHwnd = nullptr;
    DWORD focusedThread = 0;
    DWORD lastProbeTick = 0;
};

constexpr DWORD kNativePrefixFocusCacheTtlMs = 1000;
thread_local NativePrefixFocusCache g_nativePrefixFocusCache{};

HKL QueryNativePrefixLayout() noexcept {
    const HWND foreground = ::GetForegroundWindow();
    if (foreground == nullptr) return nullptr;
    const DWORD now = ::GetTickCount();
    if (g_nativePrefixFocusCache.foreground == foreground &&
        g_nativePrefixFocusCache.focusedThread != 0 &&
        ::IsWindow(g_nativePrefixFocusCache.focusHwnd) &&
        (now - g_nativePrefixFocusCache.lastProbeTick) < kNativePrefixFocusCacheTtlMs) {
        return ::GetKeyboardLayout(g_nativePrefixFocusCache.focusedThread);
    }
    const DWORD foregroundThread = ::GetWindowThreadProcessId(foreground, nullptr);
    if (foregroundThread == 0) return nullptr;
    GUITHREADINFO info{};
    info.cbSize = sizeof(info);
    if (::GetGUIThreadInfo(foregroundThread, &info) == FALSE || info.hwndFocus == nullptr) {
        return nullptr;
    }
    const DWORD focusedThread = ::GetWindowThreadProcessId(info.hwndFocus, nullptr);
    if (focusedThread == 0) return nullptr;
    g_nativePrefixFocusCache = {foreground, info.hwndFocus, focusedThread, now};
    return ::GetKeyboardLayout(focusedThread);
}

struct NativePrefixKey {
    WORD vk{};
    WORD scan{};
};

struct NativePrefixLayoutCache {
    HKL layout = nullptr;
    bool isCjk = false;
    struct Candidate {
        WORD scan = 0;
        bool probed = false;
        bool valid = false;
    };
    std::array<Candidate, 3> candidates{};  // 'A', 'B', 'C'
};

thread_local NativePrefixLayoutCache g_nativePrefixCache{};

NativePrefixKey SelectNativePrefix() noexcept {
    HKL layout = nullptr;
    constexpr std::array<WORD, 3> kCandidates = {kNativePrintablePrefixVk, WORD{'B'}, WORD{'C'}};
    for (std::size_t idx = 0; idx < kCandidates.size(); ++idx) {
        const WORD vk = kCandidates[idx];
        if (IsInFlightKeyDown(vk) || (g_getAsyncKeyState(vk) & 0x8000) != 0) continue;
        if (layout == nullptr) {
            layout = g_nativePrefixLayout();
            if (layout == nullptr) return {};
            if (g_nativePrefixCache.layout != layout) {
                g_nativePrefixCache = {};
                g_nativePrefixCache.layout = layout;
                // An IME can compose native letters even when ToUnicodeEx maps
                // them to ASCII. Do not assume one deletable unit on CJK layouts.
                const WORD language = PRIMARYLANGID(LOWORD(reinterpret_cast<ULONG_PTR>(layout)));
                g_nativePrefixCache.isCjk =
                    (language == LANG_JAPANESE || language == LANG_CHINESE || language == LANG_KOREAN);
            }
            if (g_nativePrefixCache.isCjk) {
                return {};
            }
        }
        auto& cached = g_nativePrefixCache.candidates[idx];
        if (cached.probed) {
            if (cached.valid) return {vk, cached.scan};
            continue;
        }
        const auto scan = static_cast<WORD>(g_mapVirtualKeyEx(vk, MAPVK_VK_TO_VSC, layout));
        if (scan == 0) {
            cached.probed = true;
            cached.valid = false;
            continue;
        }
        BYTE state[256]{};
        bool valid = true;
        for (const BYTE caps : {BYTE{0}, BYTE{1}}) {
            state[VK_CAPITAL] = caps;
            wchar_t text[4]{};
            // Flag 0x4 preserves the keyboard buffer/dead-key state (Win10+).
            const int length = g_toUnicodeEx(vk, scan, state, text, 4, 0x4, layout);
            if (length != 1 || (text[0] != vk && text[0] != vk + (L'a' - L'A'))) {
                valid = false;
                break;
            }
        }
        cached.probed = true;
        cached.valid = valid;
        cached.scan = valid ? scan : WORD{0};
        if (valid) {
            return {vk, scan};
        }
    }
    return {};
}

}  // namespace

SendInputFn           g_sendInput           = ::SendInput;
GetAsyncKeyStateFn    g_getAsyncKeyState    = ::GetAsyncKeyState;
SendMessageWFn        g_sendMessageW        = ::SendMessageW;
SendMessageTimeoutWFn g_sendMessageTimeoutW = ::SendMessageTimeoutW;
SleepFn               g_sleep               = ::Sleep;
SynthCounterFn        g_synthCounterCallback = nullptr;
SynthEventsDispatchedFn g_synthEventsDispatchedCallback = nullptr;
SynthEventsRollbackFn   g_synthEventsRollbackCallback   = nullptr;
NativePrefixLayoutFn g_nativePrefixLayout  = QueryNativePrefixLayout;
MapVirtualKeyExWFn   g_mapVirtualKeyEx     = ::MapVirtualKeyExW;
ToUnicodeExFn        g_toUnicodeEx         = ::ToUnicodeEx;
thread_local std::uint8_t g_inFlightPrefixKeys = 0;

void InvalidateNativePrefixFocusCache() noexcept {
    g_nativePrefixFocusCache = {};
}

void ResetNativePrefixCacheForTesting() noexcept {
    InvalidateNativePrefixFocusCache();
    g_nativePrefixCache = {};
}

SuggestionDismissalPlan PrepareSuggestionDismissal(
        SuggestionDismissalPolicy policy, std::size_t bsCount,
        std::wstring_view text, bool suggestKeepChars) noexcept {
    auto plan = PlanSuggestionDismissal(policy, bsCount, text, suggestKeepChars);
    if (plan.prefixVk == 0) return plan;
    const auto key = SelectNativePrefix();
    if (key.vk == 0) {
        return PlanSuggestionDismissal(SuggestionDismissalPolicy::None,
                                       bsCount, text, suggestKeepChars);
    }
    plan.prefixVk = key.vk;
    plan.prefixScan = key.scan;
    return plan;
}

bool TrackedSendInput(INPUT* events, UINT count, UINT* sentCount) noexcept {
    ActiveSynthBatch batch(events, count);
    // Pre-increment the synth counter BEFORE SendInput. The Win32
    // callback fires synchronously during SendInput on the same thread —
    // if we incremented after, the LL hook proc could decrement the
    // counter for our just-dispatched events before we'd added them,
    // leaving synthEventsPending_ negative-leaning until watchdog reset.
    if (g_synthCounterCallback && count > 0) {
        g_synthCounterCallback(static_cast<int>(count));
    }
    if (g_synthEventsDispatchedCallback && count > 0) {
        g_synthEventsDispatchedCallback(events, count);
    }
    UINT sent = g_sendInput(count, events, sizeof(INPUT));
    if (sentCount != nullptr) *sentCount = sent;
    if (sent < count) {
        if (g_synthCounterCallback) {
            // Compensate: the (count - sent) events never reached the OS
            // queue, so they won't round-trip through the hook to balance
            // the pre-increment. Subtract them out to keep the counter true.
            g_synthCounterCallback(-static_cast<int>(count - sent));
        }
        if (g_synthEventsRollbackCallback) {
            // Issue 4: Rollback unsent events from the echo buffer so they
            // do not linger and falsely match external injected events.
            g_synthEventsRollbackCallback(events + sent, count - sent);
        }
    }
    return sent == count;
}

bool ConsumeActiveSynthEvent(DWORD vk, DWORD scan, bool isUp) noexcept {
    for (auto* batch = activeSynthBatch; batch; batch = batch->previous) {
        while (batch->next < batch->count &&
               batch->events[batch->next].type != INPUT_KEYBOARD) {
            ++batch->next;
        }
        if (batch->next == batch->count) continue;
        const auto& key = batch->events[batch->next].ki;
        const DWORD expectedVk = (key.dwFlags & KEYEVENTF_UNICODE) != 0
            ? VK_PACKET : key.wVk;
        if (vk == expectedVk && isUp == ((key.dwFlags & KEYEVENTF_KEYUP) != 0) &&
            scan == key.wScan) {
            ++batch->next;
            return true;
        }
    }
    return false;
}

}  // namespace NextKey::Output::Internal
