#include "application.hpp"

#include <plainroot/i18n/i18n.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

constexpr std::string_view kHelpAction = "help";
constexpr std::string_view kAboutAction = "about";
constexpr std::string_view kReloadAction = "reload-shortcuts";
constexpr std::string_view kQuitAction = "quit";

struct ParsedChord {
  uint32_t key = 0;
  uint32_t modifiers = 0;
};

bool parse_chord(std::string_view chord, ParsedChord* parsed,
                 std::string* error) {
  const std::string owned(chord);
  if (plainroot_toolkit_shortcut_parse_v1(owned.c_str(), &parsed->key,
                                          &parsed->modifiers) ==
      PLAINROOT_TOOLKIT_RESULT_OK)
    return true;
  if (error != nullptr) *error = _("Invalid shortcut chord.");
  return false;
}

std::string chord_label(std::string_view chord) {
  ParsedChord parsed;
  if (!parse_chord(chord, &parsed, nullptr)) return std::string(chord);
  std::array<char, 128> buffer{};
  size_t written = 0;
  if (plainroot_toolkit_shortcut_format_v1(
          parsed.key, parsed.modifiers, buffer.data(), buffer.size(),
          &written) != PLAINROOT_TOOLKIT_RESULT_OK)
    return std::string(chord);
  return std::string(buffer.data(), written);
}

std::filesystem::path default_shortcut_config_path() {
  if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg != nullptr &&
      std::filesystem::path(xdg).is_absolute())
    return std::filesystem::path(xdg) / "plainroot" / "billiards" /
           "shortcuts.lua";
  if (const char* home = std::getenv("HOME"); home != nullptr &&
      home[0] != '\0')
    return std::filesystem::path(home) / ".config" / "plainroot" /
           "billiards" / "shortcuts.lua";
  return {};
}

bool has_active_modal(plainroot_ui_context* context) {
  uint8_t active = 0;
  return context != nullptr &&
         plainroot_ui_context_has_modal_v1(context, &active) ==
             PLAINROOT_UI_RESULT_OK &&
         active != 0;
}

void report_shortcut_callback_failure() {
  std::fprintf(stderr, "plainroot-billiards: %s\n",
               _("Unable to complete the keyboard shortcut action."));
}

}  // namespace

bool BilliardsApplication::initialize_shortcuts(std::string* error) {
  if (shortcut_config_path_.empty())
    shortcut_config_path_ = default_shortcut_config_path();
  return reload_shortcuts(error);
}

bool BilliardsApplication::apply_shortcut_settings(
    const internal::ShortcutSettings& settings, std::string* error) {
  std::array<plainroot_toolkit_shortcut_v1, 4> bindings{};
  const std::array<std::string_view, 4> ids = {
      kHelpAction, kAboutAction, kReloadAction, kQuitAction};
  const std::array<std::string_view, 4> chords = {
      settings.help, settings.about, settings.reload, settings.quit};
  const std::array<const char*, 4> descriptions = {
      _("Show help"), _("Show About information"),
      _("Reload keyboard shortcuts"), _("Quit Billiards Manager")};
  const std::array<plainroot_toolkit_shortcut_fn, 4> callbacks = {
      help_shortcut_activated, about_shortcut_activated,
      reload_shortcuts_activated, quit_shortcut_activated};

  for (size_t index = 0; index < bindings.size(); ++index) {
    ParsedChord parsed;
    if (!parse_chord(chords[index], &parsed, error)) return false;
    auto& binding = bindings[index];
    binding.struct_size = sizeof(binding);
    binding.action_id = ids[index].data();
    binding.description = descriptions[index];
    binding.key = parsed.key;
    binding.modifiers = parsed.modifiers;
    binding.callback = callbacks[index];
    binding.user_data = this;
  }

  if (plainroot_toolkit_application_set_shortcuts_v1(
          application_, bindings.data(), bindings.size()) !=
      PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = _("Unable to apply keyboard shortcuts.");
    return false;
  }
  return true;
}

bool BilliardsApplication::reload_shortcuts(std::string* error) {
  return internal::reload_shortcut_settings(
      shortcut_config_path_, &active_shortcuts_,
      [](void* user_data, const internal::ShortcutSettings& candidate,
         std::string* apply_error) {
        return static_cast<BilliardsApplication*>(user_data)
            ->apply_shortcut_settings(candidate, apply_error);
      },
      this, error);
}

void BilliardsApplication::show_help_dialog(
    plainroot_toolkit_window* window) {
  if (window == nullptr || has_active_modal(context_)) return;

  const std::string message =
      std::string(_("Help")) + ": " + chord_label(active_shortcuts_.help) +
      "\n" + std::string(_("About")) + ": " +
      chord_label(active_shortcuts_.about) + "\n" +
      std::string(_("Reload shortcuts")) + ": " +
      chord_label(active_shortcuts_.reload) + "\n" +
      std::string(_("Quit Billiards Manager")) + ": " +
      chord_label(active_shortcuts_.quit) + "\n\n" +
      _("Edit shortcuts.lua, then press the reload shortcut to apply changes.");
  const char* title = _("Keyboard shortcuts");
  const char* close = _("Close");
  plainroot_toolkit_dialog_options_v1 options{};
  options.struct_size = sizeof(options);
  options.title_utf8 = title;
  options.title_length = static_cast<uint32_t>(std::string_view(title).size());
  options.message_utf8 = message.c_str();
  options.message_length = static_cast<uint32_t>(message.size());
  options.primary_action_utf8 = close;
  options.primary_action_length =
      static_cast<uint32_t>(std::string_view(close).size());
  options.text_direction =
      plainroot_i18n_get_layout_direction_for_tag_v1(language_tag_.c_str()) ==
              PLAINROOT_I18N_LAYOUT_DIRECTION_RTL
          ? PLAINROOT_UI_TEXT_RTL
          : PLAINROOT_UI_TEXT_LTR;
  options.dismiss_on_escape = 1;
  options.dismiss_on_backdrop = 1;
  if (plainroot_toolkit_window_show_alert_dialog_v1(window, &options) !=
      PLAINROOT_TOOLKIT_RESULT_OK)
    std::fprintf(stderr, "plainroot-billiards: %s\n",
                 _("Unable to show the Help dialog."));
}

void BilliardsApplication::help_shortcut_activated(
    void* user_data, plainroot_toolkit_application*,
    plainroot_toolkit_window* window, const char*) {
  auto* self = static_cast<BilliardsApplication*>(user_data);
  if (self == nullptr) return;
  try {
    self->show_help_dialog(window);
  } catch (...) {
    report_shortcut_callback_failure();
  }
}

void BilliardsApplication::about_shortcut_activated(
    void* user_data, plainroot_toolkit_application*,
    plainroot_toolkit_window*, const char*) {
  auto* self = static_cast<BilliardsApplication*>(user_data);
  if (self == nullptr) return;
  try {
    self->show_about_dialog();
  } catch (...) {
    report_shortcut_callback_failure();
  }
}

void BilliardsApplication::reload_shortcuts_activated(
    void* user_data, plainroot_toolkit_application*,
    plainroot_toolkit_window*, const char*) {
  auto* self = static_cast<BilliardsApplication*>(user_data);
  if (self == nullptr) return;
  std::string error;
  try {
    if (!self->reload_shortcuts(&error))
      std::fprintf(stderr, "plainroot-billiards: %s\n", error.c_str());
  } catch (...) {
    report_shortcut_callback_failure();
  }
}

void BilliardsApplication::quit_shortcut_activated(
    void* user_data, plainroot_toolkit_application* application,
    plainroot_toolkit_window*, const char*) {
  auto* self = static_cast<BilliardsApplication*>(user_data);
  if (self == nullptr || application != self->application_) return;
  plainroot_toolkit_application_quit(application);
}

}  // namespace plainroot::billiards
