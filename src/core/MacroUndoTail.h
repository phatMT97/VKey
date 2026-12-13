// VKey - Macro undo tail (issue #287)
// SPDX-License-Identifier: GPL-3.0-only
//
// Lets "Backspace restores the macro shortcut" survive typing after the
// expansion: the tail is every character entered since the expansion, and the
// undo is offered once Backspace has removed all of it.
//
// The trigger character is the first of those characters (#264). One key press
// cannot say both "wrong delimiter" and "wrong shortcut", so Backspace is not
// asked to guess: it deletes the trigger like any other character, and only a
// Backspace with the caret right after the expanded text restores the shortcut.
//
// Hook mode cannot read the document, so the undo there is a blind run of
// backspaces — a tail that is off by one deletes the user's text. Hence the
// one rule everything below follows: a key is either accounted for exactly or
// it ends the tail. Nothing is estimated.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace NextKey::Macro {

/// What one key press did, as far as the tail is concerned. The Hook and TSF
/// front ends fill this in from their own state so both follow one rule set.
struct TailKeyEvent {
    enum class Kind : std::uint8_t {
        Neutral,    ///< Bare modifier / lock key: types nothing, moves nothing.
        Backspace,
        Letter,
        Space,
        Comma,
        Period,
        Other,
    };

    Kind kind = Kind::Other;
    bool chord = false;           ///< Ctrl, Alt or Win held.
    bool autorepeat = false;      ///< Key held down (Backspace only).
    bool delivered = false;       ///< The key's own character (or one deletion) reached the document exactly once.
    bool composing = false;       ///< The engine consumed the key into the word being composed.
    bool composedBefore = false;  ///< The engine was already composing when the key arrived.
    bool revived = false;         ///< A committed word was reopened by this key (already reported via RemoveWord).
};

/// Whether the engine took this key into the word being composed, i.e. what
/// TailKeyEvent::composing must say. "Eaten" alone misses the Hook front end's
/// no-transformation passthrough: a plain letter the engine merely appended
/// reaches the document un-eaten, yet the commit later reports the whole word.
[[nodiscard]] constexpr bool IsComposedByEngine(
    TailKeyEvent::Kind kind, bool eaten,
    std::size_t engineCountBefore, std::size_t engineCountAfter) noexcept {
    if (eaten) return engineCountAfter > 0;
    return kind == TailKeyEvent::Kind::Letter && engineCountAfter > engineCountBefore;
}

class UndoTail {
public:
    enum class Unit : std::uint8_t { Word, Space, Comma, Period, Trigger };

    /// Words the tail may hold. Beyond this the user is writing on, not
    /// correcting a shortcut noticed late.
    static constexpr std::size_t kMaxWords = 12;
    /// Fixed storage: the hook thread must not allocate per keystroke.
    static constexpr std::size_t kCapacity = 192;

    /// Start tracking right after an expansion. `hasTrailingTrigger` is true
    /// when the trigger character follows the expansion in the document; it
    /// then has to be deleted before the undo is offered.
    void Arm(bool hasTrailingTrigger) noexcept {
        size_ = 0;
        if (hasTrailingTrigger) units_[size_++] = Unit::Trigger;
        active_ = true;
        armedThisKey_ = true;
    }

    void Clear() noexcept {
        active_ = false;
        armedThisKey_ = false;
        size_ = 0;
    }

    /// Call when a key starts on a front end that always finishes the key in
    /// the same call (Hook). TSF must not: its expansion can run in the test
    /// phase and the key itself arrives in a later call.
    void BeginKey() noexcept { armedThisKey_ = false; }

    [[nodiscard]] bool Active() const noexcept { return active_; }

    /// True when the caret is right after the expanded text — the next single
    /// Backspace may restore the shortcut.
    [[nodiscard]] bool AtAnchor() const noexcept { return active_ && size_ == 0; }

    /// Characters currently tracked after the expansion (trigger included).
    [[nodiscard]] std::size_t Size() const noexcept { return active_ ? size_ : 0; }

    void Append(Unit unit, std::size_t count = 1) noexcept {
        if (!active_ || count == 0) return;
        if (unit == Unit::Trigger || count > kCapacity - size_) {
            Clear();
            return;
        }
        const bool afterWord = size_ > 0 && units_[size_ - 1] == Unit::Word;
        if (unit == Unit::Word && !afterWord && WordCount() >= kMaxWords) {
            Clear();
            return;
        }
        // Word and Outlook replace "..." with one ellipsis character, which
        // would leave the tail two units too long.
        if (unit == Unit::Period
            && (count > 1 || (size_ > 0 && units_[size_ - 1] == Unit::Period))) {
            Clear();
            return;
        }
        for (std::size_t i = 0; i < count; ++i) units_[size_++] = unit;
    }

    /// One plain Backspace reached the document.
    void RemoveLast() noexcept {
        if (!active_) return;
        if (size_ == 0) {
            Clear();  // deleting into the expansion itself
            return;
        }
        --size_;
    }

    /// A committed word of `length` characters went back into composition.
    void RemoveWord(std::size_t length) noexcept {
        if (!active_) return;
        if (length == 0 || length > size_) {
            Clear();
            return;
        }
        for (std::size_t i = size_ - length; i < size_; ++i) {
            if (units_[i] != Unit::Word) {
                Clear();
                return;
            }
        }
        size_ -= length;
    }

    /// Account for one finished key. Commits and revives that happened during
    /// the key must already have been reported through Append / RemoveWord.
    void OnKey(const TailKeyEvent& key) noexcept {
        if (armedThisKey_) {
            // The key that expanded the macro: Arm() already stands for it.
            armedThisKey_ = false;
            return;
        }
        if (!active_) return;
        using Kind = TailKeyEvent::Kind;
        if (key.kind == Kind::Neutral) return;
        if (key.chord) {
            Clear();
            return;
        }
        switch (key.kind) {
            case Kind::Backspace:
                // A held Backspace is a bulk delete; it also races the
                // synthetic backspaces an undo would send.
                if (key.autorepeat) Clear();
                else if (key.revived || key.composedBefore) break;
                else if (key.delivered) RemoveLast();
                else Clear();
                break;
            case Kind::Space:
                AppendDelivered(key, Unit::Space);
                break;
            case Kind::Comma:
                AppendDelivered(key, Unit::Comma);
                break;
            case Kind::Period:
                AppendDelivered(key, Unit::Period);
                break;
            case Kind::Letter:
                if (key.composing) break;
                if (key.delivered && !key.composedBefore) Append(Unit::Word);
                else Clear();
                break;
            case Kind::Neutral:
                break;
            case Kind::Other:
                if (!key.composing) Clear();
                break;
        }
    }

private:
    void AppendDelivered(const TailKeyEvent& key, Unit unit) noexcept {
        if (key.delivered) Append(unit);
        else if (!key.composing) Clear();
    }

    [[nodiscard]] std::size_t WordCount() const noexcept {
        std::size_t words = 0;
        bool inWord = false;
        for (std::size_t i = 0; i < size_; ++i) {
            const bool isWord = units_[i] == Unit::Word;
            if (isWord && !inWord) ++words;
            inWord = isWord;
        }
        return words;
    }

    std::array<Unit, kCapacity> units_{};
    std::size_t size_ = 0;
    bool active_ = false;
    bool armedThisKey_ = false;
};

/// Without a timeout, restoring a shortcut and expanding it again would loop:
/// the user could never backspace into the expansion to edit it. The expansion
/// that directly follows an undo of the same shortcut is therefore left
/// un-armed, so its Backspace is an ordinary one.
class UndoRearmGuard {
public:
    void NoteUndone(std::wstring_view shortcut) { undone_.assign(shortcut); }

    void Clear() noexcept { undone_.clear(); }

    [[nodiscard]] bool Pending() const noexcept { return !undone_.empty(); }

    /// Call for every expansion. True when this expansion must not be armed.
    [[nodiscard]] bool ConsumeBlocks(std::wstring_view shortcut) noexcept {
        const bool blocks = !undone_.empty() && undone_ == shortcut;
        undone_.clear();
        return blocks;
    }

    /// Editing the restored shortcut keeps the guard; any other key means the
    /// user has moved on.
    void OnKey(TailKeyEvent::Kind kind) noexcept {
        using Kind = TailKeyEvent::Kind;
        if (kind != Kind::Neutral && kind != Kind::Letter && kind != Kind::Backspace) {
            undone_.clear();
        }
    }

private:
    std::wstring undone_;
};

}  // namespace NextKey::Macro
