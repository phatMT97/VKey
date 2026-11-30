// Tests for DecideInputQueueActionDuringSend (InputQueueDecision.h)
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include "core/InputQueueDecision.h"

using NextKey::DecideInputQueueActionDuringSend;
using NextKey::DecidePostKeyDrain;
using NextKey::InputQueueAction;
using NextKey::PostKeyDrainAction;
using NextKey::ShouldReinjectPendingBackspace;
using NextKey::kAutorepeatOrderGuardMs;

namespace {

constexpr unsigned int kVkS = 0x53;       // 'S' (in-flight key)
constexpr unsigned int kVkI = 0x49;       // 'I' (next typed letter)
constexpr unsigned int kVkBack = 0x08;    // VK_BACK
constexpr unsigned int kVkShift = 0x10;   // VK_SHIFT
constexpr unsigned int kVkW = 0x57;       // 'W' (WASD game key)

}  // namespace

TEST(InputQueueDecisionTest, NotSending_NormalProcess) {
    const auto action = DecideInputQueueActionDuringSend(
        /*isSending=*/false,
        /*eventVk=*/kVkI,
        /*sendingForVk=*/kVkS,
        /*hasMultiProcessRenderer=*/true,
        /*isGameMovement=*/false,
        /*isBareModifier=*/false);
    EXPECT_EQ(action, InputQueueAction::NormalProcess);
}

TEST(InputQueueDecisionTest, Sending_SameVkRepeatOrUp_EatNoIntent) {
    const auto action = DecideInputQueueActionDuringSend(
        /*isSending=*/true,
        /*eventVk=*/kVkS,
        /*sendingForVk=*/kVkS,
        /*hasMultiProcessRenderer=*/true,
        /*isGameMovement=*/false,
        /*isBareModifier=*/false);
    EXPECT_EQ(action, InputQueueAction::EatNoIntent);
}

TEST(InputQueueDecisionTest, Sending_DifferentVk_Enqueues) {
    // User types 'i' while 's' (or backspace) is still injecting -> must enqueue!
    const auto action = DecideInputQueueActionDuringSend(
        /*isSending=*/true,
        /*eventVk=*/kVkI,
        /*sendingForVk=*/kVkS,
        /*hasMultiProcessRenderer=*/true,
        /*isGameMovement=*/false,
        /*isBareModifier=*/false);
    EXPECT_EQ(action, InputQueueAction::Enqueue);
}

TEST(InputQueueDecisionTest, Sending_Backspace_Enqueues) {
    // User presses backspace while injection is in-flight -> must enqueue!
    const auto action = DecideInputQueueActionDuringSend(
        /*isSending=*/true,
        /*eventVk=*/kVkBack,
        /*sendingForVk=*/kVkS,
        /*hasMultiProcessRenderer=*/true,
        /*isGameMovement=*/false,
        /*isBareModifier=*/false);
    EXPECT_EQ(action, InputQueueAction::Enqueue);
}

TEST(InputQueueDecisionTest, Sending_BareModifier_PassesThrough) {
    // Shift/Ctrl/Alt/Win should never be eaten or queued -> immediate pass-through
    const auto action = DecideInputQueueActionDuringSend(
        /*isSending=*/true,
        /*eventVk=*/kVkShift,
        /*sendingForVk=*/kVkS,
        /*hasMultiProcessRenderer=*/true,
        /*isGameMovement=*/false,
        /*isBareModifier=*/true);
    EXPECT_EQ(action, InputQueueAction::PassThrough);
}

TEST(InputQueueDecisionTest, Sending_GameMovementKey_PassesThrough) {
    // WASD movement when engine is empty in game mode -> immediate pass-through
    const auto action = DecideInputQueueActionDuringSend(
        /*isSending=*/true,
        /*eventVk=*/kVkW,
        /*sendingForVk=*/kVkS,
        /*hasMultiProcessRenderer=*/false,
        /*isGameMovement=*/true,
        /*isBareModifier=*/false);
    EXPECT_EQ(action, InputQueueAction::PassThrough);
}

TEST(InputQueueDecisionTest, PostKeyDrain_UneatenWithQueuedKeys_ReplaysCurrentFirst) {
    EXPECT_EQ(DecidePostKeyDrain(/*isActionableKeyEvent=*/true,
                                 /*eaten=*/false,
                                 /*isSending=*/false,
                                 /*isDrainingQueue=*/false,
                                 /*queueEmptyAtEntry=*/true,
                                 /*queueNonEmpty=*/true,
                                 /*hasLostEvents=*/false),
              PostKeyDrainAction::EatAndReplayFirst);
}

TEST(InputQueueDecisionTest, PostKeyDrain_QueueNonEmptyAtEntry_NeverOvertakes) {
    EXPECT_EQ(DecidePostKeyDrain(/*isActionableKeyEvent=*/true,
                                 /*eaten=*/false,
                                 /*isSending=*/false,
                                 /*isDrainingQueue=*/false,
                                 /*queueEmptyAtEntry=*/false,
                                 /*queueNonEmpty=*/true,
                                 /*hasLostEvents=*/false),
              PostKeyDrainAction::DrainOnly);
}

TEST(InputQueueDecisionTest, PostKeyDrain_AlreadyDraining_Defers) {
    EXPECT_EQ(DecidePostKeyDrain(/*isActionableKeyEvent=*/true,
                                 /*eaten=*/false,
                                 /*isSending=*/false,
                                 /*isDrainingQueue=*/true,
                                 /*queueEmptyAtEntry=*/true,
                                 /*queueNonEmpty=*/true,
                                 /*hasLostEvents=*/false),
              PostKeyDrainAction::Pass);
}

TEST(InputQueueDecisionTest, PostKeyDrain_EatenWithQueuedKeys_DrainsAfter) {
    EXPECT_EQ(DecidePostKeyDrain(/*isActionableKeyEvent=*/true,
                                 /*eaten=*/true,
                                 /*isSending=*/false,
                                 /*isDrainingQueue=*/false,
                                 /*queueEmptyAtEntry=*/true,
                                 /*queueNonEmpty=*/true,
                                 /*hasLostEvents=*/false),
              PostKeyDrainAction::DrainAfter);
}

TEST(InputQueueDecisionTest, PostKeyDrain_EmptyQueueWithoutLoss_Passes) {
    EXPECT_EQ(DecidePostKeyDrain(/*isActionableKeyEvent=*/true,
                                 /*eaten=*/false,
                                 /*isSending=*/false,
                                 /*isDrainingQueue=*/false,
                                 /*queueEmptyAtEntry=*/true,
                                 /*queueNonEmpty=*/false,
                                 /*hasLostEvents=*/false),
              PostKeyDrainAction::Pass);
}

TEST(InputQueueDecisionTest, PostKeyDrain_EmptyQueueWithLoss_DrainsWithoutReplayingCurrent) {
    EXPECT_EQ(DecidePostKeyDrain(/*isActionableKeyEvent=*/true,
                                 /*eaten=*/false,
                                 /*isSending=*/false,
                                 /*isDrainingQueue=*/false,
                                 /*queueEmptyAtEntry=*/true,
                                 /*queueNonEmpty=*/false,
                                 /*hasLostEvents=*/true),
              PostKeyDrainAction::DrainOnly);
}

TEST(InputQueueDecisionTest, PostKeyDrain_NonActionableWithQueuedKeys_NeverEats) {
    EXPECT_EQ(DecidePostKeyDrain(/*isActionableKeyEvent=*/false,
                                 /*eaten=*/false,
                                 /*isSending=*/false,
                                 /*isDrainingQueue=*/false,
                                 /*queueEmptyAtEntry=*/true,
                                 /*queueNonEmpty=*/true,
                                 /*hasLostEvents=*/false),
              PostKeyDrainAction::DrainOnly);
}

TEST(InputQueueDecisionTest, PostKeyDrain_StillSending_DefersDrain) {
    EXPECT_EQ(DecidePostKeyDrain(/*isActionableKeyEvent=*/true,
                                 /*eaten=*/false,
                                 /*isSending=*/true,
                                 /*isDrainingQueue=*/false,
                                 /*queueEmptyAtEntry=*/true,
                                 /*queueNonEmpty=*/true,
                                 /*hasLostEvents=*/true),
              PostKeyDrainAction::Pass);
}

TEST(InputQueueDecisionTest, PendingBackspace_NoSynthPending_Passes) {
    EXPECT_FALSE(ShouldReinjectPendingBackspace(0, /*isAutorepeat=*/false, true, 0));
    EXPECT_FALSE(ShouldReinjectPendingBackspace(0, /*isAutorepeat=*/true, true, 10));
}

TEST(InputQueueDecisionTest, PendingBackspace_FreshPress_AlwaysReinjects) {
    EXPECT_TRUE(ShouldReinjectPendingBackspace(2, /*isAutorepeat=*/false, false, 0));
    EXPECT_TRUE(ShouldReinjectPendingBackspace(2, /*isAutorepeat=*/false, true, 500));
}

TEST(InputQueueDecisionTest, PendingBackspace_AutorepeatWithinGuard_Reinjects) {
    EXPECT_TRUE(ShouldReinjectPendingBackspace(2, /*isAutorepeat=*/true, true, 30));
    EXPECT_TRUE(ShouldReinjectPendingBackspace(2, /*isAutorepeat=*/true, true, kAutorepeatOrderGuardMs));
}

TEST(InputQueueDecisionTest, PendingBackspace_AutorepeatPastGuardOrNoTimestamp_Passes) {
    EXPECT_FALSE(ShouldReinjectPendingBackspace(2, /*isAutorepeat=*/true, true, kAutorepeatOrderGuardMs + 1));
    EXPECT_FALSE(ShouldReinjectPendingBackspace(2, /*isAutorepeat=*/true, false, 0));
}
