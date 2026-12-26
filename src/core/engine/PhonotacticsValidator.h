// VKey - PhonotacticsValidator (Vietnamese Syllable Structure Validation)
// Copyright (c) 2024-2026 PhatMT. All rights reserved.
// SPDX-License-Identifier: GPL-3.0-only
//
// Validates that a character buffer forms a valid Vietnamese syllable:
//   [C₁] + V + [C₂]
// where C₁ is initial consonant, V is vowel nucleus, C₂ is final consonant.

#pragma once

#include <cstddef>
#include <cstdint>

namespace NextKey {

struct CharState;

namespace Phonology {

/// Tri-state result of structural syllable validation.
enum class SyllableState : uint8_t {
    Valid,        // Complete valid syllable
    ValidPrefix,  // Could become valid with more characters
    Invalid       // Cannot form a valid Vietnamese syllable
};

/// Validate a sequence of CharState objects as a Vietnamese syllable.
/// @param allowZwjf When true, accept z/j/w/f as valid initial consonants
///                  (z/j≡gi, w≡qu, f≡ph)
[[nodiscard]] SyllableState ValidateSyllableState(const CharState* states, size_t count,
                                                  bool allowZwjf = false) noexcept;

}  // namespace Phonology
}  // namespace NextKey
