#include "shortcut_config.hpp"

#include <plainroot/config/config.hpp>
#include <plainroot/core/filesystem.hpp>
#include <plainroot/i18n/i18n.h>
#include <plainroot/toolkit/toolkit.h>

#include <array>
#include <iterator>
#include <string_view>
#include <utility>

namespace plainroot::billiards::internal {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

struct ParsedChord {
  uint32_t key = 0;
  uint32_t modifiers = 0;
};

const plainroot_config_schema_node_v1& shortcut_schema() {
  static const plainroot_config_schema_node_v1 members[] = {
      {sizeof(plainroot_config_schema_node_v1), "help",
       PLAINROOT_CONFIG_VALUE_STRING,
       PLAINROOT_CONFIG_SCHEMA_HAS_MIN_COUNT |
           PLAINROOT_CONFIG_SCHEMA_HAS_MAX_COUNT,
       0.0, 0.0, 1, 64, nullptr, 0, nullptr},
      {sizeof(plainroot_config_schema_node_v1), "about",
       PLAINROOT_CONFIG_VALUE_STRING,
       PLAINROOT_CONFIG_SCHEMA_HAS_MIN_COUNT |
           PLAINROOT_CONFIG_SCHEMA_HAS_MAX_COUNT,
       0.0, 0.0, 1, 64, nullptr, 0, nullptr},
      {sizeof(plainroot_config_schema_node_v1), "reload",
       PLAINROOT_CONFIG_VALUE_STRING,
       PLAINROOT_CONFIG_SCHEMA_HAS_MIN_COUNT |
           PLAINROOT_CONFIG_SCHEMA_HAS_MAX_COUNT,
       0.0, 0.0, 1, 64, nullptr, 0, nullptr},
      {sizeof(plainroot_config_schema_node_v1), "quit",
       PLAINROOT_CONFIG_VALUE_STRING,
       PLAINROOT_CONFIG_SCHEMA_HAS_MIN_COUNT |
           PLAINROOT_CONFIG_SCHEMA_HAS_MAX_COUNT,
       0.0, 0.0, 1, 64, nullptr, 0, nullptr},
  };
  static const plainroot_config_schema_node_v1 root{
      sizeof(plainroot_config_schema_node_v1),
      nullptr,
      PLAINROOT_CONFIG_VALUE_OBJECT,
      PLAINROOT_CONFIG_SCHEMA_HAS_MAX_COUNT,
      0.0,
      0.0,
      0,
      4,
      members,
      std::size(members),
      nullptr};
  return root;
}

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

void append_diagnostics(const plainroot::config::Diagnostics& diagnostics,
                        std::string* error) {
  for (size_t index = 0; index < diagnostics.size(); ++index) {
    const auto [path, message] = diagnostics.at(index);
    if (!error->empty()) error->push_back('\n');
    error->append(path);
    error->append(": ");
    error->append(message);
  }
}

}  // namespace

bool load_shortcut_settings(const std::filesystem::path& config_path,
                            ShortcutSettings* settings, std::string* error) {
  if (settings == nullptr || error == nullptr) return false;
  *settings = ShortcutSettings{};
  error->clear();
  if (config_path.empty()) return true;

  plainroot::core::filesystem::Metadata metadata;
  const auto path = config_path.string();
  const auto stat_result =
      plainroot::core::filesystem::stat(path, metadata, true);
  if (stat_result == PLAINROOT_CORE_FS_NOT_FOUND) return true;
  if (stat_result != PLAINROOT_CORE_FS_OK) {
    *error = _("Unable to inspect shortcut configuration.");
    return false;
  }
  if (metadata.kind != PLAINROOT_CORE_FS_ENTRY_REGULAR_FILE) {
    *error = _("Shortcut configuration is not a regular file.");
    return false;
  }

  plainroot_config_load_options_v1 load_options{};
  load_options.struct_size = sizeof(load_options);
  load_options.max_memory_bytes = 2U * 1024U * 1024U;
  load_options.max_instructions = 100000;
  load_options.max_source_bytes = 64U * 1024U;
  load_options.max_include_depth = 4;
  plainroot::config::Document document;
  if (!plainroot::config::Document::load_lua(path, &document, error,
                                             &load_options)) {
    *error = std::string(_("Unable to load shortcut configuration.")) +
             ": " + *error;
    return false;
  }

  plainroot::config::Diagnostics diagnostics;
  if (!document.validate(shortcut_schema(), &diagnostics)) {
    append_diagnostics(diagnostics, error);
    if (error->empty())
      *error = _("Shortcut configuration validation failed.");
    return false;
  }

  const auto root = document.root();
  const auto read_override = [&](std::string_view key, std::string* output) {
    const auto value = root.get(key);
    if (value.valid()) output->assign(value.string());
  };
  read_override("help", &settings->help);
  read_override("about", &settings->about);
  read_override("reload", &settings->reload);
  read_override("quit", &settings->quit);

  const std::array<std::string_view, 4> chords = {
      settings->help, settings->about, settings->reload, settings->quit};
  std::array<ParsedChord, 4> parsed{};
  for (size_t index = 0; index < chords.size(); ++index) {
    if (!parse_chord(chords[index], &parsed[index], error)) return false;
    for (size_t previous = 0; previous < index; ++previous) {
      if (parsed[index].key == parsed[previous].key &&
          parsed[index].modifiers == parsed[previous].modifiers) {
        *error = _("Shortcut chords must be unique within the application.");
        return false;
      }
    }
  }
  return true;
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
