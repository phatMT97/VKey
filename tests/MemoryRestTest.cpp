// Tests for RestClock: memory goes back after the start and after a reload, never because somebody pauses.
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "app/system/MemoryRest.h"

using NextKey::kRestAfterWorkMs;
using NextKey::kStartIsOverMs;
using NextKey::RestClock;

namespace {

constexpr std::uint64_t kLaunch = 1'000'000;
constexpr std::uint64_t kHour = 3'600'000;

RestClock AfterTheStart() {
    RestClock clock;
    EXPECT_FALSE(clock.IsDue(kLaunch, kLaunch));
    EXPECT_TRUE(clock.IsDue(kLaunch + kRestAfterWorkMs, kLaunch));
    EXPECT_FALSE(clock.IsDue(kLaunch + kStartIsOverMs, kLaunch));
    EXPECT_TRUE(clock.IsDue(kLaunch + kStartIsOverMs + kRestAfterWorkMs, kLaunch));
    return clock;
}

}  // namespace

TEST(MemoryRestTest, StartIsGivenBackSoonAndOnceMoreWhenItIsOver) {
    RestClock clock;
    std::vector<std::uint64_t> given;
    for (std::uint64_t now = kLaunch; now <= kLaunch + kHour; now += 200) {
        if (clock.IsDue(now, kLaunch)) given.push_back(now - kLaunch);
    }
    EXPECT_EQ(given, (std::vector<std::uint64_t>{kRestAfterWorkMs, kStartIsOverMs + kRestAfterWorkMs}));
}

TEST(MemoryRestTest, KeyRightAfterTheStartPutsItOff) {
    RestClock clock;
    const std::uint64_t key = kLaunch + 4'000;
    EXPECT_FALSE(clock.IsDue(kLaunch + kRestAfterWorkMs, key));
    EXPECT_TRUE(clock.IsDue(key + kRestAfterWorkMs, key));
}

TEST(MemoryRestTest, PauseTakesNothingFromTyping) {
    RestClock clock = AfterTheStart();
    std::uint64_t key = kLaunch + 10 * 60'000;
    for (std::uint64_t pause : {std::uint64_t{1'000}, std::uint64_t{30'000}, kHour / 60, kHour, 12 * kHour}) {
        for (std::uint64_t now = key; now <= key + pause; now += pause / 10) EXPECT_FALSE(clock.IsDue(now, key));
        key += pause;
    }
}

TEST(MemoryRestTest, ReloadedSettingsAreGivenBackWithoutAKey) {
    RestClock clock = AfterTheStart();
    const std::uint64_t reload = kLaunch + kHour;
    clock.NoteWork(reload);
    EXPECT_FALSE(clock.IsDue(reload + kRestAfterWorkMs - 1, kLaunch));
    EXPECT_TRUE(clock.IsDue(reload + kRestAfterWorkMs, kLaunch));
    EXPECT_FALSE(clock.IsDue(reload + kHour, kLaunch));
}

TEST(MemoryRestTest, ReloadWaitsForTheOneWhoTypes) {
    RestClock clock = AfterTheStart();
    const std::uint64_t reload = kLaunch + kHour;
    clock.NoteWork(reload);
    const std::uint64_t key = reload + 3'000;
    EXPECT_FALSE(clock.IsDue(reload + kRestAfterWorkMs, key));
    EXPECT_TRUE(clock.IsDue(key + kRestAfterWorkMs, key));
}
