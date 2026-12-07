#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

namespace plainroot::billiards::internal {

struct ShortcutChord {
  uint32_t key;
  uint32_t modifiers;
};

struct ShortcutSettings {
  std::string help = "F1";
  std::string about = "Ctrl+Shift+A";
  std::string reload = "Ctrl+Shift+R";
  std::string quit = "Ctrl+Q";
  std::array<ShortcutChord, 4> parsed{};
};

using ShortcutSettingsApplyFn = bool (*)(
    void* user_data, const ShortcutSettings& settings, std::string* error);

bool load_shortcut_settings(const std::filesystem::path& config_path,
                            ShortcutSettings* settings, std::string* error);
bool reload_shortcut_settings(const std::filesystem::path& config_path,
                              ShortcutSettings* active_settings,
                              ShortcutSettingsApplyFn apply,
                              void* user_data, std::string* error);

}  // namespace plainroot::billiards::internal
