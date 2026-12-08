// VKey - Commit-undo arming decision (post commit-trigger)
// SPDX-License-Identifier: GPL-3.0-only
//
// Pure decision: after a commit trigger fires and a word was pushed onto the
// commit-undo stack, what should happen to the undo window?
//
//   Arm   - open the undo window so a Backspace right after can revive the
//           just-committed word. Printable triggers (Space, VNI digits 0-9,
//           punctuation) keep the word AT the caret with exactly one glyph
//           after it, so revive is valid.
//   Clear - drop the whole undo window + stack. Every non-printing trigger:
//           the word is no longer "right before the caret, followed by the one
//           glyph a Backspace will remove", which is the only shape replay can
//           undo. See IsReplayContextBoundary for the two ways that breaks.
//
//           Enter is the case that surfaced first: it SENDS the message in
//           chat apps or breaks to a NEW LINE in editors. Leaving it armed is
//           what desynced Messenger / Zalo: Backspace after Enter re-injected
//           the previous message's word, the hook then saw "two words stuck
//           together", which violates Vietnamese phonotactics → English-bias
//           latch → tones blocked until the user deleted the whole word. See
//           issue #210.
//
// Extracted from HookEngine.cpp for Linux GTest coverage: HookEngine.cpp is
// Win32-only and is not linked into the cross-platform VKeyTests target. Raw
// VK hex constants keep this header free of <windows.h>.

#pragma once

#include <cstdint>

namespace NextKey {

enum class CommitUndoArm : uint8_t {
    Arm,
    Clear,
};

[[nodiscard]] constexpr bool IsCaretNavigationKey(uint32_t vkCode) noexcept {
    constexpr uint32_t kVkPrior  = 0x21;  // Page Up
    constexpr uint32_t kVkNext   = 0x22;  // Page Down
    constexpr uint32_t kVkEnd    = 0x23;
    constexpr uint32_t kVkHome   = 0x24;
    constexpr uint32_t kVkLeft   = 0x25;
    constexpr uint32_t kVkDown   = 0x28;  // VK_LEFT..VK_DOWN occupy 0x25..0x28
    return (vkCode >= kVkLeft && vkCode <= kVkDown) ||
           vkCode == kVkHome || vkCode == kVkEnd ||
           vkCode == kVkPrior || vkCode == kVkNext;
}

/// Keys after which no committed word may be replayed. The hook cannot read
/// host text, so replay assumes each stacked word still sits right before the
/// caret with the one glyph that committed it in between. These keys break
/// that in one of two ways:
///
///   * The caret leaves the word: Enter (new line, or the message is SENT),
///     Tab (focus can move to another control), arrows / Home / End / PgUp /
///     PgDn. Replay would then rewrite whatever text the caret landed in
///     ("xin chao" Left Left "u" BS BS "s" produced "xináoao").
///   * The key commits the word without typing a glyph after it: every key
///     above, plus Delete and Insert. The Ready → Primed step spends one
///     Backspace on that glyph; with none there it eats the word's last letter
///     and replay then deletes one character too many — even when the caret
///     never moved ("xin chao" End "u" BS BS "s" produced "xin cáo").
///
/// Single source of truth for that policy. It is enforced at ONE choke point —
/// ProcessKeyDown calls CommitState::DiscardReplayContext() for these keys
/// before any guard can eat or pass the key — rather than relying on the
/// post-commit DecideCommitUndoArm switch, which is reachable only when a
/// commit trigger fires with a non-empty engine AND a new stack entry was
/// actually pushed. Quick-consonant commits, empty-history commits and
/// "key pressed with an empty engine but a populated stack" all bypass that
/// switch, and HandleBackspace re-arms replay from any surviving stack.
///
/// Escape is absent on purpose: with a live composition it goes through
/// ResetComposition (which cancels), and with a Primed window it is the
/// restore-raw key and must still see the stack.
[[nodiscard]] constexpr bool IsReplayContextBoundary(uint32_t vkCode) noexcept {
    constexpr uint32_t kVkReturn = 0x0D;
    constexpr uint32_t kVkTab    = 0x09;
    constexpr uint32_t kVkInsert = 0x2D;
    constexpr uint32_t kVkDelete = 0x2E;
    return vkCode == kVkReturn || vkCode == kVkTab ||
           IsCaretNavigationKey(vkCode) ||
           vkCode == kVkDelete || vkCode == kVkInsert;
}

/// `vkCode` is the Win32 virtual-key of the commit trigger that just fired.
[[nodiscard]] constexpr CommitUndoArm DecideCommitUndoArm(uint32_t vkCode) noexcept {
    constexpr uint32_t kVkEscape = 0x1B;

    // Defense-in-depth only: correctness comes from the DiscardReplayContext
    // choke point in ProcessKeyDown, which also covers the paths that never
    // reach this switch. Shares IsReplayContextBoundary so the two can't drift.
    if (IsReplayContextBoundary(vkCode)) return CommitUndoArm::Clear;

    // Unreachable today (Escape resets the composition before any commit
    // trigger runs); mapped so a non-printing key can never arm by default.
    if (vkCode == kVkEscape) return CommitUndoArm::Clear;

    // Space, VNI digits, punctuation: the word stays at the caret → arm revive.
    return CommitUndoArm::Arm;
}

// ── Host text transforms vs. commit-undo ──────────────────────────────────
//
// The hook cannot read host text; commit-undo replays a committed word on the
// assumption that every counted keystroke is still one char on screen. Hosts
// that rewrite typed text break that assumption, and the replay then BS-diffs
// against text that is gone. Known transforms and the rule covering each:
//
//   Host / feature                         Typed        Becomes   Rule
//   Teams/Slack/Discord emoticons          ":D" ":)"    😀 🙂     DecideReadyGapKey
//   Teams "(y)", Word "(c)"                "(y)"        👍 ©      DecideReadyGapKey
//   Word/Outlook AutoCorrect               "..." "--"   … —       DecideReadyGapKey
//   Teams/Slack/Discord emoji shortcode    ":smile:"    😄        IsHostReplacedWord
//
// DecideReadyGapKey counts only extra spaces in the gap, and keeps words
// following ordinary punctuation available for backward replay (#281). Word-
// level rules are deliberately narrow — only shapes observed in a real host —
// because each one forfeits backspace-revive for that word. When a new host
// transform is reported: reproduce it, add a row here, extend the narrowest
// rule that covers it, and add a test to CommitUndoArmDecisionTest.cpp.
//
// UniKey has the same blind spot (verified 2026-10-16 in Teams: "k s ạ :D",
// BS×3, "s" → "k sá"); it only looks fine with "d" because UniKey appends an
// invalid key without backspacing, whereas VKey restores raw ("k sajd").

/// What a key typed while commit-undo is Ready (engine empty, caret sitting in
/// the gap after a committed word) does to the replay window.
enum class ReadyGapAction : uint8_t {
    TrackSpace,  ///< Count one more gap char; BS must delete it before priming.
    Cancel,      ///< Gap is no longer countable → drop the window + stack.
    StartWord,   ///< A new word starts; keep the stack for multi-word backward.
};

/// The hook cannot read host text: the replay window only works while counted
/// keystrokes still match the screen one-for-one. Spaces do. Anything else in
/// the gap can be merged or substituted by the host — Teams/Slack/Discord turn
/// ":D", ":)", "(y)", "8)" into one emoji glyph, Word AutoCorrect turns "..."
/// into "…" — and a single Backspace then erases several counted chars. Every
/// later BS lands one char to the left of where the hook thinks it is, the
/// replay revives a word that is already gone, and its BS-diff eats the gap
/// ("k s ạ :D" → emoji → BS×3 → "d" rendered "k sajd").
///
/// `triggerChar` is the char the trigger key inserts (0 when not printable).
/// `gapGlyph` is the committed word's trigger (0 after replay re-arms Ready).
/// Keep its identity: ordinary punctuation such as the comma in "bong,s"
/// must preserve the stack for backward editing. Emoticon openers still
/// cancel conservatively when a word touches them (e.g. "ạ:D", "ạ(y)").
[[nodiscard]] constexpr ReadyGapAction DecideReadyGapKey(
    bool isCommitTrigger, wchar_t triggerChar, uint8_t pendingTriggers,
    wchar_t gapGlyph) noexcept {
    if (isCommitTrigger) {
        // Non-printable triggers (Esc/Tab/Enter/arrows) leave the caret
        // context; printable non-space ones make the gap host-transformable.
        return triggerChar == L' ' ? ReadyGapAction::TrackSpace
                                   : ReadyGapAction::Cancel;
    }
    if (pendingTriggers == 0) {
        switch (gapGlyph) {
            case L':': case L';': case L'(': case L'<': case L'=': case L'8':
                return ReadyGapAction::Cancel;
            default:
                break;
        }
    }
    return ReadyGapAction::StartWord;
}

/// Primed (gap already backspaced, caret right after the committed word): a
/// printable non-space trigger now sits glued to that word — "ạ" + ":" + "D"
/// becomes "ạ😀" in Teams — so the stack can no longer be trusted.
/// Retyping a space puts the caret back in the gap after the committed word,
/// so the window re-enters Ready. A non-printable trigger or non-trigger key
/// transitions to Idle with stack preserved.
enum class PrimedTriggerAction : uint8_t {
    Cancel,        ///< Printable non-space trigger glued to committed word → drop window + stack.
    ReEnterReady,  ///< Space re-typed after BS → caret is in gap again, re-enter Ready.
    Idle,          ///< Non-printable trigger or non-trigger key → transition to Idle.
};

[[nodiscard]] constexpr PrimedTriggerAction DecidePrimedTriggerAction(
    bool isCommitTrigger, wchar_t triggerChar) noexcept {
    if (!isCommitTrigger) {
        return PrimedTriggerAction::Idle;
    }
    if (triggerChar == L' ') {
        return PrimedTriggerAction::ReEnterReady;
    }
    if (triggerChar > L' ') {
        return PrimedTriggerAction::Cancel;
    }
    return PrimedTriggerAction::Idle;
}

/// True when a word the host replaces wholesale was just committed, so it must
/// not be armed for replay. `openGlyph` is the char typed right before the
/// word's first letter (0 if none / not punctuation); `closeTrigger` is the
/// char of the trigger that committed it. Narrow on purpose — see the table
/// above; currently only the emoji shortcode ":name:".
[[nodiscard]] constexpr bool IsHostReplacedWord(wchar_t openGlyph,
                                                wchar_t closeTrigger) noexcept {
    return openGlyph == L':' && closeTrigger == L':';
}

}  // namespace NextKey
