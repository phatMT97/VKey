// VKey - Icon Settings Dialog
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "SciterSubDialog.h"
#include "core/SystemConfig.h"

namespace NextKey {

/// Focused sub-dialog for the appearance settings that would otherwise crowd
/// the main System tab: tray style, TSF indicator, floating V/E icon, and the
/// UI accent colour.
class IconSettingsDialog final : public SciterSubDialog {
public:
    explicit IconSettingsDialog(HWND parent);

    bool handle_event(HELEMENT he, BEHAVIOR_EVENT_PARAMS& params) override;

private:
    void populate();
    void saveAndNotify(WPARAM iconChangeFlags = 0);
    enum class ColorTarget { IconV, IconE, Accent, Title };
    void openColorPicker(ColorTarget target);
    void setUiColor(ColorTarget target, uint32_t color);
    [[nodiscard]] bool isDark() const;
    void updateColorSwatches();
    void setToggleState(const char* id, bool checked);
    void setDropdownValue(const char* id, int value);
    void setCustomColorsVisible(bool visible);

    SystemConfig systemConfig_;
    uint32_t accentColor_ = 0;
    uint32_t titleColor_ = 0;
    bool customColorsVisible_ = false;
};

}  // namespace NextKey
