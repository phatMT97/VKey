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
    Typing& Corrected(std::wstring_view raw, std::wstring_view text) { return Commit(raw, text, true); }
    Typing& Kept(std::wstring_view raw) { return Commit(raw, raw, false); }
    Typing& Word(std::wstring_view raw, std::wstring_view text) { return Commit(raw, text, false); }
    Typing& Reopen(std::wstring_view text) {
        if (watcher.OnReopen(text)) forgotten.emplace_back(watcher.Reopened().View());
        return *this;
    }

    RefusedWordWatcher watcher;
    std::vector<std::wstring> learnt;
    std::vector<std::wstring> forgotten;

private:
    Typing& Commit(std::wstring_view raw, std::wstring_view text, bool corrected) {
        if (watcher.OnCommit(raw, text, corrected)) learnt.emplace_back(watcher.Learnt().View());
        return *this;
    }
};

using Words = std::vector<std::wstring>;

TEST(RefusedWordWatcherTest, LearnsAWordTypedAgainOnceTheNextWordFollows) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"Adam");
    EXPECT_TRUE(t.learnt.empty());
    t.Word(L"noi", L"noi");
    EXPECT_EQ(t.learnt, Words{L"adam"});
}

TEST(RefusedWordWatcherTest, LetterCaseDoesNotMatter) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"adam").Word(L"noi", L"noi");
    EXPECT_EQ(t.learnt, Words{L"adam"});
}

TEST(RefusedWordWatcherTest, NothingIsLearntWithoutTypingTheWordAgain) {
    Typing t;
    t.Corrected(L"luanj", L"luận").Word(L"vawn", L"văn").Kept(L"luanj").Word(L"noi", L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, AnotherWordInItsPlaceIsNotLearnt) {
    Typing t;
    t.Corrected(L"nuocw", L"nước").Reopen(L"nước").Kept(L"nuoc").Word(L"noi", L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, AWordThatIsNotKeptAsTypedIsNotLearnt) {
    Typing t;
    t.Corrected(L"luanj", L"luận").Reopen(L"luận").Word(L"luanj", L"luạn").Word(L"noi", L"noi");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, SlipTypedTwiceAndThenFixedIsNotLearnt) {
    Typing t;
    t.Corrected(L"luanj", L"luận").Reopen(L"luận").Kept(L"luanj");
    t.Reopen(L"luanj").Word(L"luaanj", L"luận").Word(L"vawn", L"văn");
    EXPECT_TRUE(t.learnt.empty());
}

TEST(RefusedWordWatcherTest, LookingBackAndKeepingTheWordStillLearnsIt) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"Adam");
    t.Reopen(L"Adam").Kept(L"Adam").Word(L"noi", L"noi");
    EXPECT_EQ(t.learnt, Words{L"adam"});
}

TEST(RefusedWordWatcherTest, GoingBackIntoALearntWordForgetsIt) {
    Typing t;
    t.Corrected(L"luanj", L"luận").Reopen(L"luận").Kept(L"luanj").Word(L"van", L"van");
    ASSERT_EQ(t.learnt, Words{L"luanj"});
    t.Reopen(L"van").Reopen(L"luanj");
    EXPECT_EQ(t.forgotten, Words{L"luanj"});
    t.Word(L"luaanj", L"luận").Word(L"vawn", L"văn");
    EXPECT_EQ(t.learnt.size(), 1u);
}

TEST(RefusedWordWatcherTest, ResetDropsAWordThatWaits) {
    Typing t;
    t.Corrected(L"Adam", L"Dâm").Reopen(L"Dâm").Kept(L"Adam");
    ASSERT_TRUE(t.watcher.HasCandidate());
    t.watcher.Reset();
    t.Word(L"noi", L"noi");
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
    t.Corrected(longWord, L"a").Kept(longWord).Word(L"noi", L"noi");
    EXPECT_TRUE(t.learnt.empty());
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
