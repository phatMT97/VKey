// VKey - Bounded recent-synthetic-event echo cache (fallback for stripped dwExtraInfo)
// SPDX-License-Identifier: GPL-3.0-only
//
// Thread-confined to the hook thread. Records recently dispatched synthetic
// keyboard events so LL callbacks whose dwExtraInfo was stripped by RDP or
// anti-cheat hooks can still be recognized after TrackedSendInput returns.
// During synchronous SendInput, Output::Internal::ConsumeActiveSynthEvent
// provides batch-exact matching first.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace NextKey {

class EchoBuffer {
public:
    struct Entry {
        std::uint32_t vkCode = 0;
        std::uint32_t scanCode = 0;
        bool isUp = false;
        std::uint32_t timestampMs = 0;
    };

    static constexpr std::size_t kMaxEntries = 64;
    static constexpr std::uint32_t kMaxAgeMs = 500;

    void Record(std::uint32_t vkCode, std::uint32_t scanCode, bool isUp,
                std::uint32_t nowMs) noexcept {
        if (count_ < kMaxEntries) {
            entries_[count_++] = {vkCode, scanCode, isUp, nowMs};
            return;
        }
        for (std::size_t i = 1; i < kMaxEntries; ++i) {
            entries_[i - 1] = entries_[i];
        }
        entries_[kMaxEntries - 1] = {vkCode, scanCode, isUp, nowMs};
    }

    /// Removes the newest matching entry (tail-first) for an unsent event
    /// after partial SendInput delivery. Uses exact scan matching.
    bool Rollback(std::uint32_t vkCode, std::uint32_t scanCode, bool isUp) noexcept {
        for (std::size_t i = count_; i > 0; --i) {
            const std::size_t idx = i - 1;
            if (entries_[idx].vkCode == vkCode &&
                entries_[idx].isUp == isUp &&
                entries_[idx].scanCode == scanCode) {
                EraseAt(idx);
                return true;
            }
        }
        return false;
    }

    /// Purges expired entries (>= kMaxAgeMs), then consumes the oldest live
    /// entry matching (vkCode, isUp, scanCode) exactly.
    bool Consume(std::uint32_t vkCode, std::uint32_t scanCode, bool isUp,
                 std::uint32_t nowMs) noexcept {
        PurgeStale(nowMs);
        for (std::size_t i = 0; i < count_; ++i) {
            if (entries_[i].vkCode == vkCode &&
                entries_[i].isUp == isUp &&
                entries_[i].scanCode == scanCode) {
                EraseAt(i);
                return true;
            }
        }
        return false;
    }

    void Clear() noexcept {
        count_ = 0;
    }

    [[nodiscard]] std::size_t Size() const noexcept {
        return count_;
    }

    [[nodiscard]] bool Empty() const noexcept {
        return count_ == 0;
    }

private:
    void PurgeStale(std::uint32_t nowMs) noexcept {
        std::size_t writeIdx = 0;
        for (std::size_t i = 0; i < count_; ++i) {
            if ((nowMs - entries_[i].timestampMs) < kMaxAgeMs) {
                if (writeIdx != i) {
                    entries_[writeIdx] = entries_[i];
                }
                ++writeIdx;
            }
        }
        count_ = writeIdx;
    }

    void EraseAt(std::size_t idx) noexcept {
        for (std::size_t j = idx + 1; j < count_; ++j) {
            entries_[j - 1] = entries_[j];
        }
        --count_;
    }

    std::array<Entry, kMaxEntries> entries_{};
    std::size_t count_ = 0;
};

}  // namespace NextKey
