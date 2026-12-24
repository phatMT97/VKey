// VKey - File conversion for the convert tool
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "app/helpers/TextFileIO.h"
#include "core/QuickConvertLogic.h"
#include "core/RtfConverter.h"
#include "core/Strings.h"
#include "core/TextFileCodec.h"

#include <windows.h>
#include <commdlg.h>

#include <cstddef>
#include <cwchar>
#include <string>
#include <utility>

namespace NextKey {

/// Asks for the file to convert, or, with `source` given, for the file to write it to.
/// Empty when cancelled.
[[nodiscard]] inline std::wstring PickConvertFile(HWND owner, const std::wstring* source = nullptr) {
    wchar_t path[MAX_PATH] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrFilter = L"Text Files (*.txt)\0*.txt\0"
                         L"Rich Text Format (*.rtf)\0*.rtf\0"
                         L"All Files (*.*)\0*.*\0";
    dialog.nFilterIndex = 1;
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (!source) {
        dialog.lpstrTitle = S(StringId::CONVERT_SOURCE_TITLE);
        dialog.Flags |= OFN_FILEMUSTEXIST;
        return GetOpenFileNameW(&dialog) ? path : L"";
    }

    // The result has the type of the source, so its name should say so too.
    const bool isRtf = source->size() >= 4 &&
        _wcsicmp(source->c_str() + source->size() - 4, L".rtf") == 0;
    if (isRtf) dialog.nFilterIndex = 2;
    dialog.lpstrDefExt = isRtf ? L"rtf" : L"txt";
    dialog.lpstrTitle = S(StringId::CONVERT_DEST_TITLE);
    dialog.Flags |= OFN_OVERWRITEPROMPT;
    return GetSaveFileNameW(&dialog) ? path : L"";
}

/// Converts `source` into `destination` and tells the user how it went.
inline void ConvertFile(HWND owner, const std::wstring& source,
                        const std::wstring& destination, const ConvertConfig& config) {
    const auto show = [owner](const std::wstring& message, UINT icon) {
        MessageBoxW(owner, message.c_str(), L"VKey", MB_OK | icon);
    };
    if (source.empty()) {
        return show(S(StringId::CONVERT_NO_SOURCE_FILE), MB_ICONWARNING);
    }

    const auto from = static_cast<CodeTable>(config.sourceEncoding);
    const auto to = static_cast<CodeTable>(config.destEncoding);
    const std::string input = ReadFileBytes(source).value_or("");
    const bool isRtf = RtfConverter::IsRtf(input);
    std::string output;
    size_t lostCount = 0;
    if (isRtf) {
        if (auto converted = RtfConverter::Convert(input, config)) {
            if (converted->wrongSource) {
                return show(S(StringId::CONVERT_RTF_WRONG_SOURCE), MB_ICONWARNING);
            }
            output = std::move(converted->bytes);
            lostCount = converted->lostCount;
        }
    } else if (!TextFileCodec::IsPlainText(input)) {
        return show(S(StringId::CONVERT_NOT_TEXT), MB_ICONWARNING);
    } else if (const auto decoded = TextFileCodec::Decode(input, from); !decoded.text.empty()) {
        auto encoded = TextFileCodec::Encode(
            ApplyTextOptions(decoded.text, config), to, decoded.utf8Bom);
        output = std::move(encoded.bytes);
        lostCount = encoded.lostCount;
    }
    if (output.empty()) {
        return show(S(StringId::CONVERT_READ_ERROR), MB_ICONERROR);
    }
    if (destination.empty()) {
        return show(S(StringId::CONVERT_NO_DEST_FILE), MB_ICONWARNING);
    }
    if (!WriteFileBytes(destination, output)) {
        return show(S(StringId::CONVERT_WRITE_ERROR), MB_ICONERROR);
    }

    // Lost characters and a font that no longer fits are reported even with the alert off.
    const auto isLegacyFont = [](CodeTable table) noexcept {
        return table == CodeTable::TCVN3 || table == CodeTable::VNIWindows;
    };
    const bool needsOtherFont = isRtf && from != to && (isLegacyFont(from) || isLegacyFont(to));
    std::wstring message;
    if (lostCount > 0) {
        wchar_t text[256];
        swprintf_s(text, S(StringId::CONVERT_CHARS_LOST), static_cast<unsigned>(lostCount));
        message = text;
    } else if (config.alertDone || needsOtherFont) {
        message = S(StringId::CONVERT_SUCCESS);
    }
    if (needsOtherFont) message += S(StringId::CONVERT_RTF_FONT_HINT);
    if (!message.empty()) show(message, lostCount > 0 ? MB_ICONWARNING : MB_ICONINFORMATION);
}

}  // namespace NextKey
