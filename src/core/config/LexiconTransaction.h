// VKey - Lexicon Transaction and Paired Sync
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace NextKey {

class RustUserDictionarySnapshot;
struct TypingConfig;

// Shared with ConfigManager's read-modify-write lock so lexicon transactions
// cannot race ordinary config.toml saves.
constexpr const wchar_t* kLexiconSyncMutexName = L"Local\\VKeyConfigLock";
constexpr uint32_t kLexiconMutexTimeoutMs = 5000; // 5,000 ms

enum class LexiconJournalState : uint8_t {
    Unknown = 0,
    Prepared = 1,
    FilesReplaced = 2,
    GenerationPublished = 3,
    Committed = 4,
    RollbackPending = 5,
};

struct LexiconJournalRecord {
    LexiconJournalState state = LexiconJournalState::Unknown;
    bool configExistedBefore = false;
    bool dictExistedBefore = false;
    bool notifySharedState = true;
    uint8_t oldGeneration = 0;
    uint8_t newGeneration = 0;
    std::string oldConfigHash;
    std::string newConfigHash;
    std::string oldDictHash;
    std::string newDictHash;
    std::string configBakPath;
    std::string dictBakPath;
    std::string configTmpPath;
    std::string dictTmpPath;

    [[nodiscard]] static std::string ComputeHash(std::string_view data);
    [[nodiscard]] std::string Serialize() const;
    static bool Deserialize(std::string_view text, LexiconJournalRecord& outRecord);
};

/// Cross-process synchronization lock shared with all config.toml writers.
class LexiconSyncLock {
public:
    explicit LexiconSyncLock(uint32_t timeoutMs = kLexiconMutexTimeoutMs);
    ~LexiconSyncLock();

    LexiconSyncLock(const LexiconSyncLock&) = delete;
    LexiconSyncLock& operator=(const LexiconSyncLock&) = delete;
    LexiconSyncLock(LexiconSyncLock&& other) noexcept;
    LexiconSyncLock& operator=(LexiconSyncLock&& other) noexcept;

    [[nodiscard]] bool IsLocked() const noexcept { return locked_; }
    [[nodiscard]] bool WasAbandoned() const noexcept { return abandoned_; }
    void Unlock() noexcept;

private:
    void* handle_ = nullptr;
    bool locked_ = false;
    bool abandoned_ = false;
};

/// Crash recovery runner implementing the 4-state Journal FSM.
class LexiconRecovery {
public:
    /// Check for an unfinished transaction journal beside configPath and recover.
    /// Caller MUST hold LexiconSyncLock before calling.
    static bool RecoverIfNeeded(const std::filesystem::path& configPath);

    /// Force clean up all journal, backup, and temp files.
    static void CleanStaleArtifacts(const std::filesystem::path& configPath);
};

/// Paired snapshot loaded atomically under lock.
struct PairedLexiconSnapshot {
    std::shared_ptr<const RustUserDictionarySnapshot> userDictionary;
    uint8_t generation = 0;
    bool configLoaded = false;
    bool userDictLoaded = false;
};

/// Reader that holds LexiconSyncLock across both config.toml and user_dictionary.txt.
class LexiconReader {
public:
    /// Load user_dictionary.txt under lock, returning valid snapshot or nullptr on error.
    /// Fails stale (returns false) if lock acquisition fails or times out.
    static bool LoadUserDictionaryLocked(
        const std::wstring& configPath,
        std::shared_ptr<const RustUserDictionarySnapshot>& outSnapshot);

    /// Load user_dictionary.txt words under lock into outWords.
    /// Missing file succeeds with empty list (FR1/N7).
    static bool LoadUserDictionaryWordsLocked(
        const std::wstring& configPath,
        std::vector<std::wstring>& outWords);
};

namespace Wire {
class LexiconWireManager;
}

/// Durable 4-state transaction writer for paired config.toml and user_dictionary.txt.
class LexiconWriter {
public:
    using GenerationPublisher = std::function<bool(uint8_t)>;
    using WirePublisher = std::function<bool(
        const std::vector<std::wstring>& /* spellExclusions */,
        const std::vector<std::wstring>& /* userDictionary */,
        uint64_t /* generation */,
        bool /* spellSuggestEnabled */,
        std::string* /* outError */)>;

    /// Hook to override generation publishing in tests. Set to nullptr to restore default.
    static void SetTestGenerationPublisher(GenerationPublisher publisher);

    /// Hook to override wire mapping publishing in tests. Set to nullptr to restore default.
    static void SetTestWirePublisher(WirePublisher publisher);

    /// Set process-wide wire manager (called by Core process on startup).
    static void SetWireManager(Wire::LexiconWireManager* manager) noexcept;
    [[nodiscard]] static Wire::LexiconWireManager* GetWireManager() noexcept;

    /// Publish generation to SharedState (using OpenReadWrite on Windows).
    /// Returns true if published and verified, false otherwise.
    [[nodiscard]] static bool PublishGeneration(uint8_t newGeneration);

    /// Publish lexicon snapshot to the shared memory wire mapping (Local\VKeyLexiconWireMapping).
    /// Uses LexiconWireManager to write through Seqlock with AppContainer accessibility.
    [[nodiscard]] static bool PublishWireMapping(
        const std::vector<std::wstring>& spellExclusions,
        const std::vector<std::wstring>& userDictionary,
        uint64_t generation,
        bool spellSuggestEnabled,
        std::string* outError = nullptr);

    /// Execute a paired transaction writing both config.toml and user_dictionary.txt.
    /// Prepares temp files, creates backups, writes durable journal (PREPARED),
    /// replaces files (FILES_REPLACED), bumps generation (GENERATION_PUBLISHED),
    /// and cleans up (COMMITTED).
    static bool CommitTransaction(
        const std::wstring& configPath,
        const std::string& newConfigToml,
        const std::string& newUserDictText,
        uint8_t oldGeneration,
        uint8_t newGeneration,
        bool notifySharedState = true);

    /// Convenience overload that automatically discovers oldGeneration and increments it.
    static bool CommitTransaction(
        const std::wstring& configPath,
        const std::string& newConfigToml,
        const std::string& newUserDictText,
        bool notifySharedState = true);

    /// Merge and persist only lexicon-owned fields while holding the shared
    /// config lock across read, format, journaling, and replacement. Generation
    /// publication is deliberately left to the main process after wire publish.
    static bool CommitLexiconUpdate(
        const std::wstring& configPath,
        bool spellSuggestEnabled,
        const std::vector<std::wstring>& spellExclusions,
        const std::vector<std::wstring>& userDictionary,
        std::optional<bool> learnRefusedWords = std::nullopt);

    /// Add words to user_dictionary.txt, leaving config.toml alone: one file, so
    /// one flushed write and a rename instead of a journaled transaction.
    /// Words that are known already, invalid, or over the entry limit are left
    /// out; when none remain, nothing is written.
    static bool AddUserDictionaryWords(
        const std::wstring& configPath,
        const std::vector<std::wstring>& words,
        size_t* outAdded = nullptr);
};

} // namespace NextKey
