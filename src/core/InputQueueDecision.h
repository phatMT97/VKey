// VKey - Pure decision: should a physical key arriving during synthetic send
// be queued, eaten, or passed through?
// SPDX-License-Identifier: GPL-3.0-only
//
// Extracted from HookEngine::LowLevelKeyboardProc so the logic can be unit-
// tested on Linux (HookEngine.cpp itself is Windows-only). Extends
// LeakedKeyDuringSendDecision.h with the defer-and-replay queue policy
// (Phase 3 of the 2026-11-11 ghost key elimination plan).

#pragma once

#include <cstdint>

#include "core/LeakedKeyDuringSendDecision.h"

namespace NextKey {

enum class InputQueueAction {
    NormalProcess,  // not sending -> normal hook processing
    EatNoIntent,    // in-flight key's own repeat/up (DecideEatLeakedKeyDuringSend) -> eat/suppress
    PassThrough,    // bare modifier or WASD in game -> pass through immediately
    Enqueue,        // genuine different keystroke during send -> eat and enqueue for ordered replay
};

/// Pure: no I/O, no syscalls, safe from any thread.
[[nodiscard]] inline InputQueueAction DecideInputQueueActionDuringSend(
    bool isSending,
    unsigned int eventVk,
    unsigned int sendingForVk,
    bool hasMultiProcessRenderer,
    bool isGameMovement,
    bool isBareModifier) noexcept {
    if (!isSending) {
        return InputQueueAction::NormalProcess;
    }

    const LeakedKeyDuringSendInputs leak{
        .isSending = true,
        .hasMultiProcessRenderer = hasMultiProcessRenderer,
        .eventVk = eventVk,
        .sendingForVk = sendingForVk,
    };
    if (DecideEatLeakedKeyDuringSend(leak)) {
        return InputQueueAction::EatNoIntent;
    }

    if (isGameMovement || isBareModifier) {
        return InputQueueAction::PassThrough;
    }

    // Preserve chronological FIFO ordering: genuine keys are always enqueued.
    // Capacity pressure is handled inside PhysicalInputQueue (grow -> evict
    // oldest DOWN at kHardCeiling -> emergency release FIFO under OOM).
    return InputQueueAction::Enqueue;
}

enum class PostKeyDrainAction {
    Pass,               // Nothing to drain ahead of CallNextHookEx (or still sending)
    DrainAfter,         // Current key was eaten -> drain queue, then return 1
    DrainOnly,          // Reset/drain without replaying current key, then CallNextHookEx
    EatAndReplayFirst,  // Uneaten HC_ACTION DOWN/UP with non-empty queue -> replay current first, drain, return 1
};

struct PostKeyDrainInputs {
    bool isActionableKeyEvent = false;
    bool eaten = false;
    bool isSending = false;
    bool isDrainingQueue = false;
    bool queueEmptyAtEntry = true;
    bool queueNonEmpty = false;
    bool hasLostEvents = false;
};

/// Pure: prevents DrainInputQueue() from replaying later queued keys via
/// SendInput ahead of an uneaten current physical key before CallNextHookEx.
/// EatAndReplayFirst is allowed only when the queue was empty at entry and
/// we are not already inside DrainInputQueue() — otherwise queued keys are
/// older than the current key and must not be overtaken.
[[nodiscard]] inline PostKeyDrainAction DecidePostKeyDrain(
    const PostKeyDrainInputs& in) noexcept {
    if (in.isSending || in.isDrainingQueue) {
        return PostKeyDrainAction::Pass;
    }
    if (in.eaten) {
        return (in.queueNonEmpty || in.hasLostEvents)
            ? PostKeyDrainAction::DrainAfter
            : PostKeyDrainAction::Pass;
    }
    if (in.queueNonEmpty) {
        return (in.isActionableKeyEvent && in.queueEmptyAtEntry)
            ? PostKeyDrainAction::EatAndReplayFirst
            : PostKeyDrainAction::DrainOnly;
    }
    return in.hasLostEvents
        ? PostKeyDrainAction::DrainOnly
        : PostKeyDrainAction::Pass;
}

inline constexpr std::uint32_t kAutorepeatOrderGuardMs = 80;

/// Pure: when engine is empty and synthetics are pending, non-autorepeat BS
/// always re-injects; autorepeat BS also re-injects within the settle window
/// after the last real transform so rapid held BS after HandleBackspace does
/// not overtake in-flight replacements, while bounded past 80ms to avoid lag.
[[nodiscard]] inline bool ShouldReinjectPendingBackspace(
    int synthEventsPending,
    bool isAutorepeat,
    bool hasRealSynthTimestamp,
    std::uint32_t elapsedSinceRealSynthMs) noexcept {
    if (synthEventsPending <= 0) {
        return false;
    }
    if (!isAutorepeat) {
        return true;
    }
    return hasRealSynthTimestamp && elapsedSinceRealSynthMs <= kAutorepeatOrderGuardMs;
}

}  // namespace NextKey
