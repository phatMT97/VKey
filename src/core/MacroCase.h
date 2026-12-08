// VKey - Macro expansion decision logic
// Copyright (c) 2024-2026 PhatMT. All rights reserved.
// SPDX-License-Identifier: GPL-3.0-only
//
// Linux-portable macro expansion decision unit. Extracted from
// HookEngine::TryExpandMacro for unit testability. Win32 case-mapping
// dependency is injected via the CaseMapper interface.

#pragma once

#include "core/config/TypingConfig.h"   // CodeTable enum

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace NextKey::Macro {

/// DI seam for locale-aware uppercase / lowercase. Production wraps
/// CharUpperBuffW / CharLowerBuffW; tests inject portable case mappings.
class CaseMapper {
public:
    virtual ~CaseMapper() = default;
    virtual void Upper(wchar_t* buf, std::size_t n) const = 0;
    virtual void Lower(wchar_t* buf, std::size_t n) const = 0;
};

struct PlanInputs {
    const std::wstring& rawMacroBuffer;
    const std::wstring& previousComposition;
    const std::vector<uint8_t>& previousEncodedWidths;   // Only read when currentCodeTable != Unicode
    const std::unordered_map<std::wstring, std::wstring>& macroTable;
    bool macroCrossCommit;
    CodeTable currentCodeTable;
    bool autoCapsEnabled;                 // Manual shortcut casing, not sentence auto-caps
    bool titleCaseEnabled{false};         // Manual Abc → capitalize each word
    bool wasFirstCharAutoCapped{false};    // First raw character was raised by sentence auto-caps
    wchar_t triggerChar;
    std::size_t clipboardThreshold;     // = HookEngine kMacroClipboardThreshold (200)
    /// Visible host prefix already committed before `previousComposition` when
    /// `macroCrossCommit` is true (e.g., `UndoMacro` shortcut or multi-word prefix).
    std::wstring_view committedMacroText{};
    /// Exact backspace count for `committedMacroText` (differs from size() only on
    /// non-Unicode tables). When 0, defaults to `committedMacroText.size()`.
    std::size_t committedMacroBsCount{0};
};

struct MacroPlan {
    bool matched{false};
    bool isPartOfMacro{false};          // → ExpandedEatTrigger vs ExpandedPassTrigger
    std::size_t bsCount{0};
    std::wstring expansion;             // post auto-caps; \n escapes still literal
    bool useClipboard{false};
    std::wstring shortcut;              // Matched shortcut that was replaced (for undo)
    bool replacesCompositionOnly{false}; // Cross-commit prefix ended at a separator and stays
};

/// Decide what (if anything) to expand. Pure function: no I/O, no globals.
[[nodiscard]] MacroPlan Plan(const PlanInputs& in, const CaseMapper& mapper);

/// Unicode text already at the caret, excluding a not-yet-inserted trigger.
/// Keep plan.shortcut intact: undo needs the complete matched spelling.
[[nodiscard]] std::wstring ReplacementDocumentText(
    const MacroPlan& plan, std::wstring_view previousComposition,
    bool macroCrossCommit, wchar_t triggerChar,
    std::wstring_view committedMacroText = {});

/// Convert \n escapes into \r\n for clipboard paste. No other escapes processed.
[[nodiscard]] std::wstring ExpandEscapesForClipboard(std::wstring_view expansion);

/// Single dispatch fragment: either text or a VK_RETURN marker.
struct Segment {
    bool isReturn{false};
    std::wstring text;                  // empty when isReturn == true
};

/// Split expansion at \n boundaries and run per-character ConvertChar
/// for non-Unicode code tables. Returns segments interleaved with returns.
[[nodiscard]] std::vector<Segment> BuildSegments(std::wstring_view expansion,
                                                 CodeTable codeTable);

/// How many characters of `text` to send in one injector call together with
/// `bsCount` Backspaces, given the call's keystroke budget. Never splits a
/// surrogate pair. Zero means the Backspaces alone fill the call.
[[nodiscard]] constexpr std::size_t ReplaceBatchLength(
    std::size_t bsCount, std::wstring_view text, std::size_t maxKeystrokes) noexcept {
    if (bsCount >= maxKeystrokes) return 0;
    std::size_t length = maxKeystrokes - bsCount;
    if (length >= text.size()) return text.size();
    const bool splitsSurrogatePair = length > 0
        && text[length - 1] >= 0xD800 && text[length - 1] <= 0xDBFF;
    if (splitsSurrogatePair) --length;
    return length;
}

[[nodiscard]] bool IsCommitTrigger(uint32_t vkCode) noexcept;

/// True when a commit trigger would insert text into the document. TSF uses
/// this to defer printable macro expansion from OnTestKeyDown to OnKeyDown.
[[nodiscard]] bool IsTextProducingTrigger(uint32_t vkCode,
                                          wchar_t triggerChar) noexcept;

/// Raw buffer to keep tracking from when a committed word is revived back into
/// the composition. Plan() matches the raw buffer before the composition but
/// sizes the replacement by the composition, so a buffer holding only the keys
/// typed after the revive would let "xin" + "ko" expand macro "ko" over "xinko".
[[nodiscard]] std::wstring RawBufferForRevive(std::wstring_view raw, std::wstring_view word);

/// Backspace counts are reliable only for single-line, precomposed BMP text.
[[nodiscard]] bool CanUndoWithBackspaces(std::wstring_view expansion) noexcept;

/// True when a printable commit trigger must keep the composition as typed
/// (no lexicon correction). Only real sentence punctuation `. , ; : ! ? )`
/// ends a word; anything else glued to it — digits ("egx6" → not "ẽo6"),
/// '@' (emails), '-' '_' (identifiers), '/' (paths), '#' '$' '%' '&' … — is
/// part of a token. Non-printable triggers (Space, Enter, Tab, arrows; char
/// 0) are unaffected. VNI-family mid-word digits never reach a commit.
[[nodiscard]] bool IsVerbatimCommitTrigger(wchar_t triggerChar) noexcept;

[[nodiscard]] bool ShouldTrigger(uint32_t vkCode,
                                 bool triggerSpace,
                                 bool triggerEnter,
                                 bool triggerTab,
                                 bool triggerDir) noexcept;

}  // namespace NextKey::Macro
