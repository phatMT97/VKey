// src/app/output/ClipboardInjector.cpp
#include "ClipboardInjector.h"
#include "Internal.h"
#include "Win32SendInputInjector.h"
#include <algorithm>
#include <atomic>
#include <vector>
#include <string>

namespace NextKey::Output {

// Single-instance assumption: HookEngine constructs one ClipboardInjector
// per focus change (replacing the previous injector_ shared_ptr). The save
// → write → restore lifecycle is bounded by the SetTimer 200ms callback
// (RestoreTimerProc), so file-scope state is safe; if multi-instance is
// ever needed (e.g., parallel hook threads), promote to class members.
//
// Only CF_UNICODETEXT is preserved across the restore cycle — images and
// other formats on the clipboard are lost after the first injection.
// Acceptable trade-off for opt-in clipboard-based injection.
//
// SECURITY: Clipboard listeners (apps using `SetClipboardViewer` /
// `AddClipboardFormatListener`) WILL see our injected text — the
// `ExcludeClipboardContentFromMonitorProcessing` format only blocks Windows
// Clipboard History, not third-party listeners. Unavoidable when using the clipboard
// for IPC; same exposure surface as if the user had typed the text via
// clipboard paste themselves.
namespace {
std::wstring       g_originalClipText;
bool               g_hasOriginalClip = false;
UINT_PTR           g_restoreTimerId  = 0;
// Sequence number captured right after our last clipboard write. If
// GetClipboardSequenceNumber() drifts from this value, someone else
// (typically the user pressing Ctrl+C) has touched the clipboard since —
// we must NOT clobber their copy on restore.
std::atomic<DWORD> g_lastWrittenSeq{0};

}  // namespace

// Best-effort restore of g_originalClipText. Skips silently if a third party
// (user Ctrl+C, clipboard manager) touched the clipboard since our last write,
// or if we can't acquire the clipboard lock. Caller is responsible for
// clearing g_originalClipText / g_hasOriginalClip afterward — this helper
// does not, so it composes cleanly with both the timer-driven and the inline
// fallback restore sites.
static void RestoreOriginalClipboardIfSeqMatches(DWORD ourSeq) noexcept {
    if (GetClipboardSequenceNumber() != ourSeq) return;
    if (!OpenClipboard(nullptr)) return;
    // TOCTOU: someone may have raced us between the pre-check above and the
    // lock acquisition. Re-check inside the lock before EmptyClipboard wipes
    // anything.
    if (GetClipboardSequenceNumber() != ourSeq) {
        CloseClipboard();
        return;
    }
    EmptyClipboard();
    if (!g_originalClipText.empty()) {
        size_t byteCount = (g_originalClipText.length() + 1) * sizeof(wchar_t);
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, byteCount);
        if (hMem) {
            void* p = GlobalLock(hMem);
            memcpy(p, g_originalClipText.data(), byteCount);
            GlobalUnlock(hMem);
            // SetClipboardData transfers HGLOBAL ownership on success;
            // on failure the caller still owns it (Win32 docs).
            if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
                GlobalFree(hMem);
            }
        }
    }
    CloseClipboard();
}

static VOID CALLBACK RestoreTimerProc(HWND, UINT, UINT_PTR idEvent, DWORD) {
    if (idEvent != g_restoreTimerId) return;
    KillTimer(nullptr, g_restoreTimerId);
    g_restoreTimerId = 0;

    if (!g_hasOriginalClip) return;

    RestoreOriginalClipboardIfSeqMatches(g_lastWrittenSeq.load(std::memory_order_relaxed));

    g_originalClipText.clear();
    g_hasOriginalClip = false;
}

// Puts `text` on the clipboard, marked so Windows keeps it out of Win+V
// history and cloud sync. False means the clipboard does NOT hold `text`.
static bool WriteClipboardText(std::wstring_view text) noexcept {
    // PERF NOTE (Rule 11.3): OpenClipboard is a kernel call that may block
    // briefly if another process holds the clipboard. This runs on the LL
    // hook callback path; combined with the 15ms settle Sleep in Replace it
    // approaches but stays under Windows' default 300ms LowLevelHooksTimeout.
    // Acceptable for opt-in per-app injection; if a host repeatedly trips
    // the timeout, surface as a watchdog log + advise switching the app
    // override back to SendInput.
    if (!OpenClipboard(nullptr)) return false;
    EmptyClipboard();

    bool written = false;
    const size_t byteCount = (text.length() + 1) * sizeof(wchar_t);
    if (HGLOBAL hText = GlobalAlloc(GMEM_MOVEABLE, byteCount)) {
        if (void* p = GlobalLock(hText)) {
            memcpy(p, text.data(), text.length() * sizeof(wchar_t));
            static_cast<wchar_t*>(p)[text.length()] = L'\0';
            GlobalUnlock(hText);
            written = SetClipboardData(CF_UNICODETEXT, hText) != nullptr;
        }
        if (!written) GlobalFree(hText);  // ownership stays with us on failure
    }

    // Must be this exact name — the shorter "ExcludeClipboardContentFromMonitor"
    // is not a format Windows knows, and text marked with it still lands in
    // Win+V history (measured on Windows 11 24H2).
    static const UINT excludeFormat =
        RegisterClipboardFormatW(L"ExcludeClipboardContentFromMonitorProcessing");
    if (written && excludeFormat) {
        if (HGLOBAL hFlag = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DWORD))) {
            if (!SetClipboardData(excludeFormat, hFlag)) GlobalFree(hFlag);
        }
    }

    CloseClipboard();

    // Snapshot even on failure: EmptyClipboard already wiped the user's copy,
    // so the restore timer has to recognise the clipboard as ours.
    g_lastWrittenSeq.store(GetClipboardSequenceNumber(), std::memory_order_relaxed);
    return written;
}

// Fires 200ms after the LAST injection.
static void ScheduleClipboardRestore() noexcept {
    if (!g_hasOriginalClip) return;
    g_restoreTimerId = SetTimer(nullptr, 0, 200, RestoreTimerProc);
    if (g_restoreTimerId == 0) {
        // Timer failed — fall back to inline restore. Helper skips silently
        // on seq drift or lock-acquire failure; either way we drop the cache
        // so the user keeps whatever they last copied.
        RestoreOriginalClipboardIfSeqMatches(g_lastWrittenSeq.load(std::memory_order_relaxed));
        g_originalClipText.clear();
        g_hasOriginalClip = false;
    }
}

// Win32SendInputInjector sends one batch per call and refuses, sending nothing,
// what does not fit in it. A macro line of up to 200 characters reaches this
// channel in one call, so the keystroke path splits the text. The Backspaces
// are never split: an oversized count is a caller bug and must stay refused.
static bool TypeInBatches(Win32SendInputInjector& keystrokes, std::size_t bsCount,
                          std::wstring_view text, unsigned short reinjectVk) noexcept {
    const std::size_t maxKeystrokes = keystrokes.MaxKeystrokesPerReplace();
    if (bsCount > maxKeystrokes) return false;
    do {
        std::size_t length = (std::min)(text.size(), maxKeystrokes - bsCount);
        const bool splitsSurrogatePair = length > 0 && length < text.size()
            && text[length - 1] >= 0xD800 && text[length - 1] <= 0xDBFF;
        if (splitsSurrogatePair) --length;
        if (!keystrokes.Replace(bsCount, text.substr(0, length), reinjectVk)) return false;
        text.remove_prefix(length);
        reinjectVk = 0;
        bsCount = 0;
    } while (!text.empty());
    return true;
}

bool ClipboardInjector::Replace(std::size_t bsCount, std::wstring_view text,
                                unsigned short reinjectVk) noexcept {
    // reinjectVk is reachable here despite OutputDispatcher's clipboard branch
    // handling it separately: that branch keys off `useClipboardPaste_`
    // (= localClipboard, auto-detected VB6) while the factory picks this
    // injector off `localUseClipboardInjector` (= the per-app "send method =
    // Clipboard" override). A user setting that override on a non-VB6 app
    // lands here through the generic branch, which does NOT subtract the
    // compensating backspace — so dropping the VK would over-delete one char.
    if (bsCount == 0 && text.empty() && reinjectVk == 0) return true;

    // Keystroke delivery for everything that needs no clipboard IPC. Shares
    // the SendInput channel's held-modifier handling (Shift+BS / Ctrl+BS).
    Win32SendInputInjector keystrokes(SuggestionDismissalPolicy::None);
    if (text.empty()) return TypeInBatches(keystrokes, bsCount, text, reinjectVk);

    // ── Full clipboard injection path ──

    // Cancel pending restore timer (we'll set a new one after this paste)
    if (g_restoreTimerId) {
        KillTimer(nullptr, g_restoreTimerId);
        g_restoreTimerId = 0;
    }

    // 1. Save original clipboard text — first injection per word, OR refresh
    // when the user has copied something between our previous injection and
    // this one (mid-word Ctrl+C). Detected via sequence-number drift.
    const bool clipboardTouchedSinceOurWrite =
        GetClipboardSequenceNumber() != g_lastWrittenSeq.load(std::memory_order_relaxed);
    if (!g_hasOriginalClip || clipboardTouchedSinceOurWrite) {
        g_originalClipText.clear();
        g_hasOriginalClip = false;
        if (OpenClipboard(nullptr)) {
            HANDLE hData = GetClipboardData(CF_UNICODETEXT);
            if (hData) {
                const wchar_t* pText = static_cast<const wchar_t*>(GlobalLock(hData));
                if (pText) {
                    g_originalClipText = pText;
                    GlobalUnlock(hData);
                }
            }
            CloseClipboard();
            g_hasOriginalClip = true;
        }
    }

    // 2. Write our text to the clipboard. Without a saved original we must not
    // overwrite (the restore would wipe the user's copy), and without our text
    // on the clipboard Ctrl+V would paste whatever the user copied last into
    // the word being typed. Either way: type the text instead.
    if (!g_hasOriginalClip || !WriteClipboardText(text)) {
        const bool typed = TypeInBatches(keystrokes, bsCount, text, reinjectVk);
        ScheduleClipboardRestore();
        return typed;
    }

    // 3. Build input sequence: re-inject + Backspaces + Ctrl+V, with the
    // user's held modifiers lifted around it — otherwise Shift turns the
    // chord into Ctrl+Shift+V and the Backspaces into Shift/Ctrl+BS. The
    // bsCount floor makes QueryHeldModifiers report Shift even for a pure
    // paste; the game key keeps the modifiers, as on the SendInput channel.
    const std::size_t reinjectCount = reinjectVk != 0 ? 1u : 0u;
    const auto heldMods = Internal::QueryHeldModifiers(
        bsCount > 0 ? bsCount : 1, text, reinjectCount != 0);

    std::vector<INPUT> inputs(reinjectCount + heldMods.count * 2 + bsCount * 2 + 4);
    std::size_t i = 0;
    if (reinjectCount != 0) inputs[i++] = Internal::MakeKeyEvent(reinjectVk, false);
    for (std::size_t k = 0; k < heldMods.count; ++k) {
        inputs[i++] = Internal::MakeKeyEvent(heldMods.vks[k], true);
    }
    for (std::size_t k = 0; k < bsCount; ++k) {
        Internal::AppendKeyPair(inputs.data(), i, VK_BACK);
    }
    inputs[i++] = Internal::MakeKeyEvent(VK_CONTROL, false);
    Internal::AppendKeyPair(inputs.data(), i, 'V');
    inputs[i++] = Internal::MakeKeyEvent(VK_CONTROL, true);
    const auto restoreStart = i;
    for (std::size_t k = 0; k < heldMods.count; ++k) {
        inputs[i++] = Internal::MakeKeyEvent(heldMods.vks[k], false);
    }

    UINT sent = 0;
    const bool result = Internal::TrackedSendInput(
        inputs.data(), static_cast<UINT>(inputs.size()), &sent);
    if (!result) {
        Internal::RecoverAfterPartialSend({inputs.data(), inputs.size()}, sent, heldMods,
                                           reinjectCount, restoreStart);
    }

    // 4. Brief settle so the target app processes Ctrl+V before the next
    // keystroke arrives. Load-bearing — without this the next physical key
    // can race the paste and split the word. 15ms keeps the LL hook callback
    // under the default LowLevelHooksTimeout of 300ms (combined with the
    // OpenClipboard call above ~30-50ms worst-case).
    Sleep(15);

    ScheduleClipboardRestore();

    return result;
}

void ClipboardInjector::SendKey(unsigned short vkCode) noexcept {
    Win32SendInputInjector(SuggestionDismissalPolicy::None).SendKey(vkCode);
}

} // namespace NextKey::Output
