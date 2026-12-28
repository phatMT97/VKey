// VKey - Words the user refuses to have corrected
// SPDX-License-Identifier: GPL-3.0-only

#include "core/RefusedWordWatcher.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace NextKey {
namespace {

/// Feeds commits the way the hook does and collects what is learnt.
class Typing {
public:
    Typing& Corrected(std::wstring_view shown, std::wstring_view text) {
        return Commit(shown, text, true);
    }
    Typing& Kept(std::wstring_view text) { return Commit(text, text, false); }
    Typing& Reopen(std::wstring_view text) {
        if (watcher.OnReopen(text)) forgotten.emplace_back(watcher.Reopened().View());
        return *this;
    }

    RefusedWordWatcher watcher;
    std::vector<std::wstring> learnt;
    std::vector<std::wstring> forgotten;

private:
    Typing& Commit(std::wstring_view shown, std::wstring_view text, bool corrected) {
        if (watcher.OnCommit(shown, text, corrected)) learnt.emplace_back(watcher.Learnt().View());
        return *this;
    }
};

using Words = std::vector<std::wstring>;

TEST(RefusedWordWatcherTest, LearnsAWordTypedAgainOnceTheNextWordFollows) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"Adam");
    EXPECT_TRUE(t.learnt.empty());
    t.Kept(L"noi");
    EXPECT_EQ(t.learnt, Words{L"adam"});
}

TEST(RefusedWordWatcherTest, LearnsAWordWithMarksAsItStoodOnScreen) {
    Typing t;
    t.Corrected(L"ngụa", L"ngựa").Reopen(L"ngựa").Kept(L"ngụa").Kept(L"noi");
    EXPECT_EQ(t.learnt, Words{L"ngụa"});
}

TEST(RefusedWordWatcherTest, LetterCaseDoesNotMatter) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"adam").Kept(L"noi");
    t.Corrected(L"ĐÍU", L"DÍU").Reopen(L"DÍU").Kept(L"Đíu").Kept(L"noi");
    EXPECT_EQ(t.learnt, (Words{L"adam", L"đíu"}));
}

TEST(RefusedWordWatcherTest, AWordNoticedOneWordLaterIsLearntToo) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Kept(L"noi").Reopen(L"noi").Reopen(L"Dâm");
    t.Kept(L"Adam").Kept(L"noi");
    EXPECT_EQ(t.learnt, Words{L"adam"});
}

TEST(RefusedWordWatcherTest, NothingIsLearntWithoutTypingTheWordAgain) {
    Typing t;
    t.Corrected(L"luanj", L"luận").Kept(L"văn").Kept(L"luanj").Kept(L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

// The word before can decide about a correction: `chủ nhât` is `nhật`, `nhât`
// alone stays. Nobody refused anything there.
TEST(RefusedWordWatcherTest, TheSameSlipInAnotherPlaceIsNotLearnt) {
    Typing t;
    t.Kept(L"chủ").Corrected(L"nhât", L"nhật").Kept(L"nhât").Kept(L"noi");
    EXPECT_TRUE(t.learnt.empty());
    t.Kept(L"chủ").Corrected(L"nhât", L"nhật").Reopen(L"nhật").Reopen(L"chủ");
    t.Kept(L"nhât").Kept(L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, AnotherWordInItsPlaceIsNotLearnt) {
    Typing t;
    t.Corrected(L"nươc", L"nước").Reopen(L"nước").Kept(L"nuoc").Kept(L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, ASlipThatIsCorrectedAgainIsNotLearnt) {
    Typing t;
    t.Corrected(L"nươc", L"nước").Reopen(L"nước").Corrected(L"nươc", L"nước").Kept(L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, SlipTypedTwiceAndThenFixedIsNotLearnt) {
    Typing t;
    t.Corrected(L"luanj", L"luận").Reopen(L"luận").Kept(L"luanj");
    t.Reopen(L"luanj").Kept(L"luận").Kept(L"văn");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, LookingBackAndKeepingTheWordStillLearnsIt) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"Adam");
    t.Reopen(L"Adam").Kept(L"Adam").Kept(L"noi");
    EXPECT_EQ(t.learnt, Words{L"adam"});
}

TEST(RefusedWordWatcherTest, GoingBackIntoALearntWordForgetsIt) {
    Typing t;
    t.Corrected(L"luanj", L"luận").Reopen(L"luận").Kept(L"luanj").Kept(L"van");
    ASSERT_EQ(t.learnt, Words{L"luanj"});
    t.Reopen(L"van").Reopen(L"luanj");
    EXPECT_EQ(t.forgotten, Words{L"luanj"});
    t.Kept(L"luận").Kept(L"văn");
    EXPECT_EQ(t.learnt.size(), 1u);
}

TEST(RefusedWordWatcherTest, ResetDropsAWordThatWaits) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"Adam");
    ASSERT_TRUE(t.watcher.HasCandidate());
    t.watcher.Reset();
    t.Kept(L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, EmptyCommitConfirmsNothing) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"Adam").Kept(L"");
    EXPECT_TRUE(t.learnt.empty());
    EXPECT_TRUE(t.watcher.HasCandidate());
}

TEST(RefusedWordWatcherTest, OverlongWordIsIgnored) {
    const std::wstring longWord(WordSlot::kMaxUnits + 1, L'a');
    Typing t;
    t.Corrected(longWord, L"a").Reopen(L"a").Kept(longWord).Kept(L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, OnlyLettersAreStored) {
    WordSlot slot;
    for (const std::wstring_view word : {L"", L"a b", L"thu7c8", L"don't", L"ñ", L"a\x2019"}) {
        slot.Assign(word);
        EXPECT_TRUE(slot.Empty());
    }
    slot.Assign(L"ĐƯỞNGỸz");
    EXPECT_EQ(slot.View(), L"đưởngỹz");
}

TEST(RefusedWordQueueTest, KeepsOrderAndDropsWhenFull) {
    RefusedWordQueue queue;
    WordSlot word;
    for (std::uint32_t round = 0; round < 3; ++round) {  // indexes wrap around
        for (std::uint32_t i = 0; i < RefusedWordQueue::kCapacity; ++i) {
            word.Assign(std::wstring(1, static_cast<wchar_t>(L'a' + i)));
            EXPECT_TRUE(queue.Push(i % 2 == 0, word));
        }
        EXPECT_FALSE(queue.Push(true, word));
        std::uint32_t seen = 0;
        queue.Drain([&](const RefusedWordEvent& event) {
            EXPECT_EQ(event.learn, seen % 2 == 0);
            EXPECT_EQ(event.word.View(), std::wstring(1, static_cast<wchar_t>(L'a' + seen)));
            ++seen;
        });
        EXPECT_EQ(seen, RefusedWordQueue::kCapacity);
    }
}

}  // namespace
}  // namespace NextKey
