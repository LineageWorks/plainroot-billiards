#pragma once

#include <filesystem>
#include <string>

namespace plainroot::billiards::internal {

struct ShortcutSettings {
  std::string help = "F1";
  std::string about = "Ctrl+Shift+A";
  std::string reload = "Ctrl+Shift+R";
  std::string quit = "Ctrl+Q";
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
