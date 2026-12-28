// VKey - Notices words the user refuses to have corrected
// SPDX-License-Identifier: GPL-3.0-only
//
// The advanced engine corrected a word at Space, the user deleted the result and
// typed the word again, and went on writing: it is meant as it stood on screen
// (`Adam`, `ngụa`). The hook reports each commit and each reopened word here; the
// words that come out go to the user dictionary.
//
// Hook thread only, except RefusedWordQueue::Drain. Fixed size: nothing here
// allocates, locks or touches the disk (Rule 11.2).

#pragma once

#include "core/engine/VietnameseTables.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace NextKey {

/// A short word, stored in place.
class WordSlot {
public:
    static constexpr std::size_t kMaxUnits = 64;  // same as the engine's word buffer

    /// Keeps `word` in lower case; anything that is not 1..64 Vietnamese letters
    /// leaves the slot empty. VNI keys that make no word (`thu7c8`) are none.
    void Assign(std::wstring_view word) noexcept {
        size_ = 0;
        if (word.size() > kMaxUnits) return;
        for (std::size_t i = 0; i < word.size(); ++i) {
            wchar_t base = 0;
            int mark = 0, tone = 0;
            bool upper = false;
            if (!DecomposeVietChar(word[i], base, mark, tone, upper)) return;
            units_[i] = ToLowerVietnamese(word[i]);
        }
        size_ = word.size();
    }

    void Clear() noexcept { size_ = 0; }
    [[nodiscard]] bool Empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::wstring_view View() const noexcept { return {units_.data(), size_}; }

    /// Same letters, in any letter case. An empty slot equals nothing.
    [[nodiscard]] bool Matches(std::wstring_view word) const noexcept {
        if (Empty() || word.size() != size_) return false;
        for (std::size_t i = 0; i < size_; ++i) {
            if (ToLowerVietnamese(word[i]) != units_[i]) return false;
        }
        return true;
    }

private:
    std::array<wchar_t, kMaxUnits> units_{};
    std::size_t size_ = 0;
};

class RefusedWordWatcher {
public:
    /// A word was committed: `shown` stood on screen before, `text` stays.
    /// Returns true when this commit confirms the word before it: read Learnt().
    [[nodiscard]] bool OnCommit(std::wstring_view shown, std::wstring_view text,
                                bool corrected) noexcept {
        if (shown.empty()) return false;
        learnt_ = candidate_;
        candidate_.Clear();
        if (!corrected && reopened_.Matches(text)) candidate_ = reopened_;
        reopened_.Clear();

        older_ = newest_;
        newest_.Clear();
        if (corrected) newest_.Assign(shown);
        return !learnt_.Empty();
    }

    /// Backspace went back into the newest committed word. Whatever was concluded
    /// from it is open again: the user may be about to fix a slip typed twice.
    /// Returns true when the word had already been learnt: read Reopened().
    [[nodiscard]] bool OnReopen(std::wstring_view text) noexcept {
        const bool wasLearnt = learnt_.Matches(text);
        if (wasLearnt) {
            reopened_ = learnt_;
            learnt_.Clear();
        } else if (candidate_.Matches(text)) {
            reopened_ = candidate_;
            candidate_.Clear();
        } else {
            reopened_ = newest_;
        }
        newest_ = older_;
        older_.Clear();
        return wasLearnt;
    }

    /// The caret may be anywhere now (click, arrow key, other window).
    void Reset() noexcept { *this = RefusedWordWatcher{}; }

    /// A word waits for the next one to confirm it.
    [[nodiscard]] bool HasCandidate() const noexcept { return !candidate_.Empty(); }
    [[nodiscard]] const WordSlot& Learnt() const noexcept { return learnt_; }
    [[nodiscard]] const WordSlot& Reopened() const noexcept { return reopened_; }

private:
    // What the last two words showed before they were corrected; empty for a word
    // that was not. Two, because a change is often noticed one word later.
    WordSlot newest_;
    WordSlot older_;
    WordSlot reopened_;   // what the word being typed again showed the first time
    WordSlot candidate_;  // typed again and kept, not confirmed yet
    WordSlot learnt_;     // confirmed by the last commit
};

struct RefusedWordEvent {
    bool learn = true;  // false: the user went back into it, forget it
    WordSlot word;
};

/// Hook thread → worker. One producer; the consumers take turns under a lock of
/// their own. A full queue drops the event: the word is learnt next time.
class RefusedWordQueue {
public:
    static constexpr std::uint32_t kCapacity = 16;

    bool Push(bool learn, const WordSlot& word) noexcept {
        const std::uint32_t tail = tail_.load(std::memory_order_relaxed);
        if (tail - head_.load(std::memory_order_acquire) == kCapacity) return false;
        events_[tail % kCapacity] = {learn, word};
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    template <typename Fn>
    void Drain(Fn&& fn) {
        std::uint32_t head = head_.load(std::memory_order_relaxed);
        while (head != tail_.load(std::memory_order_acquire)) {
            fn(events_[head % kCapacity]);
            head_.store(++head, std::memory_order_release);
        }
    }

private:
    std::array<RefusedWordEvent, kCapacity> events_{};
    std::atomic<std::uint32_t> head_{0};
    std::atomic<std::uint32_t> tail_{0};
};

}  // namespace NextKey
