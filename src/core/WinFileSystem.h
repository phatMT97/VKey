// VKey - Windows file handle, module path and folder access helpers
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#if defined(_WIN32)

// Deliberately does not define WIN32_LEAN_AND_MEAN — a shared header must not
// change what a later <windows.h> include in the same TU provides. Callers that
// want the lean subset define it before including this.
#include <windows.h>

#include <memory>
#include <string>
#include <vector>

namespace NextKey {

class UniqueFile final {
public:
    explicit UniqueFile(HANDLE value = INVALID_HANDLE_VALUE) noexcept : value_(value) {}
    ~UniqueFile() {
        if (value_ != INVALID_HANDLE_VALUE) {
            ::CloseHandle(value_);
        }
    }

    UniqueFile(const UniqueFile&) = delete;
    UniqueFile& operator=(const UniqueFile&) = delete;

    [[nodiscard]] HANDLE get() const noexcept { return value_; }
    [[nodiscard]] bool valid() const noexcept { return value_ != INVALID_HANDLE_VALUE; }

private:
    HANDLE value_;
};

/// Full path of `module` (nullptr = the running executable), or empty on
/// failure. Grows past MAX_PATH so a long install path stays resolvable.
[[nodiscard]] inline std::wstring ModulePath(HMODULE module) {
    std::vector<wchar_t> buffer(512);
    while (buffer.size() <= 32768) {
        const DWORD length = ::GetModuleFileNameW(module, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0) {
            return {};
        }
        if (static_cast<size_t>(length) < buffer.size()) {
            return std::wstring(buffer.data(), length);
        }
        buffer.resize(buffer.size() * 2);
    }
    return {};
}

/// Directory holding `module`, without a trailing separator; empty on failure.
[[nodiscard]] inline std::wstring ModuleDirectory(HMODULE module) {
    const std::wstring path = ModulePath(module);
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring{} : path.substr(0, slash);
}

/// Whether the permissions of `directory` let the holder of `token` (an
/// impersonation token) add files to it. True when they cannot be read, as on
/// some network shares: only an attempt can tell there.
[[nodiscard]] inline bool MayAddFiles(HANDLE token, const std::wstring& directory) {
    constexpr SECURITY_INFORMATION parts = OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION |
                                           DACL_SECURITY_INFORMATION | LABEL_SECURITY_INFORMATION;
    DWORD size = 0;
    (void)::GetFileSecurityW(directory.c_str(), parts, nullptr, 0, &size);
    std::vector<BYTE> descriptor(size);
    if (!::GetFileSecurityW(directory.c_str(), parts, descriptor.data(), size, &size)) {
        return true;
    }
    GENERIC_MAPPING mapping{FILE_GENERIC_READ, FILE_GENERIC_WRITE, FILE_GENERIC_EXECUTE, FILE_ALL_ACCESS};
    PRIVILEGE_SET privileges{};
    DWORD privilegesSize = sizeof(privileges);
    DWORD granted = 0;
    BOOL allowed = FALSE;
    return !::AccessCheck(descriptor.data(), token, FILE_ADD_FILE, &mapping, &privileges,
                          &privilegesSize, &granted, &allowed) || allowed;
}

/// Full: run as administrator. Limited: a normal program of an administrator.
/// Default: the account has no such pair, like a standard user or without UAC.
[[nodiscard]] inline TOKEN_ELEVATION_TYPE ElevationType() noexcept {
    TOKEN_ELEVATION_TYPE type = TokenElevationTypeDefault;
    DWORD size = 0;
    (void)::GetTokenInformation(::GetCurrentProcessToken(), TokenElevationType, &type, sizeof(type), &size);
    return type;
}

/// True when this process runs as administrator and the same account's other
/// programs may not add files to `directory`, e.g. under Program Files.
[[nodiscard]] inline bool OnlyAdminMayAddFiles(const std::wstring& directory) {
    TOKEN_LINKED_TOKEN linked{};
    DWORD size = 0;
    if (ElevationType() != TokenElevationTypeFull ||
        !::GetTokenInformation(::GetCurrentProcessToken(), TokenLinkedToken, &linked, sizeof(linked), &size)) {
        return false;
    }
    const std::unique_ptr<void, decltype(&::CloseHandle)> withoutAdmin(linked.LinkedToken, &::CloseHandle);
    return !MayAddFiles(withoutAdmin.get(), directory);
}

} // namespace NextKey

#endif
