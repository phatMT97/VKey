// VKey - Lexicon & Spell Check Exclusions Dialog Implementation
// SPDX-License-Identifier: GPL-3.0-only

#include "SpellExclusionsDialog.h"
#include "helpers/AppHelpers.h"
#include "helpers/ImportModePrompt.h"
#include "helpers/TextFileIO.h"
#include "core/TextFileCodec.h"
#include "core/config/ConfigManager.h"
#include "core/config/LexiconTransaction.h"
#include "core/config/LexiconValidation.h"
#include "core/config/SpellExclusionCanonicalizer.h"
#include "core/Strings.h"
#include "core/WinStrings.h"
#include "sciter-x-dom.hpp"
#include "DialogUtils.h"
#include <algorithm>
#include <filesystem>
#include <fstream>

using namespace sciter::dom;

namespace NextKey {

SpellExclusionsDialog::SpellExclusionsDialog(HWND parent)
    : SciterSubDialog({
        L"this://app/spellexclusions/spellexclusions.html",
        L"VKey - Spell Exclusions",
        kBaseWidth, kBaseHeight, parent, false, 36, 40, true
    }) {
    loadData();
    populateUI();
}

LRESULT SpellExclusionsDialog::onCustomMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN && wParam == VK_ESCAPE) {
        PostMessage(hwnd, WM_CLOSE, 0, 0);
        return 0;
    }
    if (msg == WM_ACTIVATE && LOWORD(wParam) != WA_INACTIVE) showWordsLearntMeanwhile();
    return -1;
}

bool SpellExclusionsDialog::loadData() {
    dataLoaded_ = false;
    const auto configPath = ConfigManager::GetConfigPath();
    LexiconSyncLock lock;
    if (!lock.IsLocked() || !LexiconRecovery::RecoverIfNeeded(configPath)) return false;

    std::error_code ec;
    const bool configExists = std::filesystem::exists(configPath, ec);
    if (ec) return false;
    auto loadedConfig = ConfigManager::LoadFromFile(configPath);
    if (configExists && !loadedConfig) return false;

    std::vector<std::wstring> loadedWords;
    // Windows named mutexes are recursive for the owning thread; both reads
    // remain under the same outer lock while the reader acquires its own lock.
    if (!LexiconReader::LoadUserDictionaryWordsLocked(configPath, loadedWords)) return false;

    const TypingConfig config = loadedConfig.value_or(TypingConfig{});
    spellSuggestEnabled_ = config.spellSuggestEnabled;
    spellExclusions_ = config.spellExclusions;
    learnRefusedWords_ = config.learnRefusedWords;
    userDictWords_ = std::move(loadedWords);
    savedDictWords_ = userDictWords_;
    dataLoaded_ = true;
    modified_ = false;
    return true;
}

void SpellExclusionsDialog::showWordsLearntMeanwhile() {
    if (!dataLoaded_) return;
    std::vector<std::wstring> onDisk;
    if (!LexiconReader::LoadUserDictionaryWordsLocked(ConfigManager::GetConfigPath(), onDisk) ||
        onDisk == savedDictWords_) {
        return;
    }
    userDictWords_ = std::move(onDisk);
    savedDictWords_ = userDictWords_;
    populateList(0);
}

void SpellExclusionsDialog::populateUI() {
    sciter::value userWordsArr = sciter::value::make_array();
    for (const auto& w : userDictWords_) {
        userWordsArr.append(sciter::value(w.c_str()));
    }

    sciter::value exclArr = sciter::value::make_array();
    for (const auto& e : spellExclusions_) {
        exclArr.append(sciter::value(e.c_str()));
    }

    call_function("setInitialData", sciter::value(spellSuggestEnabled_), userWordsArr, exclArr,
                  sciter::value(learnRefusedWords_));
    if (!dataLoaded_) {
        call_function("showFieldError", sciter::value(S(StringId::LEXICON_LOAD_FAILED)));
    }
}

void SpellExclusionsDialog::populateList(int listIndex) {
    sciter::value arr = sciter::value::make_array();
    if (listIndex == 0) {
        for (const auto& w : userDictWords_) {
            arr.append(sciter::value(w.c_str()));
        }
    } else {
        for (const auto& e : spellExclusions_) {
            arr.append(sciter::value(e.c_str()));
        }
    }
    call_function("renderList", sciter::value(listIndex), arr);
}

bool SpellExclusionsDialog::handle_event(HELEMENT he, BEHAVIOR_EVENT_PARAMS& params) {
    if (params.cmd == BUTTON_CLICK) {
        element el(params.heTarget);
        std::wstring id = el.get_attribute("id");

        if (id == L"btn-close" || id == L"btn-cancel") {
            PostMessage(get_hwnd(), WM_CLOSE, 0, 0);
            return true;
        }
    }

    if (params.cmd == VALUE_CHANGED) {
        element el(params.heTarget);
        std::wstring id = el.get_attribute("id");

        if (id == L"val-action") {
            sciter::value val = el.get_value();
            std::wstring action = val.is_string() ? val.get<std::wstring>() : L"";
            if (!action.empty()) {
                element root = get_root();

                element targetEl = root.find_first("#val-target-list");
                int targetList = 0;
                if (targetEl.is_valid()) {
                    sciter::value tv = targetEl.get_value();
                    if (tv.is_string()) {
                        targetList = _wtoi(tv.get<std::wstring>().c_str());
                    }
                }

                element indexEl = root.find_first("#val-entry-index");
                int entryIndex = -1;
                if (indexEl.is_valid()) {
                    sciter::value iv = indexEl.get_value();
                    if (iv.is_string()) {
                        entryIndex = _wtoi(iv.get<std::wstring>().c_str());
                    }
                }

                element nameInput = root.find_first("#val-entry-name");
                std::wstring entryName;
                if (nameInput.is_valid()) {
                    sciter::value nv = nameInput.get_value();
                    entryName = nv.is_string() ? nv.get<std::wstring>() : L"";
                }

                if (action == L"add") {
                    addEntry(targetList, entryName);
                } else if (action == L"edit") {
                    editEntry(targetList, entryIndex, entryName);
                } else if (action == L"delete") {
                    deleteEntry(targetList, entryIndex);
                } else if (action == L"import") {
                    importEntries(targetList);
                } else if (action == L"export") {
                    exportEntries(targetList);
                } else if (action == L"reload") {
                    reloadData();
                } else if (action == L"save") {
                    (void)saveAndApply();
                } else if (action == L"toggle_suggest") {
                    element sugEl = root.find_first("#val-spell-suggest");
                    if (sugEl.is_valid()) {
                        sciter::value sv = sugEl.get_value();
                        if (sv.is_string()) {
                            spellSuggestEnabled_ = (sv.get<std::wstring>() == L"1");
                            (void)saveAndApply(false);
                        }
                    }
                } else if (action == L"toggle_learn") {
                    element learnEl = root.find_first("#val-learn-refused");
                    if (learnEl.is_valid()) {
                        sciter::value lv = learnEl.get_value();
                        if (lv.is_string()) {
                            learnRefusedWords_ = (lv.get<std::wstring>() == L"1");
                            (void)saveAndApply(false);
                        }
                    }
                } else if (action == L"close") {
                    PostMessage(get_hwnd(), WM_CLOSE, 0, 0);
                }

                el.set_value(sciter::value(L""));
            }
            return true;
        }
    }

    return sciter::window::handle_event(he, params);
}

void SpellExclusionsDialog::addEntry(int targetList, const std::wstring& text) {
    if (targetList == 0) {
        // User Dictionary
        std::wstring normalized;
        auto valRes = LexiconValidator::ValidateUserDictWord(text, userDictWords_.size() + 1, &normalized);
        if (!valRes.Succeeded()) {
            call_function("showFieldError", sciter::value(valRes.errorMessage.c_str()));
            return;
        }
        if (userDictWords_.size() >= kMaxUserDictEntries) {
            call_function("showFieldError", sciter::value(S(StringId::LEXICON_DICT_FULL)));
            return;
        }
        if (std::find(userDictWords_.begin(), userDictWords_.end(), normalized) != userDictWords_.end()) {
            call_function("showFieldError", sciter::value(S(StringId::LEXICON_DICT_DUPLICATE)));
            return;
        }
        userDictWords_.push_back(normalized);
        std::sort(userDictWords_.begin(), userDictWords_.end());
        (void)saveAndApply(false);
    } else {
        // Spell Exclusions
        std::wstring normalized;
        auto valRes = LexiconValidator::ValidateSpellExclusionWord(text, spellExclusions_.size() + 1, &normalized);
        if (!valRes.Succeeded()) {
            call_function("showFieldError", sciter::value(valRes.errorMessage.c_str()));
            return;
        }
        if (spellExclusions_.size() >= 8) {
            call_function("showFieldError", sciter::value(S(StringId::LEXICON_EXCL_FULL)));
            return;
        }
        if (std::find(spellExclusions_.begin(), spellExclusions_.end(), normalized) != spellExclusions_.end()) {
            call_function("showFieldError", sciter::value(S(StringId::LEXICON_EXCL_DUPLICATE)));
            return;
        }
        spellExclusions_.push_back(normalized);
        // Canonicalize to guarantee order and dedup
        auto canon = SpellExclusionCanonicalizer::Canonicalize(spellExclusions_);
        if (canon.Succeeded()) {
            spellExclusions_ = std::move(canon.entries);
        }
        (void)saveAndApply(false);
    }
}

void SpellExclusionsDialog::editEntry(int targetList, int index, const std::wstring& text) {
    if (targetList == 0) {
        if (index < 0 || index >= static_cast<int>(userDictWords_.size())) return;
        std::wstring normalized;
        auto valRes = LexiconValidator::ValidateUserDictWord(text, index + 1, &normalized);
        if (!valRes.Succeeded()) {
            call_function("showFieldError", sciter::value(valRes.errorMessage.c_str()));
            return;
        }
        userDictWords_[index] = normalized;
        std::sort(userDictWords_.begin(), userDictWords_.end());
        userDictWords_.erase(std::unique(userDictWords_.begin(), userDictWords_.end()), userDictWords_.end());
        (void)saveAndApply(false);
    } else {
        if (index < 0 || index >= static_cast<int>(spellExclusions_.size())) return;
        std::wstring normalized;
        auto valRes = LexiconValidator::ValidateSpellExclusionWord(text, index + 1, &normalized);
        if (!valRes.Succeeded()) {
            call_function("showFieldError", sciter::value(valRes.errorMessage.c_str()));
            return;
        }
        spellExclusions_[index] = normalized;
        auto canon = SpellExclusionCanonicalizer::Canonicalize(spellExclusions_);
        if (canon.Succeeded()) {
            spellExclusions_ = std::move(canon.entries);
        }
        (void)saveAndApply(false);
    }
}

void SpellExclusionsDialog::deleteEntry(int targetList, int index) {
    if (targetList == 0) {
        if (index >= 0 && index < static_cast<int>(userDictWords_.size())) {
            userDictWords_.erase(userDictWords_.begin() + index);
            (void)saveAndApply(false);
        }
    } else {
        if (index >= 0 && index < static_cast<int>(spellExclusions_.size())) {
            spellExclusions_.erase(spellExclusions_.begin() + index);
            (void)saveAndApply(false);
        }
    }
}

void SpellExclusionsDialog::importEntries(int targetList) {
    std::wstring path = ShowOpenFileDialogW(
        get_hwnd(),
        L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0",
        L"txt"
    );
    if (path.empty()) return;

    const auto bytes = ReadFileBytes(path);
    if (!bytes) {
        MessageBoxW(get_hwnd(), S(StringId::LEXICON_FILE_OPEN_FAILED), S(StringId::LEXICON_FILE_OPEN_TITLE), MB_OK | MB_ICONERROR);
        return;
    }
    const std::string content = TextFileCodec::ToUtf8(*bytes);

    const ImportMode mode = AskImportMode(get_hwnd());
    if (mode == ImportMode::Cancel) return;
    const bool append = (mode == ImportMode::Append);

    if (targetList == 0) {
        auto res = LexiconValidator::ParseAndValidateUserDictText(content, append ? &userDictWords_ : nullptr, append);
        if (!res.validation.Succeeded()) {
            MessageBoxW(get_hwnd(), res.validation.errorMessage.c_str(), S(StringId::LEXICON_INVALID_DATA_TITLE), MB_OK | MB_ICONERROR);
            return;
        }
        if (res.addedCount + res.duplicateCount == 0) {
            ShowNothingImported(get_hwnd());
            return;
        }
        userDictWords_ = std::move(res.entries);
        (void)saveAndApply(false);
        call_function("showSuccessToast", sciter::value(S(StringId::LEXICON_DICT_IMPORTED)));
    } else {
        auto res = LexiconValidator::ParseAndValidateSpellExclusionsText(content, append ? &spellExclusions_ : nullptr, append);
        if (!res.validation.Succeeded()) {
            MessageBoxW(get_hwnd(), res.validation.errorMessage.c_str(), S(StringId::LEXICON_INVALID_DATA_TITLE), MB_OK | MB_ICONERROR);
            return;
        }
        if (res.addedCount + res.duplicateCount == 0) {
            ShowNothingImported(get_hwnd());
            return;
        }
        spellExclusions_ = std::move(res.entries);
        (void)saveAndApply(false);
        call_function("showSuccessToast", sciter::value(S(StringId::LEXICON_EXCL_IMPORTED)));
    }
}

void SpellExclusionsDialog::exportEntries(int targetList) {
    std::wstring defaultName = (targetList == 0) ? L"user_dictionary" : L"spell_exclusions";
    std::wstring path = ShowSaveFileDialogW(
        get_hwnd(),
        L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0",
        L"txt",
        defaultName.c_str()
    );
    if (path.empty()) return;

    std::string content;
    if (targetList == 0) {
        content = LexiconValidator::FormatUserDictText(userDictWords_);
    } else {
        content = LexiconValidator::FormatSpellExclusionsText(spellExclusions_);
    }

    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        MessageBoxW(get_hwnd(), S(StringId::LEXICON_EXPORT_FAILED), S(StringId::ERROR_TITLE), MB_OK | MB_ICONERROR);
        return;
    }
    file.write(content.data(), content.size());
    file.close();

    MessageBoxW(get_hwnd(), S(StringId::LEXICON_EXPORT_DONE), S(StringId::LEXICON_DONE_TITLE), MB_OK | MB_ICONINFORMATION);
}

void SpellExclusionsDialog::reloadData() {
    if (modified_) {
        int choice = MessageBoxW(
            get_hwnd(),
            L"Các thay đổi chưa lưu sẽ bị hủy bỏ. Bạn có chắc chắn muốn nạp lại từ đĩa?",
            L"Nạp lại",
            MB_YESNO | MB_ICONQUESTION
        );
        if (choice != IDYES) return;
    }
    if (loadData()) {
        populateUI();
        call_function("showSuccessToast", sciter::value(L"Đã nạp lại dữ liệu từ đĩa."));
    } else {
        MessageBoxW(get_hwnd(), L"Không thể nạp từ điển và cấu hình.", L"Lỗi đọc dữ liệu", MB_OK | MB_ICONERROR);
    }
}

bool SpellExclusionsDialog::saveAndApply(bool showToast) {
    if (!dataLoaded_) {
        MessageBoxW(get_hwnd(), S(StringId::LEXICON_NOT_LOADED), S(StringId::LEXICON_READ_ERROR_TITLE), MB_OK | MB_ICONERROR);
        return false;
    }
    auto configPath = ConfigManager::GetConfigPath();

    auto canon = SpellExclusionCanonicalizer::Canonicalize(spellExclusions_);
    if (!canon.Succeeded()) {
        std::wstring err = S(StringId::LEXICON_EXCL_INVALID) + canon.error.message;
        MessageBoxW(get_hwnd(), err.c_str(), S(StringId::ERROR_TITLE), MB_OK | MB_ICONERROR);
        return false;
    }
    spellExclusions_ = std::move(canon.entries);

    bool ok = false;
    {
        // Held across read and write so no word can be learnt in between; let go
        // before ApplyCommittedLexicon, which makes the main process take it.
        LexiconSyncLock lock;
        std::vector<std::wstring> onDisk;
        if (lock.IsLocked() &&
            LexiconReader::LoadUserDictionaryWordsLocked(configPath, onDisk)) {
            auto words = LexiconValidator::KeepWordsAddedElsewhere(
                userDictWords_, savedDictWords_, onDisk);
            std::sort(words.begin(), words.end());
            ok = LexiconWriter::CommitLexiconUpdate(
                configPath, spellSuggestEnabled_, spellExclusions_, words, learnRefusedWords_);
            if (ok) {
                userDictWords_ = std::move(words);
                savedDictWords_ = userDictWords_;
            }
        }
    }
    if (!ok) {
        MessageBoxW(get_hwnd(), S(StringId::LEXICON_SAVE_FAILED), S(StringId::LEXICON_SAVE_FAILED_TITLE), MB_OK | MB_ICONERROR);
        return false;
    }

    modified_ = false;

    if (!ApplyCommittedLexicon()) {
        MessageBoxW(
            get_hwnd(),
            S(StringId::LEXICON_NOT_APPLIED),
            S(StringId::LEXICON_NOT_APPLIED_TITLE),
            MB_OK | MB_ICONWARNING);
        return false;
    }

    populateList(0);
    populateList(1);
    if (showToast) {
        call_function("showSuccessToast", sciter::value(L"Đã lưu & áp dụng thành công!"));
    }
    return true;
}

}  // namespace NextKey
