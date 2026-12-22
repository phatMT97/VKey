// VKey - Lexicon wire mapping lifecycle shared by the Modern and Classic mains
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core/Debug.h"
#include "core/config/ConfigManager.h"
#include "core/config/LexiconTransaction.h"
#include "core/ipc/LexiconWireManager.h"

#include <cstdint>
#include <string>
#include <vector>

namespace NextKey {

inline bool PublishCurrentLexiconToWire(Wire::LexiconWireManager& wireManager) {
    if (!wireManager.IsWritable()) return false;
    const std::wstring configPath = ConfigManager::GetConfigPath();
    LexiconSyncLock snapshotLock;
    if (!snapshotLock.IsLocked() || !LexiconRecovery::RecoverIfNeeded(configPath)) {
        NEXTKEY_LOG(L"PublishCurrentLexiconToWire: paired snapshot lock/recovery failed");
        return false;
    }
    auto diskConfig = ConfigManager::LoadFromFile(configPath);
    if (!diskConfig) return false;

    std::vector<std::wstring> dictWords;
    if (!LexiconReader::LoadUserDictionaryWordsLocked(configPath, dictWords)) {
        NEXTKEY_LOG(L"PublishCurrentLexiconToWire: dictionary read failed; retaining prior snapshot");
        return false;
    }

    uint64_t wireGen = ConfigManager::LoadWireGeneration(configPath);
    if (wireGen <= wireManager.GetWireGeneration()) {
        // Runs on every focus change, where a new generation costs a config.toml
        // rewrite and makes every TSF host reload the lexicon.
        if (wireManager.IsPublished(diskConfig->spellExclusions, dictWords,
                                    diskConfig->spellSuggestEnabled)) {
            return true;
        }
        wireGen = wireManager.GetWireGeneration() + 1;
        if (!ConfigManager::SaveWireGeneration(configPath, wireGen)) {
            NEXTKEY_LOG(L"PublishCurrentLexiconToWire: failed to persist generation");
            return false;
        }
    }
    wireManager.SetWireGeneration(wireGen);

    std::string err;
    if (!wireManager.Publish(diskConfig->spellExclusions, dictWords, wireGen, diskConfig->spellSuggestEnabled, &err)) {
        NEXTKEY_LOG(L"PublishCurrentLexiconToWire failed: %hs", err.c_str());
        return false;
    } else {
        NEXTKEY_LOG(L"PublishCurrentLexiconToWire: published gen=%llu dictWords=%zu exclusions=%zu",
                    static_cast<unsigned long long>(wireGen), dictWords.size(), diskConfig->spellExclusions.size());
    }
    return true;
}

inline void InitLexiconWireMapping(Wire::LexiconWireManager& wireManager) {
    if (wireManager.Create()) {
        LexiconWriter::SetWireManager(&wireManager);
        const std::wstring configPath = ConfigManager::GetConfigPath();
        LexiconSyncLock snapshotLock;
        if (!snapshotLock.IsLocked() || !LexiconRecovery::RecoverIfNeeded(configPath)) {
            NEXTKEY_LOG(L"InitLexiconWireMapping: paired snapshot lock/recovery failed");
            return;
        }
        uint64_t wireGen = ConfigManager::LoadWireGeneration(configPath);
        wireManager.SetWireGeneration(wireGen);

        std::vector<std::wstring> initialDict;
        if (!LexiconReader::LoadUserDictionaryWordsLocked(configPath, initialDict)) {
            NEXTKEY_LOG(L"InitLexiconWireMapping: dictionary read failed; wire remains unpublished");
            return;
        }
        std::string err;
        const auto diskConfig = ConfigManager::LoadFromFile(configPath);
        if (!diskConfig) {
            NEXTKEY_LOG(L"InitLexiconWireMapping: config read failed; wire remains unpublished");
            return;
        }
        if (!wireManager.Publish(diskConfig->spellExclusions, initialDict, wireGen, diskConfig->spellSuggestEnabled, &err)) {
            NEXTKEY_LOG(L"InitLexiconWireMapping: failed to publish initial wire snapshot: %hs", err.c_str());
        } else {
            NEXTKEY_LOG(L"InitLexiconWireMapping: published wire snapshot gen=%llu dictWords=%zu exclusions=%zu",
                        static_cast<unsigned long long>(wireGen), initialDict.size(), diskConfig->spellExclusions.size());
        }
    } else {
        NEXTKEY_LOG(L"InitLexiconWireMapping: failed to create wire manager");
    }
}

inline void ShutdownLexiconWireMapping(Wire::LexiconWireManager& wireManager) noexcept {
    LexiconWriter::SetWireManager(nullptr);
    wireManager.Close();
    NEXTKEY_LOG(L"LexiconWireMapping closed");
}

}  // namespace NextKey
