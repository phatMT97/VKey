// VKey - Bytes <-> text for the files VKey converts and imports
// SPDX-License-Identifier: GPL-3.0-only

#include "TextFileCodec.h"

#include "core/engine/CodeTableConverter.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace NextKey::TextFileCodec {
namespace {

constexpr uint32_t kReplacementChar = 0xFFFD;
constexpr std::string_view kUtf8Bom = "\xEF\xBB\xBF";
constexpr std::string_view kUtf16LeBom = "\xFF\xFE";
constexpr std::string_view kUtf16BeBom = "\xFE\xFF";

// Windows-1252 bytes 0x80-0x9F. The five unassigned ones keep their C1 code point,
// as Windows maps them; from 0xA0 on a byte has the same value in Unicode.
constexpr std::array<uint32_t, 32> kCp1252High = {
    0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
    0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
    0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
    0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178,
};

bool IsSurrogate(uint32_t codePoint) noexcept {
    return codePoint >= 0xD800 && codePoint <= 0xDFFF;
}

void AppendCodePoint(std::wstring& out, uint32_t codePoint) {
    if constexpr (sizeof(wchar_t) == 2) {
        if (codePoint > 0xFFFF) {
            codePoint -= 0x10000;
            out += static_cast<wchar_t>(0xD800 + (codePoint >> 10));
            out += static_cast<wchar_t>(0xDC00 + (codePoint & 0x3FF));
            return;
        }
    }
    out += static_cast<wchar_t>(codePoint);
}

/// Reads one character and moves `i` past it. A surrogate pair is one character;
/// an unpaired surrogate comes back as itself.
uint32_t NextCodePoint(const std::wstring& text, size_t& i) noexcept {
    const auto unit = static_cast<uint32_t>(text[i++]);
    if (unit < 0xD800 || unit > 0xDBFF || i == text.size()) return unit;
    const auto low = static_cast<uint32_t>(text[i]);
    if (low < 0xDC00 || low > 0xDFFF) return unit;
    ++i;
    return 0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00);
}

/// Reads one UTF-8 character and moves `i` past it. Overlong forms, surrogates and
/// cut-off sequences give U+FFFD, like MultiByteToWideChar.
uint32_t NextUtf8CodePoint(std::string_view bytes, size_t& i) noexcept {
    const auto lead = static_cast<uint8_t>(bytes[i++]);
    if (lead < 0x80) return lead;

    int trailing = 0;
    uint32_t codePoint = 0;
    if (lead >= 0xC2 && lead <= 0xDF) {
        trailing = 1;
        codePoint = lead & 0x1Fu;
    } else if (lead >= 0xE0 && lead <= 0xEF) {
        trailing = 2;
        codePoint = lead & 0x0Fu;
    } else if (lead >= 0xF0 && lead <= 0xF4) {
        trailing = 3;
        codePoint = lead & 0x07u;
    } else {
        return kReplacementChar;
    }

    // Only the first trailing byte has a narrower range, for these four leads.
    uint32_t low = lead == 0xE0 ? 0xA0u : lead == 0xF0 ? 0x90u : 0x80u;
    uint32_t high = lead == 0xED ? 0x9Fu : lead == 0xF4 ? 0x8Fu : 0xBFu;
    for (; trailing > 0; --trailing) {
        if (i == bytes.size()) return kReplacementChar;
        const uint32_t byte = static_cast<uint8_t>(bytes[i]);
        if (byte < low || byte > high) return kReplacementChar;
        codePoint = (codePoint << 6) | (byte & 0x3Fu);
        low = 0x80;
        high = 0xBF;
        ++i;
    }
    return codePoint;
}

std::wstring DecodeUtf8(std::string_view bytes) {
    std::wstring text;
    text.reserve(bytes.size());
    for (size_t i = 0; i < bytes.size();) AppendCodePoint(text, NextUtf8CodePoint(bytes, i));
    return text;
}

std::string EncodeUtf8(const std::wstring& text) {
    std::string bytes;
    bytes.reserve(text.size());
    for (size_t i = 0; i < text.size();) {
        uint32_t codePoint = NextCodePoint(text, i);
        if (IsSurrogate(codePoint)) codePoint = kReplacementChar;
        if (codePoint < 0x80) {
            bytes += static_cast<char>(codePoint);
            continue;
        }
        if (codePoint < 0x800) {
            bytes += static_cast<char>(0xC0 | (codePoint >> 6));
        } else {
            if (codePoint < 0x10000) {
                bytes += static_cast<char>(0xE0 | (codePoint >> 12));
            } else {
                bytes += static_cast<char>(0xF0 | (codePoint >> 18));
                bytes += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
            }
            bytes += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        }
        bytes += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
    return bytes;
}

std::wstring DecodeUtf16(std::string_view bytes, bool bigEndian) {
    std::wstring units;
    units.reserve(bytes.size() / 2 + 1);
    for (size_t i = 0; i + 1 < bytes.size(); i += 2) {
        const uint32_t first = static_cast<uint8_t>(bytes[i]);
        const uint32_t second = static_cast<uint8_t>(bytes[i + 1]);
        units += static_cast<wchar_t>(bigEndian ? (first << 8) | second : (second << 8) | first);
    }
    // Half a unit at the end means the file was cut: show it instead of dropping it.
    if (bytes.size() % 2 != 0) units += static_cast<wchar_t>(kReplacementChar);
    return units;
}

std::wstring WidenLegacyBytes(std::string_view bytes, CodeTable table) {
    const auto letterCodes = CodeTableConverter::LetterCodes(table);
    std::wstring text;
    text.reserve(bytes.size());
    for (const char ch : bytes) {
        const auto byte = static_cast<uint8_t>(ch);
        text += letterCodes[byte] ? static_cast<wchar_t>(byte) : FromCp1252(byte);
    }
    return text;
}

std::optional<uint8_t> Cp1252Byte(uint32_t codePoint) noexcept {
    if (codePoint >= 0xA0 && codePoint <= 0xFF) return static_cast<uint8_t>(codePoint);
    const auto it = std::find(kCp1252High.begin(), kCp1252High.end(), codePoint);
    if (it == kCp1252High.end()) return std::nullopt;
    return static_cast<uint8_t>(0x80 + (it - kCp1252High.begin()));
}

EncodedText EncodeLegacy(const std::wstring& text, CodeTable table) {
    const auto letterCodes = CodeTableConverter::LetterCodes(table);
    EncodedText result;
    result.bytes.reserve(text.size());
    for (size_t i = 0; i < text.size();) {
        const uint32_t codePoint = NextCodePoint(text, i);
        if (codePoint < 0x80) {
            result.bytes += static_cast<char>(codePoint);
            continue;
        }
        if (codePoint <= 0xFFFF) {
            const auto ch = static_cast<wchar_t>(codePoint);
            if (CodeTableConverter::HasCode(ch, table)) {
                const EncodedChar code = CodeTableConverter::ConvertChar(ch, table);
                for (uint8_t unit = 0; unit < code.count; ++unit) {
                    result.bytes += static_cast<char>(code.units[unit]);
                }
                continue;
            }
        }
        const auto byte = Cp1252Byte(codePoint);
        if (byte && !letterCodes[*byte]) {
            result.bytes += static_cast<char>(*byte);
        } else {
            result.bytes += '?';
            ++result.lostCount;
        }
    }
    return result;
}

bool HasBom(std::string_view bytes) noexcept {
    return bytes.starts_with(kUtf8Bom) || bytes.starts_with(kUtf16LeBom) ||
           bytes.starts_with(kUtf16BeBom);
}

}  // namespace

wchar_t FromCp1252(uint8_t byte) noexcept {
    const bool high = byte >= 0x80 && byte <= 0x9F;
    return static_cast<wchar_t>(high ? kCp1252High[byte - 0x80] : byte);
}

bool IsPlainText(std::string_view bytes) noexcept {
    return HasBom(bytes) || bytes.find('\0') == std::string_view::npos;
}

std::string ToUtf8(std::string_view bytes) {
    if (bytes.starts_with(kUtf8Bom)) return std::string(bytes.substr(kUtf8Bom.size()));
    if (bytes.starts_with(kUtf16LeBom)) {
        return EncodeUtf8(DecodeUtf16(bytes.substr(kUtf16LeBom.size()), false));
    }
    if (bytes.starts_with(kUtf16BeBom)) {
        return EncodeUtf8(DecodeUtf16(bytes.substr(kUtf16BeBom.size()), true));
    }
    return std::string(bytes);
}

DecodedText Decode(std::string_view bytes, CodeTable table) {
    const std::wstring encoded = HasBom(bytes) || CodeTableConverter::IsUnicodeText(table)
        ? DecodeUtf8(ToUtf8(bytes))
        : WidenLegacyBytes(bytes, table);
    return {CodeTableConverter::DecodeString(encoded, table), bytes.starts_with(kUtf8Bom)};
}

EncodedText Encode(const std::wstring& text, CodeTable table, bool utf8Bom) {
    if (!CodeTableConverter::IsUnicodeText(table)) return EncodeLegacy(text, table);
    EncodedText result;
    if (utf8Bom) result.bytes = kUtf8Bom;
    result.bytes += EncodeUtf8(CodeTableConverter::EncodeString(text, table));
    return result;
}

}  // namespace NextKey::TextFileCodec
