// VKey - Shared quick-convert decisions and transformations
// SPDX-License-Identifier: GPL-3.0-only

#include "QuickConvertLogic.h"

#include "core/engine/CodeTableConverter.h"

namespace NextKey {

std::wstring ApplyQuickConvertOption(const std::wstring& input,
                                     QuickConvertOption option,
                                     const ConvertConfig& config) {
    ConvertConfig single;
    single.sourceEncoding = config.sourceEncoding;
    single.destEncoding = option == QuickConvertOption::Encoding
        ? config.destEncoding : config.sourceEncoding;
    single.allCaps = option == QuickConvertOption::Upper;
    single.allLower = option == QuickConvertOption::Lower;
    single.capsFirst = option == QuickConvertOption::SentenceCase;
    single.capsEach = option == QuickConvertOption::TitleCase;
    single.removeMark = option == QuickConvertOption::RemoveDiacritics;
    return ApplyQuickConvertConfig(input, single);
}

std::wstring ApplyTextOptions(const std::wstring& text, const ConvertConfig& config) {
    const std::wstring result = config.removeMark
        ? CodeTableConverter::RemoveDiacritics(text) : text;
    if (config.allCaps) return CodeTableConverter::ToUpper(result);
    if (config.allLower) return CodeTableConverter::ToLower(result);
    if (config.capsFirst) return CodeTableConverter::ToSentenceCase(result);
    if (config.capsEach) return CodeTableConverter::ToTitleCase(result);
    return result;
}

std::wstring ApplyQuickConvertConfig(const std::wstring& input,
                                     const ConvertConfig& config) {
    // The options come between decoding and encoding: in a legacy table the same
    // code is another letter, so upper-casing it there gives a wrong one.
    const std::wstring text = CodeTableConverter::DecodeString(
        input, static_cast<CodeTable>(config.sourceEncoding));
    const std::wstring result = ApplyTextOptions(text, config);
    // Without a conversion, text that was not in the source table must not end up in it.
    if (config.sourceEncoding == config.destEncoding && text == input) return result;
    return CodeTableConverter::EncodeString(
        result, static_cast<CodeTable>(config.destEncoding));
}

std::vector<QuickConvertOption> GetEnabledQuickConvertOptions(
    const ConvertConfig& config) {
    std::vector<QuickConvertOption> options;
    if (config.sourceEncoding != config.destEncoding) {
        options.push_back(QuickConvertOption::Encoding);
    }
    if (config.allCaps) options.push_back(QuickConvertOption::Upper);
    if (config.allLower) options.push_back(QuickConvertOption::Lower);
    if (config.capsFirst) options.push_back(QuickConvertOption::SentenceCase);
    if (config.capsEach) options.push_back(QuickConvertOption::TitleCase);
    if (config.removeMark) options.push_back(QuickConvertOption::RemoveDiacritics);
    return options;
}

}  // namespace NextKey
