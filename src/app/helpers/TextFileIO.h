// VKey - Whole-file reads and writes for the convert tool and list imports
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <fstream>
#include <ios>
#include <optional>
#include <string>

namespace NextKey {

/// The raw bytes of a file, or nullopt when it cannot be read in full.
[[nodiscard]] inline std::optional<std::string> ReadFileBytes(const std::wstring& path) {
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    const std::streamoff size = file.tellg();
    if (size < 0) return std::nullopt;
    std::string bytes(static_cast<size_t>(size), '\0');
    file.seekg(0);
    if (!file.read(bytes.data(), static_cast<std::streamsize>(size))) return std::nullopt;
    return bytes;
}

/// Replaces the content of a file. False when it could not be written in full.
[[nodiscard]] inline bool WriteFileBytes(const std::wstring& path, const std::string& bytes) {
    std::ofstream file(path.c_str(), std::ios::binary | std::ios::trunc);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    file.close();  // a full disk only shows up when the buffer is flushed
    return file.good();
}

}  // namespace NextKey
