// VKey - TypingConfig fields the Settings window must not write from its own copy
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core/config/TypingConfig.h"

namespace NextKey {

/// Settings keeps a copy of the whole config for as long as it is open and saves
/// all of it. These fields are edited elsewhere (Macro Table, Hotkeys, Spell
/// Exclusions, custom keymap, or by hand in the TOML), so the disk value wins.
/// Add a field here when another window starts editing it.
inline void TakeFieldsEditedElsewhere(TypingConfig& settings, const TypingConfig& disk) {
    settings.spellExclusions = disk.spellExclusions;
    settings.learnRefusedWords = disk.learnRefusedWords;
    settings.customKeyMap = disk.customKeyMap;
    settings.macroTriggerSpace = disk.macroTriggerSpace;
    settings.macroTriggerEnter = disk.macroTriggerEnter;
    settings.macroTriggerTab = disk.macroTriggerTab;
    settings.macroTriggerDir = disk.macroTriggerDir;
    settings.escRestoreRawEnabled = disk.escRestoreRawEnabled;
    settings.perfHistogramEnabled = disk.perfHistogramEnabled;
    settings.optimizeLevel = disk.optimizeLevel;
}

}  // namespace NextKey
