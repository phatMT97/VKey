// VKey - HookEngine: words the user refuses to have corrected
// SPDX-License-Identifier: GPL-3.0-only
//
// Hook thread notices the word (RefusedWordWatcher) and queues it. The worker
// keeps it in memory, where it works at once, and adds the collected words to
// user_dictionary.txt in one write when the typing has paused. Exit and the end
// of the Windows session write what is left. A power cut loses unsaved words;
// typing such a word again brings it back.

#include "HookEngine.h"
#include "helpers/AppHelpers.h"
#ifdef VKEY_USE_RUST_ENGINE
#include "core/engine/RustInputEngine.h"
#endif
#include "core/Debug.h"
#include "core/config/ConfigManager.h"
#include "core/config/LexiconTransaction.h"
#include "core/config/LexiconValidation.h"
#include "HookEngineInternal.h"

#include <algorithm>

namespace NextKey {

namespace {
constexpr std::uint64_t kSavePauseMs = 5000;    // no key for this long
constexpr std::uint64_t kSaveRetryMs = 60000;   // after a failed save
}  // namespace

void HookEngine::WatchCommitForRefusedWord(std::wstring_view shown, std::wstring_view text,
                                           CommitMode mode) {
    VKEY_ASSERT_HOOK_THREAD();
    if (mode == CommitMode::Verbatim) {  // context switch, not the user's choice
        refusedWords_.Reset();
        return;
    }
    const bool normal = mode == CommitMode::Normal;
    if (refusedWords_.OnCommit(shown, text, normal && engine_->LastCommitWasCorrected())) {
        QueueRefusedWord(true, refusedWords_.Learnt());
    }
    if (!refusedWords_.HasCandidate()) return;

    // Rare from here on: a corrected word was just typed again and kept.
    const auto cfg = config_.load(std::memory_order_acquire);
    const HWND foreground = GetForegroundWindow();
    if (!normal || !cfg || !cfg->learnRefusedWords ||
        IsFocusedControlPassword(foreground, GetFocusedChildHwnd(foreground))) {
        refusedWords_.Reset();
    }
}

void HookEngine::QueueRefusedWord(bool learn, const WordSlot& word) {
    if (refusedWordQueue_.Push(learn, word) && workerSignalFn_) workerSignalFn_();
}

void HookEngine::TakeQueuedRefusedWords(bool& changed) {
    refusedWordQueue_.Drain([&](const RefusedWordEvent& event) {
        const std::wstring word(event.word.View());
        const auto known = std::find(unsavedWords_.begin(), unsavedWords_.end(), word);
        if (event.learn && known == unsavedWords_.end()) {
            unsavedWords_.push_back(word);
            changed = true;
        } else if (!event.learn && known != unsavedWords_.end()) {
            unsavedWords_.erase(known);
            changed = true;
        }
    });
}

void HookEngine::DrainRefusedWordsOnWorker() {
#ifdef VKEY_USE_RUST_ENGINE
    bool changed = false;
    {
        std::lock_guard<std::mutex> lock(unsavedWordsMutex_);
        TakeQueuedRefusedWords(changed);
    }
    if (!changed) return;
    if (auto snapshot = BuildDictionaryWithUnsavedWords()) {
        pendingUserDictionary_.store(std::move(snapshot), std::memory_order_release);
        lifecycle_.Mailbox().Post(HookCommand::kConfigApply);
    }
#endif
}

#ifdef VKEY_USE_RUST_ENGINE
std::shared_ptr<const RustUserDictionarySnapshot> HookEngine::BuildDictionaryWithUnsavedWords() {
    std::vector<std::wstring> unsaved;
    {
        std::lock_guard<std::mutex> lock(unsavedWordsMutex_);
        unsaved = unsavedWords_;
    }
    std::vector<std::wstring> words;
    if (!LexiconReader::LoadUserDictionaryWordsLocked(ConfigManager::GetConfigPath(), words)) {
        return nullptr;
    }
    words = LexiconValidator::KeepWordsAddedElsewhere(std::move(words), {}, unsaved);
    std::vector<std::uint16_t> text;
    for (const auto& word : words) {
        text.insert(text.end(), word.begin(), word.end());
        text.push_back(L'\n');
    }
    return RustInputEngine::CreateUserDictionaryFromUtf16(text.data(), text.size());
}
#endif

bool HookEngine::SaveRefusedWordsAfterPause() {
    const std::uint64_t now = GetTickCount64();
    const std::uint64_t lastKey = lastActivityTickMs_.load(std::memory_order_relaxed);
    if (now < lastKey + kSavePauseMs || now < nextRefusedWordSaveMs_) return false;
    return SaveRefusedWords();
}

bool HookEngine::SaveRefusedWords() {
    std::lock_guard<std::mutex> lock(unsavedWordsMutex_);
    bool changed = false;
    TakeQueuedRefusedWords(changed);
    if (unsavedWords_.empty()) return false;

    std::size_t added = 0;
    if (!LexiconWriter::AddUserDictionaryWords(
            ConfigManager::GetConfigPath(), unsavedWords_, &added)) {
        NEXTKEY_LOG(L"RefusedWords: save failed, %zu words stay in memory", unsavedWords_.size());
        nextRefusedWordSaveMs_ = GetTickCount64() + kSaveRetryMs;
        return false;
    }
    NEXTKEY_LOG(L"RefusedWords: saved %zu of %zu words", added, unsavedWords_.size());
    unsavedWords_.clear();
    return added != 0;
}

}  // namespace NextKey
