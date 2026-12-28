// VKey - Sciter Archive Resource Binding
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

struct SCN_LOAD_DATA;

namespace NextKey {

/// Bind embedded Sciter resources (packed with packfolder.exe)
/// Call this ONCE before creating any Sciter windows
/// Only effective in Release builds with SCITER_USE_PACKFOLDER defined
void BindSciterResources();

#ifndef SCITER_USE_PACKFOLDER
/// Debug builds read this://app/ from the folder "ui" next to the exe, so that a page can
/// be edited without building. Loading the page by its path would do on a drive, but on a
/// network share, \\wsl.localhost too, Sciter then finds none of its styles and scripts.
/// @return false if there is no such file
[[nodiscard]] bool LoadPageFile(const SCN_LOAD_DATA& request);
#endif

}  // namespace NextKey
