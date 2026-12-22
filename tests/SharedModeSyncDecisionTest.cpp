// VKey - SharedModeSyncDecision tests
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include "core/SharedModeSyncDecision.h"

namespace NextKey {
namespace {

constexpr std::int8_t kEnglish = 0;
constexpr std::int8_t kVietnamese = 1;

TEST(SharedModeSyncDecisionTest, ExcludedAppDoesNotEchoItsOwnEnglish) {
    EXPECT_FALSE(ShouldAdoptSharedMode(false, kEnglish, false));
}

TEST(SharedModeSyncDecisionTest, LeavingExcludedAppBeforePublishKeepsUserMode) {
    // Exclusion already cleared, so V is due, but SharedState still says E.
    EXPECT_FALSE(ShouldAdoptSharedMode(false, kEnglish, true));
}

TEST(SharedModeSyncDecisionTest, SharedWrittenBeforePublishedIsRecorded) {
    EXPECT_FALSE(ShouldAdoptSharedMode(false, kVietnamese, false));
    EXPECT_FALSE(ShouldAdoptSharedMode(true, kEnglish, true));
}

TEST(SharedModeSyncDecisionTest, ToggleFromTheDllIsAdopted) {
    EXPECT_TRUE(ShouldAdoptSharedMode(false, kVietnamese, true));
    EXPECT_TRUE(ShouldAdoptSharedMode(true, kEnglish, false));
}

TEST(SharedModeSyncDecisionTest, FollowsSharedStateUntilTheFirstPublish) {
    EXPECT_TRUE(ShouldAdoptSharedMode(false, kNoPublishedMode, true));
    EXPECT_FALSE(ShouldAdoptSharedMode(true, kNoPublishedMode, true));
}

}  // namespace
}  // namespace NextKey
