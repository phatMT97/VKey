// VKey - Macro undo tail tests (issue #287)
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>
#include "core/MacroUndoTail.h"

namespace NextKey {
namespace {

using Macro::TailKeyEvent;
using Macro::UndoRearmGuard;
using Macro::UndoTail;
using Kind = Macro::TailKeyEvent::Kind;
using Unit = Macro::UndoTail::Unit;

/// Drives the tail the way a front end does: the expansion key first, then
/// whole keys.
class Typist {
public:
    explicit Typist(bool trailingTrigger = true) {
        tail.Arm(trailingTrigger);
        tail.OnKey({.kind = Kind::Space, .delivered = true});  // the expanding key itself
    }

    /// A Vietnamese word typed through the engine and committed by Space.
    void Word(std::size_t length, Kind separator = Kind::Space) {
        for (std::size_t i = 0; i < length; ++i) {
            tail.OnKey({.kind = Kind::Letter, .composing = true, .composedBefore = i > 0});
        }
        tail.Append(Unit::Word, length);
        tail.OnKey({.kind = separator, .delivered = true, .composedBefore = true});
    }

    void PlainBackspace(std::size_t count = 1) {
        for (std::size_t i = 0; i < count; ++i) {
            tail.OnKey({.kind = Kind::Backspace, .delivered = true});
        }
    }

    UndoTail tail;
};

/// Everything typed after the trigger is gone again. The trigger's own
/// Backspace is what brings the undo back.
void ExpectOnlyTriggerLeft(Typist& t) {
    EXPECT_EQ(t.tail.Size(), 1u);
    EXPECT_FALSE(t.tail.AtAnchor());
    t.PlainBackspace();
    EXPECT_TRUE(t.tail.AtAnchor());
}

TEST(MacroUndoTailTest, InactiveByDefault) {
    UndoTail tail;
    EXPECT_FALSE(tail.Active());
    EXPECT_FALSE(tail.AtAnchor());
}

TEST(MacroUndoTailTest, TriggerIsDeletedBeforeTheUndoIsOffered) {
    Typist t;
    EXPECT_FALSE(t.tail.AtAnchor());
    EXPECT_EQ(t.tail.Size(), 1u);
    t.PlainBackspace();
    EXPECT_TRUE(t.tail.Active());
    EXPECT_TRUE(t.tail.AtAnchor());
}

TEST(MacroUndoTailTest, AtAnchorRightAfterExpansionWithoutTrailingTrigger) {
    Typist t(/*trailingTrigger=*/false);
    EXPECT_TRUE(t.tail.AtAnchor());
    EXPECT_EQ(t.tail.Size(), 0u);
}

// #264: "bb", Space, Backspace, comma fixes the delimiter and keeps the undo.
TEST(MacroUndoTailTest, ReplacedDelimiterIsOrdinaryTail) {
    Typist t;
    t.PlainBackspace();
    t.tail.OnKey({.kind = Kind::Comma, .delivered = true});
    EXPECT_FALSE(t.tail.AtAnchor());
    t.PlainBackspace();
    EXPECT_TRUE(t.tail.AtAnchor());
}

TEST(MacroUndoTailTest, ExpandingKeyIsNotCountedTwice) {
    UndoTail tail;
    tail.Arm(true);
    tail.OnKey({.kind = Kind::Space, .delivered = true});
    EXPECT_EQ(tail.Size(), 1u);
    tail.OnKey({.kind = Kind::Space, .delivered = true});
    EXPECT_EQ(tail.Size(), 2u);
}

TEST(MacroUndoTailTest, BeginKeyDropsStaleArmedFlag) {
    UndoTail tail;
    tail.Arm(true);
    tail.BeginKey();
    tail.OnKey({.kind = Kind::Space, .delivered = true});
    EXPECT_EQ(tail.Size(), 2u);
}

// Issue #287: "ct " -> "cơm tấm ", type "này rất ngon", backspace it all.
TEST(MacroUndoTailTest, ReturnsToAnchorAfterTypingAndPlainBackspaces) {
    Typist t;
    t.Word(3);
    t.Word(3);
    EXPECT_FALSE(t.tail.AtAnchor());
    for (int i = 0; i < 4; ++i) t.tail.OnKey({.kind = Kind::Letter, .composing = true});
    // Last word still in composition: the engine deletes it, not the tail.
    for (int i = 0; i < 4; ++i) {
        t.tail.OnKey({.kind = Kind::Backspace, .composedBefore = true});
    }
    t.PlainBackspace(8);
    ExpectOnlyTriggerLeft(t);
}

TEST(MacroUndoTailTest, RevivedWordLeavesTheTail) {
    Typist t;
    t.Word(3);
    t.PlainBackspace();  // the space after the word
    t.tail.RemoveWord(3);
    t.tail.OnKey({.kind = Kind::Backspace, .revived = true});
    ExpectOnlyTriggerLeft(t);
}

TEST(MacroUndoTailTest, RevivingMoreThanWasTypedClears) {
    Typist t;
    t.Word(3);
    t.PlainBackspace();
    t.tail.RemoveWord(4);
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, RevivingAcrossASeparatorClears) {
    Typist t;
    t.Word(2);
    t.tail.RemoveWord(2);  // the top unit is still the space
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, BackspaceIntoExpansionClears) {
    Typist t(/*trailingTrigger=*/false);
    EXPECT_TRUE(t.tail.AtAnchor());
    t.PlainBackspace();
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, HeldBackspaceClears) {
    Typist t;
    t.Word(3);
    t.tail.OnKey({.kind = Kind::Backspace, .autorepeat = true, .delivered = true});
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, ChordClears) {
    Typist t;
    t.Word(3);
    t.tail.OnKey({.kind = Kind::Backspace, .chord = true, .delivered = true});
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, BareModifierIsNeutral) {
    Typist t;
    t.Word(3);
    t.tail.OnKey({.kind = Kind::Neutral});
    EXPECT_TRUE(t.tail.Active());
    EXPECT_EQ(t.tail.Size(), 5u);
}

TEST(MacroUndoTailTest, UnknownKeyClears) {
    Typist t;
    t.tail.OnKey({.kind = Kind::Other, .delivered = true});
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, EngineKeyOutsideLettersIsKept) {
    Typist t;
    t.tail.OnKey({.kind = Kind::Other, .composing = true});  // VNI tone digit
    EXPECT_TRUE(t.tail.Active());
}

TEST(MacroUndoTailTest, SwallowedKeysClear) {
    for (const Kind kind : {Kind::Backspace, Kind::Space, Kind::Comma, Kind::Period, Kind::Letter}) {
        Typist t;
        t.Word(2);
        t.tail.OnKey({.kind = kind});
        EXPECT_FALSE(t.tail.Active()) << static_cast<int>(kind);
    }
}

TEST(MacroUndoTailTest, PassedThroughKeyTheEngineAppendedIsComposing) {
    EXPECT_TRUE(Macro::IsComposedByEngine(/*eaten=*/false, 0, 1));
    EXPECT_TRUE(Macro::IsComposedByEngine(/*eaten=*/false, 3, 4));
    EXPECT_TRUE(Macro::IsComposedByEngine(/*eaten=*/true, 1, 2));
}

TEST(MacroUndoTailTest, KeyTheEngineDidNotTakeIsNotComposing) {
    EXPECT_FALSE(Macro::IsComposedByEngine(/*eaten=*/false, 0, 0));
    EXPECT_FALSE(Macro::IsComposedByEngine(/*eaten=*/false, 2, 2));
    EXPECT_FALSE(Macro::IsComposedByEngine(/*eaten=*/false, 3, 0));  // Space commits the word
    EXPECT_FALSE(Macro::IsComposedByEngine(/*eaten=*/true, 1, 0));   // Backspace deletes the last letter
}

// Hook, default channel: "ngon" is four passed-through letters, then Space
// commits it. The tail must end up holding the word once, not letter by letter.
TEST(MacroUndoTailTest, WordOfPassedThroughLettersReturnsToAnchor) {
    Typist t;
    for (std::size_t typed = 0; typed < 4; ++typed) {
        t.tail.OnKey({.kind = Kind::Letter,
                      .delivered = true,
                      .composing = Macro::IsComposedByEngine(false, typed, typed + 1),
                      .composedBefore = typed > 0});
    }
    ASSERT_TRUE(t.tail.Active());
    t.tail.Append(Unit::Word, 4);
    t.tail.OnKey({.kind = Kind::Space, .delivered = true, .composedBefore = true});
    EXPECT_EQ(t.tail.Size(), 6u);
    t.PlainBackspace(5);
    ExpectOnlyTriggerLeft(t);
}

// VNI "h2": the digit makes no mark, so it passes through like the letter.
TEST(MacroUndoTailTest, WordWithAPassedThroughDigitReturnsToAnchor) {
    Typist t;
    std::size_t typed = 0;
    for (const Kind kind : {Kind::Letter, Kind::Other}) {
        t.tail.OnKey({.kind = kind,
                      .delivered = true,
                      .composing = Macro::IsComposedByEngine(false, typed, typed + 1),
                      .composedBefore = typed > 0});
        ++typed;
    }
    ASSERT_TRUE(t.tail.Active());
    t.tail.Append(Unit::Word, 2);
    t.tail.OnKey({.kind = Kind::Space, .delivered = true, .composedBefore = true});
    t.PlainBackspace(3);
    ExpectOnlyTriggerLeft(t);
}

// One passed-through letter, deleted again by the engine: nothing was added,
// so the tail holds what it held before the letter.
TEST(MacroUndoTailTest, SinglePassedThroughLetterDeletedByEngineLeavesTheTailAsItWas) {
    Typist t;
    t.tail.OnKey({.kind = Kind::Letter,
                  .delivered = true,
                  .composing = Macro::IsComposedByEngine(false, 0, 1)});
    t.tail.OnKey({.kind = Kind::Backspace, .composedBefore = true});
    ExpectOnlyTriggerLeft(t);
}

TEST(MacroUndoTailTest, RawLettersCountOneEach) {
    Typist t;
    for (int i = 0; i < 3; ++i) t.tail.OnKey({.kind = Kind::Letter, .delivered = true});
    EXPECT_EQ(t.tail.Size(), 4u);
    t.PlainBackspace(3);
    ExpectOnlyTriggerLeft(t);
}

TEST(MacroUndoTailTest, RawLetterWhileComposingClears) {
    Typist t;
    t.tail.OnKey({.kind = Kind::Letter, .delivered = true, .composedBefore = true});
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, CommaAndSinglePeriodAreCounted) {
    Typist t;
    t.Word(3, Kind::Comma);
    t.tail.OnKey({.kind = Kind::Space, .delivered = true});
    t.Word(4, Kind::Period);
    EXPECT_TRUE(t.tail.Active());
    EXPECT_EQ(t.tail.Size(), 1u + 3 + 1 + 1 + 4 + 1);
}

TEST(MacroUndoTailTest, ConsecutivePeriodsClear) {
    Typist t;
    t.Word(3, Kind::Period);
    t.tail.OnKey({.kind = Kind::Period, .delivered = true});
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, PeriodRetypedAfterBackspaceIsStillOne) {
    Typist t;
    t.Word(3, Kind::Period);
    t.PlainBackspace();
    t.tail.OnKey({.kind = Kind::Period, .delivered = true});
    EXPECT_TRUE(t.tail.Active());
}

TEST(MacroUndoTailTest, PeriodsMadeAdjacentByBackspaceClear) {
    Typist t;
    t.Word(3, Kind::Period);
    t.tail.OnKey({.kind = Kind::Space, .delivered = true});
    t.PlainBackspace();
    t.tail.OnKey({.kind = Kind::Period, .delivered = true});
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, TwelveWordsAllowedThirteenthClears) {
    Typist t;
    for (std::size_t i = 0; i < UndoTail::kMaxWords; ++i) t.Word(2);
    EXPECT_TRUE(t.tail.Active());
    t.tail.Append(Unit::Word, 2);
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, RetypedWordsDoNotUseUpTheLimit) {
    Typist t;
    for (int round = 0; round < 20; ++round) {
        t.Word(2);
        t.PlainBackspace(3);
    }
    ExpectOnlyTriggerLeft(t);
}

TEST(MacroUndoTailTest, OverflowClears) {
    Typist t;
    t.tail.Append(Unit::Word, UndoTail::kCapacity);
    EXPECT_FALSE(t.tail.Active());
}

TEST(MacroUndoTailTest, EventsAfterClearAreIgnored) {
    Typist t;
    t.tail.Clear();
    t.tail.Append(Unit::Word, 3);
    t.tail.RemoveWord(3);
    t.tail.RemoveLast();
    t.tail.OnKey({.kind = Kind::Space, .delivered = true});
    EXPECT_FALSE(t.tail.Active());
    EXPECT_EQ(t.tail.Size(), 0u);
}

TEST(MacroUndoTailTest, ArmReplacesAnOlderTail) {
    Typist t;
    t.Word(3);
    t.tail.Arm(false);
    EXPECT_TRUE(t.tail.AtAnchor());
    EXPECT_EQ(t.tail.Size(), 0u);
}

TEST(UndoRearmGuardTest, BlocksOnlyTheSameShortcutOnce) {
    UndoRearmGuard guard;
    guard.NoteUndone(L"ct");
    EXPECT_TRUE(guard.ConsumeBlocks(L"ct"));
    EXPECT_FALSE(guard.ConsumeBlocks(L"ct"));
}

TEST(UndoRearmGuardTest, DifferentShortcutIsArmedAndEndsTheGuard) {
    UndoRearmGuard guard;
    guard.NoteUndone(L"ct");
    EXPECT_FALSE(guard.ConsumeBlocks(L"cf"));
    EXPECT_FALSE(guard.ConsumeBlocks(L"ct"));
}

TEST(UndoRearmGuardTest, EditingKeysKeepTheGuard) {
    UndoRearmGuard guard;
    guard.NoteUndone(L"ct");
    guard.OnKey(Kind::Backspace);
    guard.OnKey(Kind::Letter);
    guard.OnKey(Kind::Neutral);
    EXPECT_TRUE(guard.ConsumeBlocks(L"ct"));
}

TEST(UndoRearmGuardTest, AnyOtherKeyEndsTheGuard) {
    for (const Kind kind : {Kind::Space, Kind::Comma, Kind::Period, Kind::Other}) {
        UndoRearmGuard guard;
        guard.NoteUndone(L"ct");
        guard.OnKey(kind);
        EXPECT_FALSE(guard.ConsumeBlocks(L"ct")) << static_cast<int>(kind);
    }
}

TEST(UndoRearmGuardTest, EmptyNeverBlocks) {
    UndoRearmGuard guard;
    EXPECT_FALSE(guard.ConsumeBlocks(L""));
}

}  // namespace
}  // namespace NextKey
