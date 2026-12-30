// tests/engine/QuickEndConsonantRuleTest.cpp
//
// W7.4 — verify QuickEndConsonantRule metadata + pre-guards + delegation.
#include <gtest/gtest.h>

#include <initializer_list>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../TestHelper.h"
#include "core/engine/TypingAction.h"
#include "core/engine/TypingEngine.h"
#include "core/engine/rule/EngineRuleContext.h"
#include "core/engine/rule/EngineRulePhase.h"
#include "core/engine/rule/EngineRuleRegistry.h"
#include "core/engine/rule/EngineRuleResult.h"
#include "core/engine/rule/IModifierExecutor.h"
#include "core/engine/rule/IQuickConsonantExecutor.h"
#include "core/engine/rule/IToneExecutor.h"
#include "core/engine/rule/ModifierRule.h"
#include "core/engine/rule/QuickEndConsonantRule.h"
#include "core/engine/rule/ToneRule.h"
#include "core/pipeline/GateMask.h"

using namespace NextKey;
using namespace NextKey::EngineRule;

namespace {

class CountingQuick final : public IQuickConsonantExecutor {
public:
    int endCalls_ = 0;
    bool endResult_ = true;
    [[nodiscard]] Result HandleQuickStartConsonant(wchar_t, wchar_t, bool) override {
        return Result::Pass;
    }
    [[nodiscard]] bool HandleQuickEndConsonant(wchar_t, wchar_t, bool) override {
        ++endCalls_;
        return endResult_;
    }
};

class StubTone final : public IToneExecutor {
public:
    int calls_ = 0;
    [[nodiscard]] bool HandleToneFsm(TypingAction, wchar_t, wchar_t, bool) override {
        ++calls_;
        return false;
    }
};

class StubModifier final : public IModifierExecutor {
public:
    int calls_ = 0;
    [[nodiscard]] bool HandleModifierAction(TypingAction, wchar_t, wchar_t, bool) override {
        ++calls_;
        return false;
    }
};

EngineRuleContext makeCtx(const std::vector<CharState>& states,
                          const std::vector<wchar_t>& raw,
                          const TypingConfig& cfg,
                          wchar_t keyChar = L'g') {
    return EngineRuleContext{
        .keyChar = keyChar, .lower = (wchar_t)towlower(keyChar),
        .isUpper = static_cast<bool>(iswupper(keyChar)),
        .action = TypingAction::None,
        .spellCheckDisabled = false,
        .allowEnglishBypass = false,
        .escapeActive = false,
        .bias = LanguageBias::Unknown,
        .isVniDigitSeq = false,
        .states = states, .rawInput = raw, .config = cfg,
    };
}

}  // namespace

TEST(QuickEndConsonantRule, Metadata_PostClassifyPrio30_RequiresNone) {
    CountingQuick exec;
    QuickEndConsonantRule rule(exec);
    EXPECT_EQ(rule.RulePhase(), Phase::PostClassify);
    EXPECT_EQ(rule.Priority(), 30);
    EXPECT_EQ(rule.Requires(), NextKey::Pipeline::GateMask{0u});
}

TEST(QuickEndConsonantRule, PreGuard_FeatureOff_NoExecutorCall) {
    CountingQuick exec;
    QuickEndConsonantRule rule(exec);
    TypingConfig cfg;
    cfg.quickEndConsonant = false;
    std::vector<CharState> states;
    states.push_back(CharState{L'a', Modifier::None, Tone::None, false, false, 0, SIZE_MAX});
    std::vector<wchar_t> raw{L'a'};
    TypingEngine engine(cfg);

    auto ctx = makeCtx(states, raw, cfg, L'g');
    EXPECT_EQ(rule.Apply(ctx, engine), Result::Pass);
    EXPECT_EQ(exec.endCalls_, 0);
}

TEST(QuickEndConsonantRule, PreGuard_NoVowelTail_NoExecutorCall) {
    CountingQuick exec;
    QuickEndConsonantRule rule(exec);
    TypingConfig cfg;
    cfg.quickEndConsonant = true;
    std::vector<CharState> states;
    states.push_back(CharState{L'c', Modifier::None, Tone::None, false, false, 0, SIZE_MAX});  // consonant tail
    std::vector<wchar_t> raw{L'c'};
    TypingEngine engine(cfg);

    auto ctx = makeCtx(states, raw, cfg, L'g');
    EXPECT_EQ(rule.Apply(ctx, engine), Result::Pass);
    EXPECT_EQ(exec.endCalls_, 0);
}

TEST(QuickEndConsonantRule, PreGuard_NonGHK_NoExecutorCall) {
    CountingQuick exec;
    QuickEndConsonantRule rule(exec);
    TypingConfig cfg;
    cfg.quickEndConsonant = true;
    std::vector<CharState> states;
    states.push_back(CharState{L'a', Modifier::None, Tone::None, false, false, 0, SIZE_MAX});
    std::vector<wchar_t> raw{L'a'};
    TypingEngine engine(cfg);

    auto ctx = makeCtx(states, raw, cfg, L'm');  // not g/h/k
    EXPECT_EQ(rule.Apply(ctx, engine), Result::Pass);
    EXPECT_EQ(exec.endCalls_, 0);
}

TEST(QuickEndConsonantRule, Integration_g_to_ng_AfterVowel) {
    TypingConfig cfg;
    cfg.quickEndConsonant = true;
    TypingEngine engine(cfg);
    engine.PushChar(L'a');
    engine.PushChar(L'g');
    EXPECT_EQ(engine.Peek(), L"ang");
    EXPECT_EQ(engine.Count(), 3u);
}

// The typed-out consonant completes ươ and moves the tone. The expanded one has to do the same.
class QuickEndShapesTheVowelTest : public ::testing::Test {
protected:
    struct Word {
        const wchar_t* telex;
        const wchar_t* vni;
        const wchar_t* text;
    };

    void SetUp() override { config_.quickEndConsonant = true; }

    [[nodiscard]] std::unique_ptr<TypingEngine> Typed(InputMethod method, const std::wstring& keys) {
        config_.inputMethod = method;
        auto engine = std::make_unique<TypingEngine>(config_);
        NextKey::Testing::TypeString(*engine, keys);
        return engine;
    }

    /// Checks the text on screen in all three methods, and after Space if it is a word.
    void ExpectWords(std::initializer_list<Word> words, bool keptBySpace = true) {
        for (const auto& word : words) {
            for (const auto method : {InputMethod::Telex, InputMethod::SimpleTelex, InputMethod::VNI}) {
                const wchar_t* keys = method == InputMethod::VNI ? word.vni : word.telex;
                const auto engine = Typed(method, keys);
                EXPECT_EQ(engine->Peek(), word.text) << keys << ", method " << static_cast<int>(method);
                if (keptBySpace) {
                    EXPECT_EQ(engine->Commit(), word.text) << keys << ", method " << static_cast<int>(method);
                }
            }
        }
    }

    TypingConfig config_;
};

TEST_F(QuickEndShapesTheVowelTest, CompletesTheHorns) {
    ExpectWords({
        {L"thuowg", L"thuo7g", L"thương"}, {L"huowg", L"huo7g", L"hương"}, {L"khuowg", L"khuo7g", L"khương"},
        {L"cuowg", L"cuo7g", L"cương"}, {L"phuowg", L"phuo7g", L"phương"}, {L"nhuowg", L"nhuo7g", L"nhương"},
        {L"thuowfg", L"thuo72g", L"thường"}, {L"thuowgf", L"thuo7g2", L"thường"}, {L"thuofgw", L"thuo2g7", L"thường"},
        {L"huowjg", L"huo75g", L"hượng"}, {L"huowgj", L"huo7g5", L"hượng"}, {L"khuowrg", L"khuo73g", L"khưởng"},
    });
    // In Telex a lone w starts the pair.
    EXPECT_EQ(Typed(InputMethod::Telex, L"twog")->Commit(), L"tương");
    EXPECT_EQ(Typed(InputMethod::Telex, L"wog")->Commit(), L"ương");
    // No Vietnamese words, so Space gives the keys back.
    ExpectWords({
        {L"thuowh", L"thuo7h", L"thươnh"}, {L"huowjh", L"huo75h", L"hượnh"},
        {L"thuowk", L"thuo7k", L"thươch"}, {L"khuowk", L"khuo7k", L"khươch"},
    }, false);
}

TEST_F(QuickEndShapesTheVowelTest, LeavesOpenSyllablesAlone) {
    ExpectWords({
        {L"huow", L"huo7", L"huơ"}, {L"khuow", L"khuo7", L"khuơ"},
        {L"thuowr", L"thuo73", L"thuở"}, {L"huowr", L"huo73", L"huở"},
    });
}

TEST_F(QuickEndShapesTheVowelTest, MovesTheToneOfTheOldPlacement) {
    config_.modernOrtho = false;
    ExpectWords({
        {L"hoafg", L"hoa2g", L"hoàng"}, {L"hoagf", L"hoag2", L"hoàng"}, {L"khoasg", L"khoa1g", L"khoáng"},
        {L"hoafh", L"hoa2h", L"hoành"}, {L"huyfh", L"huy2h", L"huỳnh"},
        {L"hoajk", L"hoa5k", L"hoạch"}, {L"hoakj", L"hoak5", L"hoạch"},
    });
}

TEST_F(QuickEndShapesTheVowelTest, CompletesAPendingCircumflex) {
    for (const auto method : {InputMethod::Telex, InputMethod::SimpleTelex}) {
        EXPECT_EQ(Typed(method, L"khuafag")->Peek(), L"khuầng");
    }
}

TEST_F(QuickEndShapesTheVowelTest, KeepsTheToneOfALiteralOo) {
    ExpectWords({
        {L"gooofg", L"goo2g", L"goòng"}, {L"vooofg", L"voo2g", L"voòng"}, {L"looorg", L"loo3g", L"loỏng"},
    });
    // No rhyme is spelled "oonh" or "ooch": the tone key was a letter of an English word.
    for (const auto method : {InputMethod::Telex, InputMethod::SimpleTelex}) {
        EXPECT_EQ(Typed(method, L"pooosh")->Peek(), L"poosh");
        EXPECT_EQ(Typed(method, L"mooork")->Peek(), L"moork");
    }
}

TEST_F(QuickEndShapesTheVowelTest, FollowsTheCaseOfTheKey) {
    ExpectWords({
        {L"THUOWG", L"THUO7G", L"THƯƠNG"}, {L"THUOWFG", L"THUO72G", L"THƯỜNG"}, {L"Thuowg", L"Thuo7g", L"Thương"},
        {L"HOAG", L"HOAG", L"HOANG"}, {L"HOAH", L"HOAH", L"HOANH"}, {L"HOAK", L"HOAK", L"HOACH"},
    });
}

TEST_F(QuickEndShapesTheVowelTest, BackspaceTakesOneLetterLikeTypedOut) {
    for (const auto method : {InputMethod::Telex, InputMethod::SimpleTelex}) {
        for (const wchar_t* keys : {L"thuowg", L"thuowng"}) {
            const auto engine = Typed(method, keys);
            engine->Backspace();
            EXPECT_EQ(engine->Peek(), L"thươn") << keys;
            engine->Backspace();
            EXPECT_EQ(engine->Peek(), L"thươ") << keys;
        }
    }
}

TEST_F(QuickEndShapesTheVowelTest, OffChangesNothing) {
    config_.quickEndConsonant = false;
    ExpectWords({
        {L"thuowg", L"thuo7g", L"thươg"}, {L"thuowh", L"thuo7h", L"thươh"}, {L"thuowk", L"thuo7k", L"thươk"},
        {L"hoafg", L"hoa2g", L"hoàg"}, {L"HOAG", L"HOAG", L"HOAG"},
    }, false);
    EXPECT_EQ(Typed(InputMethod::Telex, L"gooofg")->Peek(), L"goofg");
    EXPECT_EQ(Typed(InputMethod::VNI, L"voo2g")->Peek(), L"voo2g");
}

TEST_F(QuickEndShapesTheVowelTest, SameTextAsTypedOut) {
    struct Keyboard {
        InputMethod method;
        std::vector<std::wstring> vowels;
        std::vector<std::wstring> tones;
    };
    const Keyboard keyboards[] = {
        {InputMethod::Telex,
         {L"a", L"aw", L"aa", L"e", L"ee", L"i", L"ie", L"iee", L"o", L"oo", L"ow", L"oa", L"oaw", L"oe", L"u", L"uw",
          L"ua", L"uaa", L"ue", L"uee", L"uo", L"uoo", L"uow", L"uwow", L"uy", L"uye", L"y"},
         {L"", L"f", L"j"}},
        {InputMethod::VNI,
         {L"a", L"a8", L"a6", L"e", L"e6", L"i", L"ie", L"ie6", L"o", L"o6", L"o7", L"oa", L"oa8", L"oe", L"u", L"u7",
          L"ua", L"ua6", L"ue", L"ue6", L"uo", L"uo6", L"uo7", L"u7o7", L"uy", L"uye", L"y"},
         {L"", L"2", L"5"}},
    };
    constexpr std::pair<const wchar_t*, const wchar_t*> kEnds[] = {{L"g", L"ng"}, {L"h", L"nh"}, {L"k", L"ch"}};

    size_t typed = 0;
    std::vector<std::wstring> different;
    const auto compare = [&](InputMethod method, const std::wstring& before, const std::wstring& after) {
        for (const auto& [shortcut, letters] : kEnds) {
            // Behind a mark key that stayed a letter ("cefg") nothing expands.
            if (!Typed(method, before + shortcut)->Peek().ends_with(letters)) continue;
            ++typed;
            if (Typed(method, before + shortcut + after)->Peek() != Typed(method, before + letters + after)->Peek()) {
                different.push_back(before + shortcut + after);
            }
        }
    };
    for (const bool modern : {true, false}) {
        config_.modernOrtho = modern;
        for (const auto& keyboard : keyboards) {
            for (const std::wstring onset : {L"", L"c", L"h", L"kh", L"th", L"gi", L"qu"}) {
                for (const auto& vowel : keyboard.vowels) {
                    for (const auto& tone : keyboard.tones) {
                        compare(keyboard.method, onset + vowel + tone, L"");
                        compare(keyboard.method, onset + vowel, tone);
                    }
                }
            }
        }
    }
    EXPECT_GT(typed, 10000u);
    EXPECT_TRUE(different.empty()) << different.size() << " of " << typed << ", the first is " << different.front();
}

TEST(QuickEndConsonantRule, RegistryOrder_AfterToneAndModifier) {
    // Tone(10) → Modifier(20) → QuickEnd(30). Confirm by call sequence.
    StubTone toneExec;
    StubModifier modExec;
    CountingQuick quickExec;
    EngineRuleRegistry reg;
    reg.Register(std::make_unique<QuickEndConsonantRule>(quickExec));
    reg.Register(std::make_unique<ToneRule>(toneExec));
    reg.Register(std::make_unique<ModifierRule>(modExec));

    TypingConfig cfg;
    cfg.quickEndConsonant = true;
    std::vector<CharState> states;
    states.push_back(CharState{L'a', Modifier::None, Tone::None, false, false, 0, SIZE_MAX});
    std::vector<wchar_t> raw{L'a'};
    TypingEngine engine(cfg);

    auto ctx = makeCtx(states, raw, cfg, L'g');
    (void)reg.DispatchAtPhase(Phase::PostClassify, ctx, engine);
    // For action=None: ToneRule short-circuits Pass (no call), ModifierRule
    // short-circuits Pass (no call), QuickEnd pre-guards pass + delegates.
    EXPECT_EQ(toneExec.calls_, 0);
    EXPECT_EQ(modExec.calls_, 0);
    EXPECT_EQ(quickExec.endCalls_, 1);
}
