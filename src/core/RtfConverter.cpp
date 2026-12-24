// VKey - Code table conversion inside RTF documents
// SPDX-License-Identifier: GPL-3.0-only
//
// Follows the Rich Text Format specification 1.9.1. Only the bytes that spell a
// changed letter are replaced; the reader needs to understand just enough markup
// to tell document text from everything else.

#include "RtfConverter.h"

#include "core/QuickConvertLogic.h"
#include "core/TextFileCodec.h"
#include "core/engine/CodeTableConverter.h"
#include "core/engine/VietnameseTables.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace NextKey::RtfConverter {
namespace {

constexpr wchar_t kUnknownCharacter = 0xFFFD;

// \fcharsetN
constexpr int64_t kDefaultCharset = 1;
constexpr int64_t kSymbolCharset = 2;
constexpr int64_t kShiftJisCharset = 128;

/// One character of the document and the bytes that spell it.
struct Character {
    size_t begin = 0;
    size_t end = 0;
    wchar_t value = 0;
    uint8_t fallbackCount = 1;      // \ucN: how many plain characters follow a \uN here
    bool fixed = false;             // never rewritten: a break, a symbol, a foreign code page
    bool afterControlWord = false;  // directly behind a control word that has no space
    bool capitalFont = false;       // in a TCVN3 font that draws every letter as a capital
    bool optionalHyphen = false;    // spelled "\-"
    CodeTable table = CodeTable::UnicodeCompound;  // the table to read it with
};

using Flow = std::vector<Character>;

template <size_t N>
bool Contains(const std::array<std::string_view, N>& words, std::string_view word) noexcept {
    return std::find(words.begin(), words.end(), word) != words.end();
}

/// Text of its own beside the body. Some sit inside groups that are skipped.
constexpr std::array<std::string_view, 14> kTextDestinations = {
    "header", "headerl", "headerr", "headerf", "footer", "footerl", "footerr", "footerf",
    "footnote", "annotation", "shptxt", "dptxbxtext", "xe", "tc",
};

/// Groups that hold no document text although they are not marked with \*.
constexpr std::array<std::string_view, 9> kSkippedDestinations = {
    "colortbl", "stylesheet", "info", "pict", "listtext", "pntext", "fldinst", "objdata",
    "objclass",
};

/// Control words that stand for a character. Where one breaks the text decides which
/// letter starts a word or a sentence.
constexpr std::pair<std::string_view, wchar_t> kCharacterWords[] = {
    {"par", L'\n'},       {"line", L'\n'},       {"sect", L'\n'},        {"page", L'\n'},
    {"column", L'\n'},    {"cell", L'\n'},       {"nestcell", L'\n'},    {"row", L'\n'},
    {"tab", L'\t'},       {"emspace", L' '},     {"enspace", L' '},      {"qmspace", L' '},
    {"emdash", L'—'},     {"endash", L'–'},      {"bullet", L'•'},       {"lquote", L'‘'},
    {"rquote", L'’'},     {"ldblquote", L'“'},   {"rdblquote", L'”'},
};

constexpr bool IsLetter(char ch) noexcept {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

constexpr bool IsDigit(char ch) noexcept { return ch >= '0' && ch <= '9'; }

constexpr int HexValue(char ch) noexcept {
    if (IsDigit(ch)) return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

wchar_t FromCp1258(uint8_t byte) noexcept {
    switch (byte) {
        case 0xC3: return 0x0102;  // Ă
        case 0xCC: return 0x0300;  // combining grave
        case 0xD0: return 0x0110;  // Đ
        case 0xD2: return 0x0309;  // combining hook above
        case 0xD5: return 0x01A0;  // Ơ
        case 0xDD: return 0x01AF;  // Ư
        case 0xDE: return 0x0303;  // combining tilde
        case 0xE3: return 0x0103;  // ă
        case 0xEC: return 0x0301;  // combining acute
        case 0xF0: return 0x0111;  // đ
        case 0xF2: return 0x0323;  // combining dot below
        case 0xF5: return 0x01A1;  // ơ
        case 0xFD: return 0x01B0;  // ư
        case 0xFE: return 0x20AB;  // ₫
        default:   return TextFileCodec::FromCp1252(byte);
    }
}

/// The Vietnamese letters of code page 1250: WordPad writes Ă and Đ with an Eastern European font.
wchar_t FromCp1250(uint8_t byte) noexcept {
    switch (byte) {
        case 0xC3: return 0x0102;  // Ă
        case 0xD0: return 0x0110;  // Đ
        case 0xE3: return 0x0103;  // ă
        case 0xF0: return 0x0111;  // đ
        case 0xC1: case 0xC2: case 0xC9: case 0xCD: case 0xD3: case 0xD4: case 0xDA: case 0xDD:
        case 0xE1: case 0xE2: case 0xE9: case 0xED: case 0xF3: case 0xF4: case 0xFA: case 0xFD:
            return static_cast<wchar_t>(byte);
        default:
            return kUnknownCharacter;
    }
}

wchar_t FromCodePage(uint8_t byte, int64_t codePage) noexcept {
    switch (codePage) {
        case 1250: return FromCp1250(byte);
        case 1252: return TextFileCodec::FromCp1252(byte);
        case 1258: return FromCp1258(byte);
        default:   return kUnknownCharacter;
    }
}

/// TCVN3 and VNI only read right in a font made for them.
constexpr bool NeedsOwnFont(CodeTable table) noexcept {
    return table == CodeTable::TCVN3 || table == CodeTable::VNIWindows;
}

/// The table that a font draws: ".VnTime" is TCVN3, "VNI-Times" is VNI. Every other font
/// holds Unicode characters: code page 1258 arrives as letters and combining marks, just
/// like Unicode Compound, and writers use it for plain Unicode text too.
CodeTable TableOfFont(std::string_view name) noexcept {
    const auto startsWith = [name](std::string_view lowerPrefix) noexcept {
        return name.size() >= lowerPrefix.size() &&
               std::equal(lowerPrefix.begin(), lowerPrefix.end(), name.begin(),
                          [](char lower, char ch) { return lower == (ch >= 'A' && ch <= 'Z' ? ch + 32 : ch); });
    };
    if (startsWith(".vn")) return CodeTable::TCVN3;
    if (startsWith("vni")) return CodeTable::VNIWindows;
    return CodeTable::UnicodeCompound;
}

class Reader {
public:
    explicit Reader(std::string_view rtf) : rtf_(rtf) {}

    /// The body first, then every header, footnote and text box on its own: a footnote
    /// must not end the sentence it stands in.
    [[nodiscard]] std::vector<Flow> Read() {
        while (position_ < rtf_.size()) {
            const size_t begin = position_;
            afterControlWord_ = begin == openWordEnd_;
            const char ch = rtf_[position_++];
            switch (ch) {
                case '{':
                    groups_.push_back(groups_.back());
                    groups_.back().optional = false;
                    break;
                case '}':
                    if (groups_.size() > 1) groups_.pop_back();
                    break;
                case '\\':
                    ReadControl(begin);
                    break;
                case '\r':
                case '\n':
                    break;  // only wraps the file; paragraphs end with \par
                default:
                    AddByte(begin, static_cast<uint8_t>(ch));
            }
        }
        return std::move(flows_);
    }

private:
    struct Font {
        int64_t charset = kDefaultCharset;
        std::string name;
    };

    struct Group {
        int64_t font = 0;
        size_t flow = 0;
        uint8_t fallbackCount = 1;
        bool skipped = false;    // no document text in here
        bool fontTable = false;
        bool optional = false;   // \* seen: old readers may skip the destination that follows
    };

    [[nodiscard]] char At(size_t position) const noexcept {
        return position < rtf_.size() ? rtf_[position] : '\0';
    }

    void ReadControl(size_t begin) {
        const char symbol = At(position_);
        if (IsLetter(symbol)) {
            ReadControlWord(begin);
            return;
        }
        position_ = std::min(position_ + 1, rtf_.size());
        switch (symbol) {
            case '\'': {
                const int high = HexValue(At(position_));
                const int low = HexValue(At(position_ + 1));
                if (high < 0 || low < 0) return;
                position_ += 2;
                AddByte(begin, static_cast<uint8_t>(high * 16 + low));
                return;
            }
            case '\\':
            case '{':
            case '}':
                AddByte(begin, static_cast<uint8_t>(symbol));
                return;
            case '*':
                groups_.back().optional = true;
                return;
            case '-':
                Add(begin, 0x00AD, false, true);
                return;
            case '~':
                Add(begin, L' ', true);
                return;
            case '_':
                Add(begin, L'-', true);
                return;
            case '\r':
            case '\n':
                Add(begin, L'\n', true);
                return;
            default:
                return;
        }
    }

    void ReadControlWord(size_t begin) {
        const size_t nameBegin = position_;
        while (IsLetter(At(position_))) ++position_;
        const std::string_view word = rtf_.substr(nameBegin, position_ - nameBegin);
        const std::optional<int64_t> number = ReadNumber();
        if (At(position_) == ' ') {
            ++position_;
        } else {
            openWordEnd_ = position_;
        }

        Group& group = groups_.back();
        const bool optional = std::exchange(group.optional, false);
        if (word == "bin") {
            const auto length = static_cast<uint64_t>(std::max<int64_t>(number.value_or(0), 0));
            position_ += static_cast<size_t>(std::min<uint64_t>(length, rtf_.size() - position_));
        } else if (word == "u" && number) {
            SkipFallback(group.fallbackCount);
            Add(begin, static_cast<wchar_t>(static_cast<uint16_t>(*number)), false);
        } else if (word == "uc") {
            group.fallbackCount = static_cast<uint8_t>(std::clamp<int64_t>(number.value_or(1), 0, 255));
        } else if (Contains(kTextDestinations, word)) {
            group.skipped = false;
            group.flow = flows_.size();
            flows_.emplace_back();
        } else if (word == "fonttbl") {
            group.skipped = true;
            group.fontTable = true;
        } else if (optional ? word != "ud" : Contains(kSkippedDestinations, word)) {
            group.skipped = true;
            group.fontTable = false;
        } else if (word == "f") {
            (group.fontTable ? definedFont_ : group.font) = number.value_or(0);
        } else if (word == "fcharset") {
            fonts_[definedFont_].charset = number.value_or(kDefaultCharset);
        } else if (word == "deff") {
            defaultFont_ = group.font = number.value_or(0);
        } else if (word == "plain") {
            group.font = defaultFont_;
        } else if (word == "ansicpg") {
            documentCodePage_ = number.value_or(documentCodePage_);
        } else {
            for (const auto& [name, value] : kCharacterWords) {
                if (word == name) Add(begin, value, true);
            }
        }
    }

    [[nodiscard]] std::optional<int64_t> ReadNumber() noexcept {
        constexpr int64_t kLimit = 1'000'000'000'000;
        const bool negative = At(position_) == '-';
        size_t digit = position_ + (negative ? 1 : 0);
        if (!IsDigit(At(digit))) return std::nullopt;
        int64_t value = 0;
        for (; IsDigit(At(digit)); ++digit) {
            if (value < kLimit) value = value * 10 + (rtf_[digit] - '0');
        }
        position_ = digit;
        return negative ? -value : value;
    }

    /// Moves past the characters that stand in for a \uN in readers without Unicode.
    /// Stops at markup, so a file that leaves them out never loses any.
    void SkipFallback(int count) noexcept {
        while (count > 0 && position_ < rtf_.size()) {
            const char ch = rtf_[position_];
            if (ch == '{' || ch == '}') return;
            size_t length = 1;
            if (ch == '\\') {
                const char symbol = At(position_ + 1);
                if (std::string_view("'\\{}~_-").find(symbol) == std::string_view::npos) return;
                length = symbol == '\'' ? 4 : 2;
            }
            position_ = std::min(position_ + length, rtf_.size());
            if (ch != '\r' && ch != '\n') --count;
        }
    }

    void AddByte(size_t begin, uint8_t byte) {
        const Group& group = groups_.back();
        if (group.fontTable) {
            if (byte != ';') fonts_[definedFont_].name += static_cast<char>(byte);
            return;
        }
        if (group.skipped) return;

        const int64_t charset = FontOf(group).charset;
        if (IsTrailByte(byte, charset)) {
            Add(begin, kUnknownCharacter, true);
        } else if (byte < 0x80) {
            Add(begin, static_cast<wchar_t>(byte), false);
        } else {
            const wchar_t value = FromCodePage(byte, CodePageOf(charset));
            Add(begin, value, value == kUnknownCharacter);
        }
    }

    /// Follows the lead and trail bytes of East Asian text: a trail byte can look like
    /// a plain letter.
    [[nodiscard]] bool IsTrailByte(uint8_t byte, int64_t charset) noexcept {
        if (std::exchange(expectTrailByte_, false)) return true;
        expectTrailByte_ = IsDoubleByteCharset(charset) && byte > 0x80 && byte < 0xFF &&
            !(charset == kShiftJisCharset && byte >= 0xA0 && byte <= 0xDF);
        return false;
    }

    [[nodiscard]] static bool IsDoubleByteCharset(int64_t charset) noexcept {
        return charset == kShiftJisCharset || charset == 129 || charset == 130 ||
               charset == 134 || charset == 136;
    }

    /// 0 for a code page without Vietnamese letters.
    [[nodiscard]] int64_t CodePageOf(int64_t charset) const noexcept {
        switch (charset) {
            case 0:               return 1252;
            case kDefaultCharset: return documentCodePage_;
            case 163:             return 1258;
            case 238:             return 1250;
            default:              return 0;
        }
    }

    [[nodiscard]] const Font& FontOf(const Group& group) const noexcept {
        static const Font kUnlistedFont;
        const auto it = fonts_.find(group.font);
        return it == fonts_.end() ? kUnlistedFont : it->second;
    }

    void Add(size_t begin, wchar_t value, bool fixed, bool optionalHyphen = false) {
        const Group& group = groups_.back();
        if (group.skipped) return;
        const Font& font = FontOf(group);
        const CodeTable table = TableOfFont(font.name);
        // The ABC font family names its capital fonts with a final H: .VnTime, .VnTimeH
        const bool capitalFont = table == CodeTable::TCVN3 && font.name.ends_with('H');
        flows_[group.flow].push_back({begin, position_, value, group.fallbackCount,
                                      fixed || font.charset == kSymbolCharset,
                                      afterControlWord_, capitalFont, optionalHyphen, table});
    }

    std::string_view rtf_;
    size_t position_ = 0;
    size_t openWordEnd_ = std::string_view::npos;  // end of the last control word without a space
    bool afterControlWord_ = false;                // the current token starts there
    std::vector<Group> groups_{Group{}};
    std::vector<Flow> flows_{Flow{}};
    std::unordered_map<int64_t, Font> fonts_;
    int64_t definedFont_ = 0;
    int64_t defaultFont_ = 0;
    int64_t documentCodePage_ = 1252;
    bool expectTrailByte_ = false;
};

bool IsVietnameseLetter(wchar_t value) noexcept {
    return value >= 0x80 && CodeTableConverter::HasCode(value, CodeTable::VNIWindows);
}

/// Corrects the tables that the fonts gave:
/// - A Vietnamese letter beyond a byte shows that the text in such fonts is Unicode. A
///   conversion leaves it in a TCVN3 or VNI font until the user switches the font.
/// - Without such a letter, and without a single `source` letter in a font of that table,
///   the fonts were switched or never named, and the ordinary ones hold text in the table.
void SettleTables(std::vector<Flow>& flows, CodeTable source) {
    const auto sourceCodes = CodeTableConverter::LetterCodes(source);
    bool hasSourceFont = false;
    std::array<bool, 5> holdsUnicode{};  // by CodeTable
    const auto isUnicode = [&holdsUnicode](CodeTable table) -> bool& {
        return holdsUnicode[static_cast<size_t>(table)];
    };
    for (const Flow& flow : flows) {
        for (const Character& character : flow) {
            if (character.fixed) continue;
            if (character.value > 0xFF) {
                const bool isMark = character.value >= 0x0300 && character.value <= 0x0323;
                if (isMark || IsVietnameseLetter(character.value)) isUnicode(character.table) = true;
            } else if (character.table == source && sourceCodes[character.value]) {
                hasSourceFont = true;
            }
        }
    }
    const bool fontsWereSwitched =
        !hasSourceFont && !isUnicode(source) && !isUnicode(CodeTable::UnicodeCompound);
    for (Flow& flow : flows) {
        for (Character& character : flow) {
            if (isUnicode(character.table)) {
                character.table = CodeTable::UnicodeCompound;
            } else if (fontsWereSwitched && !NeedsOwnFont(character.table)) {
                character.table = source;
            }
        }
        // WordPad also writes the TCVN3 letter "ư" (0xAD) as an optional hyphen.
        std::erase_if(flow, [](const Character& character) {
            return character.optionalHyphen && character.table != CodeTable::TCVN3;
        });
    }
}

/// A Vietnamese letter or any other character; some tables spell a letter with two.
struct Letter {
    size_t first = 0;  // index in the flow
    size_t count = 1;
    wchar_t value = 0;
    CodeTable table = CodeTable::UnicodeCompound;
};

std::vector<Letter> DecodeLetters(const Flow& flow) {
    std::vector<Letter> letters;
    letters.reserve(flow.size());
    for (size_t i = 0; i < flow.size();) {
        Letter letter{i, 1, flow[i].value, flow[i].table};
        if (!flow[i].fixed) {
            std::wstring decoded;
            if (i + 1 < flow.size() && !flow[i + 1].fixed) {
                // Word can keep plain letters in a font of their own, so the mark decides.
                const CodeTable table = flow[i + 1].table;
                if (table == letter.table || flow[i].value < 0x80) {
                    decoded = CodeTableConverter::DecodeString({flow[i].value, flow[i + 1].value}, table);
                }
            }
            if (decoded.size() == 1) {
                letter.count = 2;
                letter.table = flow[i + 1].table;
            } else {
                decoded = CodeTableConverter::DecodeString({flow[i].value}, letter.table);
            }
            letter.value = decoded.front();
            if (letter.table == CodeTable::TCVN3 && flow[i].capitalFont) {
                letter.value = ToUpperVietnamese(letter.value);
            }
        }
        i += letter.count;
        letters.push_back(letter);
    }
    return letters;
}

/// Writes a character the way RTF spells it.
void AppendCharacter(std::string& out, wchar_t value, uint8_t fallbackCount) {
    if (value < 0x80) {
        if (value == L'\\' || value == L'{' || value == L'}') out += '\\';
        out += static_cast<char>(value);
        return;
    }
    out += "\\u" + std::to_string(static_cast<int16_t>(value));
    if (fallbackCount == 0) out += ' ';  // else the first '?' ends the number
    out.append(fallbackCount, '?');
}

struct Edit {
    size_t begin = 0;
    size_t end = 0;
    std::string text;
    bool afterControlWord = false;
};

std::string ApplyEdits(std::string_view rtf, std::vector<Edit>& edits) {
    std::sort(edits.begin(), edits.end(),
              [](const Edit& a, const Edit& b) { return a.begin < b.begin; });
    std::string out;
    out.reserve(rtf.size() + edits.size() * 4);
    size_t copied = 0;
    bool openControlWord = false;
    for (const Edit& edit : edits) {
        if (edit.begin > copied) {
            out.append(rtf, copied, edit.begin - copied);
            openControlWord = edit.afterControlWord;
        }
        // "\b" + "a" would read as the control word "\ba".
        if (openControlWord && !edit.text.starts_with('\\')) out += ' ';
        openControlWord = false;
        out += edit.text;
        copied = edit.end;
    }
    out.append(rtf, copied);
    return out;
}

}  // namespace

bool IsRtf(std::string_view bytes) noexcept {
    return bytes.starts_with("{\\rtf");
}

std::optional<Result> Convert(std::string_view rtf, const ConvertConfig& config) {
    const auto from = static_cast<CodeTable>(config.sourceEncoding);
    const auto to = static_cast<CodeTable>(config.destEncoding);
    const CodeTable source = NeedsOwnFont(from) ? from : CodeTable::UnicodeCompound;
    const CodeTable target = to == CodeTable::VietnameseLocale ? CodeTable::UnicodeCompound : to;
    const auto letterCodes = CodeTableConverter::LetterCodes(target);

    std::vector<Flow> flows = Reader(rtf).Read();
    SettleTables(flows, source);

    Result result;
    std::vector<Edit> edits;
    bool hasText = false;
    bool hasSourceLetter = false;
    bool hasOtherLetter = false;
    for (const Flow& flow : flows) {
        const std::vector<Letter> letters = DecodeLetters(flow);
        std::wstring text;
        text.reserve(letters.size());
        for (const Letter& letter : letters) text += letter.value;
        const std::wstring converted = ApplyTextOptions(text, config);

        for (size_t i = 0; i < letters.size(); ++i) {
            const Letter& letter = letters[i];
            const Character& first = flow[letter.first];
            if (first.fixed) continue;
            hasText = true;
            const bool inSource = letter.table == source;
            if (IsVietnameseLetter(letter.value)) (inSource ? hasSourceLetter : hasOtherLetter) = true;
            const bool converts = inSource && from != to;
            if (!converts && converted[i] == text[i]) continue;

            // The text options change letters, not tables. Unicode letters stay Unicode even
            // in a document that is otherwise TCVN3 or VNI.
            CodeTable table = inSource ? target : letter.table;
            if (!converts && (first.value > 0xFF || (!inSource && !NeedsOwnFont(table)))) {
                table = CodeTable::Unicode;
            }
            EncodedChar code = CodeTableConverter::ConvertChar(converted[i], table);
            if (converts && converted[i] < 0x100 && letterCodes[converted[i]] &&
                !CodeTableConverter::HasCode(converted[i], target)) {
                code = {{L'?', 0}, 1};
                ++result.lostCount;
            }
            const bool same = code.count == letter.count && code.units[0] == first.value &&
                (code.count == 1 || code.units[1] == flow[letter.first + 1].value);
            if (same) continue;

            Edit edit{first.begin, first.end, {}, first.afterControlWord};
            for (uint8_t unit = 0; unit < code.count; ++unit) {
                AppendCharacter(edit.text, code.units[unit], first.fallbackCount);
            }
            edits.push_back(std::move(edit));
            if (letter.count == 2) {
                const Character& second = flow[letter.first + 1];
                edits.push_back({second.begin, second.end, {}, second.afterControlWord});
            }
        }
    }
    if (!hasText) return std::nullopt;
    result.wrongSource = from != to && hasOtherLetter && !hasSourceLetter;
    result.bytes = ApplyEdits(rtf, edits);
    return result;
}

}  // namespace NextKey::RtfConverter
