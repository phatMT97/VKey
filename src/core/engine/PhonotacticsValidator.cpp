// VKey - PhonotacticsValidator Implementation
// Copyright (c) 2024-2026 PhatMT. All rights reserved.
// SPDX-License-Identifier: GPL-3.0-only
//
// Vietnamese syllable structure: [C₁] + V + [C₂]
//
// The syllable is read left to right, one table step per letter. The tables are
// built at compile time from kVowelTable and the VCPair rules, which stay the
// only places to edit when a rhyme is missing.

#include "PhonotacticsValidator.h"
#include "TypingEngine.h"
#include "VietnamesePhonologyData.h"

#include <algorithm>
#include <array>
#include <iterator>

namespace NextKey {
namespace Phonology {

namespace {

// Packed-key encoding and VCPair rule data live in
// VietnamesePhonologyData.h. CharState-specific scanners stay local here.

//=============================================================================
// Vowel nucleus table
//=============================================================================

// Each entry: { key, canHaveEndConsonant }
struct VowelEntry {
    uint32_t key;
    bool canEnd;  // Can be followed by a final consonant?
    bool requiresEnd = false;
};

// Read at compile time only, to build NucleusTrie below.
constexpr VowelEntry kVowelTable[] = {
    // === Single vowels (can have end consonant) ===
    { Key1(VowelSlot(kA, kNone)), true },   // a
    { Key1(VowelSlot(kA, kCirc)), true, true },   // â requires rhyme closure
    { Key1(VowelSlot(kA, kBrev)), true },   // ă
    { Key1(VowelSlot(kE, kNone)), true },   // e
    { Key1(VowelSlot(kE, kCirc)), true },   // ê
    { Key1(VowelSlot(kI, kNone)), true },   // i
    { Key1(VowelSlot(kO, kNone)), true },   // o
    { Key1(VowelSlot(kO, kCirc)), true },   // ô
    { Key1(VowelSlot(kO, kHorn)), true },   // ơ
    { Key1(VowelSlot(kU, kNone)), true },   // u
    { Key1(VowelSlot(kU, kHorn)), true },   // ư
    { Key1(VowelSlot(kY, kNone)), true },   // y

    // === Double vowels WITHOUT end consonant ===
    { Key2(VowelSlot(kA, kNone), VowelSlot(kI, kNone)), false },  // ai
    { Key2(VowelSlot(kA, kNone), VowelSlot(kO, kNone)), false },  // ao
    { Key2(VowelSlot(kA, kNone), VowelSlot(kU, kNone)), false },  // au
    { Key2(VowelSlot(kA, kNone), VowelSlot(kY, kNone)), false },  // ay
    { Key2(VowelSlot(kA, kCirc), VowelSlot(kU, kNone)), false },  // âu
    { Key2(VowelSlot(kA, kCirc), VowelSlot(kY, kNone)), false },  // ây
    { Key2(VowelSlot(kE, kNone), VowelSlot(kO, kNone)), false },  // eo
    { Key2(VowelSlot(kE, kCirc), VowelSlot(kU, kNone)), false },  // êu
    { Key2(VowelSlot(kI, kNone), VowelSlot(kA, kNone)), false },  // ia
    { Key2(VowelSlot(kI, kNone), VowelSlot(kU, kNone)), false },  // iu
    { Key2(VowelSlot(kO, kNone), VowelSlot(kA, kNone)), true },   // oa (can have end: loan, hoàn)
    { Key2(VowelSlot(kO, kNone), VowelSlot(kI, kNone)), false },  // oi
    { Key2(VowelSlot(kO, kCirc), VowelSlot(kI, kNone)), false },  // ôi
    { Key2(VowelSlot(kO, kHorn), VowelSlot(kI, kNone)), false },  // ơi
    { Key2(VowelSlot(kU, kNone), VowelSlot(kA, kNone)), false },  // ua
    { Key2(VowelSlot(kU, kNone), VowelSlot(kI, kNone)), false },  // ui
    { Key2(VowelSlot(kU, kHorn), VowelSlot(kA, kNone)), false },  // ưa
    { Key2(VowelSlot(kU, kHorn), VowelSlot(kI, kNone)), false },  // ưi
    { Key2(VowelSlot(kU, kHorn), VowelSlot(kU, kNone)), false },  // ưu

    // === Double vowels WITH end consonant ===
    { Key2(VowelSlot(kI, kNone), VowelSlot(kE, kCirc)), true },   // iê
    { Key2(VowelSlot(kO, kNone), VowelSlot(kA, kBrev)), true },   // oă
    { Key2(VowelSlot(kO, kNone), VowelSlot(kE, kNone)), true },   // oe
    { Key2(VowelSlot(kO, kNone), VowelSlot(kO, kNone)), true },   // oo
    { Key2(VowelSlot(kU, kNone), VowelSlot(kA, kCirc)), true },   // uâ
    { Key2(VowelSlot(kU, kNone), VowelSlot(kE, kCirc)), true },   // uê
    { Key2(VowelSlot(kU, kNone), VowelSlot(kO, kCirc)), true },   // uô
    { Key2(VowelSlot(kU, kNone), VowelSlot(kO, kHorn)), true },   // uơ (huơ, quơ — horn only on o)
    { Key2(VowelSlot(kU, kNone), VowelSlot(kY, kNone)), true },   // uy
    { Key2(VowelSlot(kU, kHorn), VowelSlot(kO, kHorn)), true },   // ươ
    { Key2(VowelSlot(kY, kNone), VowelSlot(kE, kCirc)), true },   // yê

    // === Triple vowels WITHOUT end consonant ===
    { Key3(VowelSlot(kI, kNone), VowelSlot(kE, kCirc), VowelSlot(kU, kNone)), false },  // iêu
    { Key3(VowelSlot(kO, kNone), VowelSlot(kA, kNone), VowelSlot(kI, kNone)), false },  // oai
    { Key3(VowelSlot(kO, kNone), VowelSlot(kA, kNone), VowelSlot(kY, kNone)), false },  // oay
    { Key3(VowelSlot(kO, kNone), VowelSlot(kE, kNone), VowelSlot(kO, kNone)), false },  // oeo
    { Key3(VowelSlot(kO, kNone), VowelSlot(kA, kNone), VowelSlot(kO, kNone)), false },  // oao (ngoáo)
    { Key3(VowelSlot(kU, kNone), VowelSlot(kA, kCirc), VowelSlot(kY, kNone)), false },  // uây
    { Key3(VowelSlot(kU, kNone), VowelSlot(kO, kCirc), VowelSlot(kI, kNone)), false },  // uôi
    { Key3(VowelSlot(kU, kNone), VowelSlot(kY, kNone), VowelSlot(kA, kNone)), false },  // uya (khuya)
    { Key3(VowelSlot(kU, kNone), VowelSlot(kY, kNone), VowelSlot(kU, kNone)), false },  // uyu (khuỷu)
    { Key3(VowelSlot(kU, kHorn), VowelSlot(kO, kHorn), VowelSlot(kI, kNone)), false },  // ươi
    { Key3(VowelSlot(kU, kHorn), VowelSlot(kO, kHorn), VowelSlot(kU, kNone)), false },  // ươu

    // === Triple vowels WITH end consonant ===
    { Key3(VowelSlot(kU, kNone), VowelSlot(kY, kNone), VowelSlot(kE, kCirc)), true },   // uyê

    // === yêu is triple no-end ===
    { Key3(VowelSlot(kY, kNone), VowelSlot(kE, kCirc), VowelSlot(kU, kNone)), false },  // yêu
};

constexpr bool ListsANucleusTwice() {
    for (size_t i = 0; i < std::size(kVowelTable); ++i)
        for (size_t j = 0; j < i; ++j)
            if (kVowelTable[i].key == kVowelTable[j].key) return true;
    return false;
}
static_assert(!ListsANucleusTwice(), "only one of the two lines would count");

// Onsets and codas are kept in sets of one bit each.
template<typename TId>
constexpr uint32_t Bit(TId id) noexcept { return 1u << static_cast<uint8_t>(id); }

//=============================================================================
// Codas
//=============================================================================

enum class CodaId : uint8_t { Open, C, Ch, K, M, N, Ng, Nh, P, T, Count };

constexpr uint16_t kCodaBit[static_cast<size_t>(CodaId::Count)] = {
    0, F_c, F_ch, F_k, F_m, F_n, F_ng, F_nh, F_p, F_t};
constexpr uint32_t kStopCodas =
    Bit(CodaId::C) | Bit(CodaId::Ch) | Bit(CodaId::K) | Bit(CodaId::P) | Bit(CodaId::T);

//=============================================================================
// Onsets
//=============================================================================

enum class OnsetId : uint8_t {
    None, B, C, D, G, H, K, L, M, N, P, Q, R, S, T, V, X,
    Zwjf, Dd, Ch, Gh, Kh, Ng, Nh, Ph, Th, Tr, Ngh, Count
};
static_assert(static_cast<size_t>(OnsetId::Count) <= 32, "Bit() has room for 32 onsets");

// k, gh, ngh stand before e/i/y only, c before the others only, q before u only.
constexpr uint32_t kFrontOnly = Bit(OnsetId::K) | Bit(OnsetId::Gh) | Bit(OnsetId::Ngh);
// oe and oă need one of these onsets; oă also allows th (thoắng, #278).
constexpr uint32_t kBeforeOe =
    Bit(OnsetId::None) | Bit(OnsetId::H) | Bit(OnsetId::L) | Bit(OnsetId::T) | Bit(OnsetId::X) |
    Bit(OnsetId::Ch) | Bit(OnsetId::Kh) | Bit(OnsetId::Ng) | Bit(OnsetId::Nh) | Bit(OnsetId::Tr);

//=============================================================================
// Letters
//=============================================================================

struct LetterInfo {
    uint8_t vowel = kInvalidBaseIndex;  // BaseIndex, or kInvalidBaseIndex
    OnsetId onset = OnsetId::None;      // as the first letter of a word
    CodaId coda = CodaId::Open;         // as the first letter after the nucleus
};

constexpr auto kLetters = [] {
    std::array<LetterInfo, 26> letters{};
    for (wchar_t base = L'a'; base <= L'z'; ++base) letters[base - L'a'].vowel = BaseIndex(base);
    constexpr struct { wchar_t base; OnsetId id; } onsets[] = {
        {L'b', OnsetId::B}, {L'c', OnsetId::C}, {L'd', OnsetId::D}, {L'g', OnsetId::G},
        {L'h', OnsetId::H}, {L'k', OnsetId::K}, {L'l', OnsetId::L}, {L'm', OnsetId::M},
        {L'n', OnsetId::N}, {L'p', OnsetId::P}, {L'q', OnsetId::Q}, {L'r', OnsetId::R},
        {L's', OnsetId::S}, {L't', OnsetId::T}, {L'v', OnsetId::V}, {L'x', OnsetId::X},
        {L'z', OnsetId::Zwjf}, {L'w', OnsetId::Zwjf}, {L'j', OnsetId::Zwjf}, {L'f', OnsetId::Zwjf},
    };
    for (auto [base, id] : onsets) letters[base - L'a'].onset = id;
    constexpr struct { wchar_t base; CodaId id; } codas[] = {
        {L'c', CodaId::C}, {L'k', CodaId::K}, {L'm', CodaId::M},
        {L'n', CodaId::N}, {L'p', CodaId::P}, {L't', CodaId::T},
    };
    for (auto [base, id] : codas) letters[base - L'a'].coda = id;
    return letters;
}();

//=============================================================================
// Nucleus trie
//=============================================================================

// Of two readings of a word the better one is the smaller value.
static_assert(SyllableState::Valid < SyllableState::ValidPrefix &&
              SyllableState::ValidPrefix < SyllableState::Invalid);

// What is known about one trie node while the trie is being built.
struct NucleusFacts {
    const VowelEntry* self = nullptr;
    bool begins = false;           // a longer nucleus starts like this
    bool becomes = false;          // a nucleus, once the missing modifier is typed
    bool becomesWithCoda = false;  // ... and that nucleus takes a coda
};

constexpr SyllableState StateWithCoda(const NucleusFacts& facts, CodaId coda) {
    const VowelEntry* self = facts.self;
    if (coda == CodaId::Open) {
        if (self) return self->requiresEnd ? SyllableState::ValidPrefix : SyllableState::Valid;
        return facts.begins || facts.becomes ? SyllableState::ValidPrefix : SyllableState::Invalid;
    }
    if (!self || !self->canEnd)
        return facts.becomesWithCoda ? SyllableState::ValidPrefix : SyllableState::Invalid;
    // Final k exists in minority-language names only (Đắk Lắk, Đắk Nông). After ă
    // alone, or English words like "book" would pass as "bôk".
    if (coda == CodaId::K && self->key != Key1(VowelSlot(kA, kBrev))) return SyllableState::Invalid;
    // Only the nuclei listed in the VCPair rules restrict their codas.
    const uint16_t allowed = GetAllowedFinals(self->key);
    if (allowed == 0 || (allowed & kCodaBit[static_cast<size_t>(coda)])) return SyllableState::Valid;
    // A lone c or n can still grow into ch, ng, nh. "khuêc" and "huyc" are no
    // syllables, but they are the only route to "khuếch" and "huých" when the
    // mark is typed before the h; Invalid would latch spell check off. The Rust
    // engine allows them too.
    const uint16_t grown = coda == CodaId::C ? F_ch : coda == CodaId::N ? F_ng | F_nh : 0;
    return allowed & grown ? SyllableState::ValidPrefix : SyllableState::Invalid;
}

constexpr size_t kSlots = 24;  // 6 vowels x 4 modifiers

// Trie over vowel slots. It holds every nucleus, every nucleus that still
// lacks one modifier (ie -> iê), uo for ươ in three-vowel nuclei, and the
// beginnings of all of them. Nothing else can become a nucleus, so node 0
// means "dead".
struct NucleusTrie {
    static constexpr size_t kCapacity = 128;  // too small a value fails the build
    static constexpr uint8_t kRoot = 1;

    std::array<std::array<uint8_t, kSlots>, kCapacity> next{};
    std::array<uint32_t, kCapacity> outcomes{};  // a SyllableState per CodaId, 2 bits each
    uint8_t size = 2;

    template<typename TOnPath>
    constexpr uint8_t Insert(const uint8_t* slots, size_t count, TOnPath onPath) {
        uint8_t node = kRoot;
        for (size_t i = 0; i < count; ++i) {
            uint8_t& child = next[node][slots[i]];
            if (child == 0) child = size++;
            node = child;
            if (i + 1 < count) onPath(node);
        }
        return node;
    }
};

constexpr NucleusTrie kTrie = [] {
    NucleusTrie trie;
    std::array<NucleusFacts, NucleusTrie::kCapacity> facts{};

    for (const VowelEntry& entry : kVowelTable) {
        const size_t count = entry.key >> 24;
        uint8_t slots[3] = {};
        for (size_t i = 0; i < count; ++i)
            slots[i] = static_cast<uint8_t>(entry.key >> (8 * (count - 1 - i)));

        facts[trie.Insert(slots, count, [&](uint8_t node) { facts[node].begins = true; })].self = &entry;

        const auto addUnmarked = [&](size_t first, size_t last) {
            uint8_t bare[3] = {slots[0], slots[1], slots[2]};
            for (size_t i = first; i <= last; ++i) bare[i] = static_cast<uint8_t>(bare[i] & ~3u);
            NucleusFacts& unmarked = facts[trie.Insert(bare, count, [](uint8_t) {})];
            unmarked.becomes = true;
            unmarked.becomesWithCoda = unmarked.becomesWithCoda || entry.canEnd;
        };
        for (size_t i = 0; i < count; ++i)
            if (slots[i] & 3) addUnmarked(i, i);
        // One w marks both letters of uo: ruou -> rươu.
        if (count == 3 && slots[0] == VowelSlot(kU, kHorn) && slots[1] == VowelSlot(kO, kHorn))
            addUnmarked(0, 1);
    }

    for (size_t node = 0; node < trie.size; ++node) {
        for (uint8_t coda = 0; coda < static_cast<uint8_t>(CodaId::Count); ++coda) {
            const SyllableState state = StateWithCoda(facts[node], static_cast<CodaId>(coda));
            trie.outcomes[node] |= static_cast<uint32_t>(state) << (2 * coda);
        }
    }
    return trie;
}();

//=============================================================================
// Reading
//=============================================================================

// Facts about the tone and the modifiers read so far.
constexpr uint8_t kAnyModifier = 1;    // some vowel carries a modifier
constexpr uint8_t kToneSeen = 2;
constexpr uint8_t kToneOnMarked = 4;   // the toned vowel carries a modifier
constexpr uint8_t kTwoTones = 8;
constexpr uint8_t kGlide = 16;         // first vowel is the i of gi or the u of qu

// What the letters read so far amount to.
struct Reading {
    enum class Stage : uint8_t { Onset, Nucleus, Coda, Dead };

    Stage stage = Stage::Onset;
    OnsetId onset = OnsetId::None;
    uint8_t vowelCount = 0;
    uint8_t nucleus = 0;       // V starts right after the onset
    uint8_t glideNucleus = 0;  // gi/qu only: V starts after the i/u, 0 = no such reading
    CodaId coda = CodaId::Open;
    Tone firstTone = Tone::None;
    uint8_t marks = 0;
};
using Stage = Reading::Stage;

inline void ReadVowel(Reading& word, uint8_t base, const CharState& letter) noexcept {
    const auto modifier = static_cast<uint8_t>(letter.mod);
    const uint8_t slot = VowelSlot(base, modifier > kHorn ? kNone : modifier);

    if (word.stage == Stage::Onset) {
        const bool front = IsFrontBaseVowel(letter.base);
        if (((kFrontOnly & Bit(word.onset)) && !front) || (word.onset == OnsetId::C && front) ||
            (word.onset == OnsetId::Q && base != kU)) {
            word.stage = Stage::Dead;
            return;
        }
        word.stage = Stage::Nucleus;
        word.nucleus = kTrie.next[NucleusTrie::kRoot][slot];
    } else if (word.stage == Stage::Nucleus) {
        if (word.vowelCount == 1) {
            const uint8_t plainO = kTrie.next[NucleusTrie::kRoot][VowelSlot(kO, kNone)];
            const bool breveA = slot == VowelSlot(kA, kBrev);
            if (word.nucleus == plainO && (breveA || slot == VowelSlot(kE, kNone)) &&
                !(kBeforeOe & Bit(word.onset)) && !(breveA && word.onset == OnsetId::Th)) {
                word.stage = Stage::Dead;
                return;
            }
            // The i of gi and the u of qu may belong to the onset.
            if (word.marks & kGlide) word.glideNucleus = kTrie.next[NucleusTrie::kRoot][slot];
        } else {
            word.glideNucleus = kTrie.next[word.glideNucleus][slot];
        }
        word.nucleus = kTrie.next[word.nucleus][slot];
        if (word.nucleus == 0 && word.glideNucleus == 0) {
            word.stage = Stage::Dead;
            return;
        }
    } else {
        word.stage = Stage::Dead;
        return;
    }
    if (word.vowelCount == 0 && (word.onset == OnsetId::Q || (word.onset == OnsetId::G && base == kI)))
        word.marks |= kGlide;
    ++word.vowelCount;

    if (letter.HasModifier()) word.marks |= kAnyModifier;
    if (letter.HasTone()) {
        if (word.marks & kToneSeen) word.marks |= kTwoTones;
        word.marks |= kToneSeen;
        if (letter.HasModifier()) word.marks |= kToneOnMarked;
        if (word.firstTone == Tone::None) word.firstTone = letter.tone;
    }
}

// The onset that `letter` makes out of the onset read so far, None if there is none.
inline OnsetId ExtendOnset(OnsetId onset, const LetterInfo& info, const CharState& letter,
                           bool allowZwjf) noexcept {
    if (onset == OnsetId::None) {
        if (letter.IsD() && letter.HasModifier()) return OnsetId::Dd;
        return info.onset == OnsetId::Zwjf && !allowZwjf ? OnsetId::None : info.onset;
    }
    if (letter.base == L'h') {
        switch (onset) {
            case OnsetId::C: return OnsetId::Ch;
            case OnsetId::G: return OnsetId::Gh;
            case OnsetId::K: return OnsetId::Kh;
            case OnsetId::N: return OnsetId::Nh;
            case OnsetId::P: return OnsetId::Ph;
            case OnsetId::T: return OnsetId::Th;
            case OnsetId::Ng: return OnsetId::Ngh;
            default: return OnsetId::None;
        }
    }
    if (letter.base == L'g' && onset == OnsetId::N) return OnsetId::Ng;
    if (letter.base == L'r' && onset == OnsetId::T) return OnsetId::Tr;
    return OnsetId::None;
}

inline void ReadConsonant(Reading& word, const LetterInfo& info, const CharState& letter,
                          bool allowZwjf) noexcept {
    switch (word.stage) {
        case Stage::Onset:
            word.onset = ExtendOnset(word.onset, info, letter, allowZwjf);
            if (word.onset == OnsetId::None) word.stage = Stage::Dead;
            return;
        case Stage::Nucleus:
            word.coda = info.coda;
            word.stage = info.coda == CodaId::Open ? Stage::Dead : Stage::Coda;
            return;
        case Stage::Coda:
            if (word.coda == CodaId::C && letter.base == L'h') word.coda = CodaId::Ch;
            else if (word.coda == CodaId::N && letter.base == L'g') word.coda = CodaId::Ng;
            else if (word.coda == CodaId::N && letter.base == L'h') word.coda = CodaId::Nh;
            else word.stage = Stage::Dead;
            return;
        case Stage::Dead:
            return;
    }
}

inline void ReadLetter(Reading& word, const CharState& letter, bool allowZwjf) noexcept {
    if (letter.base < L'a' || letter.base > L'z') {
        word.stage = Stage::Dead;
        return;
    }
    const LetterInfo& info = kLetters[letter.base - L'a'];
    if (info.vowel != kInvalidBaseIndex) ReadVowel(word, info.vowel, letter);
    else ReadConsonant(word, info, letter, allowZwjf);
}

inline SyllableState StateOfNucleus(const Reading& word, uint8_t nucleus) noexcept {
    const auto state = static_cast<SyllableState>(
        kTrie.outcomes[nucleus] >> (2 * static_cast<uint8_t>(word.coda)) & 3);
    const bool stopTone = word.firstTone == Tone::None || word.firstTone == Tone::Acute ||
                          word.firstTone == Tone::Dot;
    // Stop codas take sắc and nặng only.
    return state == SyllableState::Valid && !stopTone && (kStopCodas & Bit(word.coda))
        ? SyllableState::Invalid : state;
}

inline SyllableState StateOf(const Reading& word) noexcept {
    if (word.stage == Stage::Dead) return SyllableState::Invalid;
    if (word.stage == Stage::Onset) return SyllableState::ValidPrefix;
    // One tone at most, and it sits on the marked vowel if there is one. This
    // rejects "của" + a: c,ủ,â would pass otherwise, because uâ is a nucleus (chuẩn).
    if (word.marks & kTwoTones) return SyllableState::Invalid;
    if ((word.marks & (kToneSeen | kAnyModifier | kToneOnMarked)) == (kToneSeen | kAnyModifier))
        return SyllableState::Invalid;
    if (word.onset == OnsetId::Q && word.vowelCount == 1 && word.stage == Stage::Nucleus)
        return SyllableState::ValidPrefix;  // qu
    return std::min(StateOfNucleus(word, word.nucleus), StateOfNucleus(word, word.glideNucleus));
}

}  // namespace

SyllableState ValidateSyllableState(const CharState* states, size_t count, bool allowZwjf) noexcept {
    if (count == 0) return SyllableState::ValidPrefix;
    if (count > 8) return SyllableState::Invalid;  // onset 3 + nucleus 3 + coda 2
    Reading word;
    for (size_t i = 0; i < count && word.stage != Stage::Dead; ++i) ReadLetter(word, states[i], allowZwjf);
    return StateOf(word);
}

}  // namespace Phonology
}  // namespace NextKey
