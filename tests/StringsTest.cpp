// VKey - Localized string table checks.
// SPDX-License-Identifier: GPL-3.0-only

#include <cstdint>
#include <string_view>

#include <gtest/gtest.h>

#include "core/Strings.h"

namespace NextKey {
namespace {

#ifndef VKEY_USE_RUST_ENGINE
TEST(StringsTest, BuildWithoutRustEngineCarriesNoTextAboutIt) {
    for (uint16_t i = 0; i < static_cast<uint16_t>(StringId::_COUNT); ++i) {
        for (const Language language : {Language::Vietnamese, Language::English}) {
            const std::wstring_view text = S(static_cast<StringId>(i), language);
            for (const std::wstring_view word : {L"vkey_engine", L"VKey Engine", L"Rust"}) {
                EXPECT_EQ(text.find(word), std::wstring_view::npos)
                    << "StringId " << i << ", language " << static_cast<int>(language);
            }
        }
    }
}
#endif

}  // namespace
}  // namespace NextKey
