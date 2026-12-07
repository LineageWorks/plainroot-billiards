#include "shortcut_config.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/toolkit/shortcut_config.h>

#include <utility>

namespace plainroot::billiards::internal {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

constexpr plainroot_toolkit_shortcut_config_default_v1 kDefaults[] = {
    {sizeof(plainroot_toolkit_shortcut_config_default_v1), "help", "F1"},
    {sizeof(plainroot_toolkit_shortcut_config_default_v1), "about", "Ctrl+Shift+A"},
    {sizeof(plainroot_toolkit_shortcut_config_default_v1), "reload", "Ctrl+Shift+R"},
    {sizeof(plainroot_toolkit_shortcut_config_default_v1), "quit", "Ctrl+Q"},
};

}  // namespace

bool load_shortcut_settings(const std::filesystem::path& config_path,
                            ShortcutSettings* settings, std::string* error) {
  if (settings == nullptr || error == nullptr) return false;

  std::array<char, 2048> diagnostic{};
  const auto path = config_path.string();
  const auto result = plainroot_toolkit_shortcut_config_reload_v1(
      path.c_str(), kDefaults, std::size(kDefaults),
      [](void* data, const plainroot_toolkit_shortcut_config_binding_v1* bindings,
         size_t, uint32_t) -> int {
        ShortcutSettings candidate{
            bindings[0].chord, bindings[1].chord, bindings[2].chord, bindings[3].chord};
        for (size_t i = 0; i < candidate.parsed.size(); ++i)
          candidate.parsed[i] = {bindings[i].key, bindings[i].modifiers};
        *static_cast<ShortcutSettings*>(data) = std::move(candidate);
        return 1;
      },
      settings, diagnostic.data(), diagnostic.size());

  switch (result) {
    case PLAINROOT_TOOLKIT_SHORTCUT_CONFIG_OK:
      error->clear();
      return true;
    case PLAINROOT_TOOLKIT_SHORTCUT_CONFIG_STAT_FAILED:
      *error = _("Unable to inspect shortcut configuration.");
      break;
    case PLAINROOT_TOOLKIT_SHORTCUT_CONFIG_NOT_REGULAR:
      *error = _("Shortcut configuration is not a regular file.");
      break;
    case PLAINROOT_TOOLKIT_SHORTCUT_CONFIG_LOAD_FAILED:
      *error = std::string(_("Unable to load shortcut configuration.")) +
               ": " + diagnostic.data();
      break;
    case PLAINROOT_TOOLKIT_SHORTCUT_CONFIG_SCHEMA_FAILED:
      *error = diagnostic.front() ? diagnostic.data()
                                  : _("Shortcut configuration validation failed.");
      break;
    case PLAINROOT_TOOLKIT_SHORTCUT_CONFIG_INVALID_CHORD:
      *error = _("Invalid shortcut chord.");
      break;
    case PLAINROOT_TOOLKIT_SHORTCUT_CONFIG_CONFLICT:
      *error = _("Shortcut chords must be unique within the application.");
      break;
    default:
      *error = _("Unable to apply keyboard shortcuts.");
      break;
  }
  return false;
}

bool reload_shortcut_settings(const std::filesystem::path& config_path,
                              ShortcutSettings* active_settings,
                              ShortcutSettingsApplyFn apply,
                              void* user_data, std::string* error) {
  if (active_settings == nullptr || apply == nullptr || error == nullptr)
    return false;

  ShortcutSettings candidate;
  if (!load_shortcut_settings(config_path, &candidate, error)) return false;
  if (!apply(user_data, candidate, error)) return false;
  *active_settings = std::move(candidate);
  error->clear();
  return true;
}

}  // namespace plainroot::billiards::internal
