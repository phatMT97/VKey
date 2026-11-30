// Tests for EchoBuffer (src/core/EchoBuffer.h)
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include "core/EchoBuffer.h"

using NextKey::EchoBuffer;

TEST(EchoBufferTest, ExactScanMatchRejectsExternalZeroScan) {
    EchoBuffer buf;
    buf.Record(/*vkCode=*/0x08, /*scanCode=*/0x0E, /*isUp=*/false, /*nowMs=*/1000);

    // External tool (e.g., AHK/PhraseExpress) injects VK_BACK with scanCode=0:
    // must NOT match VKey's scanCode=0x0E entry.
    EXPECT_FALSE(buf.Consume(0x08, 0x00, false, 1010));
    EXPECT_EQ(buf.Size(), 1u);

    // Real VKey echo with exact scanCode=0x0E matches and consumes.
    EXPECT_TRUE(buf.Consume(0x08, 0x0E, false, 1015));
    EXPECT_TRUE(buf.Empty());
}

TEST(EchoBufferTest, ExactZeroScanMatchesOnlyZeroScan) {
    EchoBuffer buf;
    buf.Record(/*vkCode=*/0xE7, /*scanCode=*/0x00, /*isUp=*/false, /*nowMs=*/1000);

    EXPECT_FALSE(buf.Consume(0xE7, 0x0E, false, 1010));
    EXPECT_TRUE(buf.Consume(0xE7, 0x00, false, 1015));
    EXPECT_TRUE(buf.Empty());
}

TEST(EchoBufferTest, PurgesStaleEntriesAt500msBoundary) {
    EchoBuffer buf;
    buf.Record(0x08, 0x0E, false, 1000);
    buf.Record(0x41, 0x1E, false, 1300);

    // At 1500ms, the 1000ms entry has age 500ms (>= kMaxAgeMs) and is purged,
    // while the 1300ms entry (age 200ms) survives.
    EXPECT_FALSE(buf.Consume(0x08, 0x0E, false, 1500));
    EXPECT_EQ(buf.Size(), 1u);
    EXPECT_TRUE(buf.Consume(0x41, 0x1E, false, 1500));
    EXPECT_TRUE(buf.Empty());
}

TEST(EchoBufferTest, ConsumesOldestMatchingEntryAndPreservesNewerDuplicate) {
    EchoBuffer buf;
    buf.Record(0x08, 0x0E, false, 1000);
    buf.Record(0x08, 0x0E, false, 1050);

    EXPECT_TRUE(buf.Consume(0x08, 0x0E, false, 1100));
    EXPECT_EQ(buf.Size(), 1u);

    // Remaining entry is the newer 1050ms one: at 1500ms, age is 450ms < 500ms.
    EXPECT_TRUE(buf.Consume(0x08, 0x0E, false, 1500));
    EXPECT_TRUE(buf.Empty());
}

TEST(EchoBufferTest, RollbackRemovesTailEntryWithExactScan) {
    EchoBuffer buf;
    buf.Record(0x08, 0x0E, false, 1000);
    buf.Record(0x08, 0x0E, true, 1000);
    buf.Record(0x41, 0x1E, false, 1000);

    // Wildcard scan=0 must not roll back a scan=0x0E entry.
    EXPECT_FALSE(buf.Rollback(0x08, 0x00, true));
    EXPECT_EQ(buf.Size(), 3u);

    // Exact rollback removes the matching entry.
    EXPECT_TRUE(buf.Rollback(0x08, 0x0E, true));
    EXPECT_EQ(buf.Size(), 2u);
    EXPECT_FALSE(buf.Consume(0x08, 0x0E, true, 1010));
    EXPECT_TRUE(buf.Consume(0x08, 0x0E, false, 1010));
    EXPECT_TRUE(buf.Consume(0x41, 0x1E, false, 1010));
    EXPECT_TRUE(buf.Empty());
}
