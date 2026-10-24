#include "shortcut_config.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>

namespace {

using plainroot::billiards::internal::ShortcutSettings;

struct ApplyHarness {
  bool succeed = true;
  bool called = false;
  ShortcutSettings candidate;
  ShortcutSettings applied;
};

bool apply_settings(void* user_data, const ShortcutSettings& candidate,
                    std::string* error) {
  auto* harness = static_cast<ApplyHarness*>(user_data);
  harness->called = true;
  harness->candidate = candidate;
  if (!harness->succeed) {
    *error = "simulated toolkit rejection";
    return false;
  }
  harness->applied = candidate;
  return true;
}

bool same_settings(const ShortcutSettings& lhs, const ShortcutSettings& rhs) {
  return lhs.help == rhs.help && lhs.about == rhs.about &&
         lhs.reload == rhs.reload && lhs.quit == rhs.quit;
}

bool fail(std::string_view message) {
  std::cerr << "FAIL: " << message << '\n';
  return false;
}

class TemporaryDirectory final {
 public:
  TemporaryDirectory() {
    const auto suffix = std::chrono::steady_clock::now()
                            .time_since_epoch()
                            .count();
    path_ = std::filesystem::temp_directory_path() /
            ("plainroot-billiards-shortcuts-" + std::to_string(suffix));
    std::filesystem::create_directories(path_);
  }

  ~TemporaryDirectory() {
    std::error_code ignored;
    std::filesystem::remove_all(path_, ignored);
  }

  const std::filesystem::path& path() const { return path_; }

 private:
  std::filesystem::path path_;
};

bool write_settings(const std::filesystem::path& path,
                    std::string_view help, std::string_view about,
                    std::string_view reload, std::string_view quit) {
  std::ofstream output(path);
  if (!output) return false;
  output << "return {\n"
         << "  help = \"" << help << "\",\n"
         << "  about = \"" << about << "\",\n"
         << "  reload = \"" << reload << "\",\n"
         << "  quit = \"" << quit << "\",\n"
         << "}\n";
  return output.good();
}

bool test_missing_config_uses_defaults(const TemporaryDirectory& directory) {
  const auto missing_path = directory.path() / "missing.lua";
  ShortcutSettings loaded;
  std::string error = "stale error";
  if (!plainroot::billiards::internal::load_shortcut_settings(
          missing_path, &loaded, &error))
    return fail("missing shortcut config falls back to defaults");

  const ShortcutSettings defaults;
  if (!same_settings(loaded, defaults) || !error.empty())
    return fail("missing shortcut config returns clean default settings");

  ShortcutSettings active;
  active.help = "F2";
  active.about = "Alt+A";
  active.reload = "Alt+R";
  active.quit = "Alt+Q";
  ApplyHarness harness;
  if (!plainroot::billiards::internal::reload_shortcut_settings(
          missing_path, &active, apply_settings, &harness, &error))
    return fail("missing shortcut config can be applied as defaults");
  if (!harness.called || !same_settings(harness.applied, defaults) ||
      !same_settings(active, defaults) || !error.empty())
    return fail("missing config reload replaces active settings with defaults");
  return true;
}

bool test_successful_reload(const std::filesystem::path& config_path,
                            const ShortcutSettings& configured) {
  ShortcutSettings active;
  ApplyHarness harness;
  std::string error;
  if (!plainroot::billiards::internal::reload_shortcut_settings(
          config_path, &active, apply_settings, &harness, &error))
    return fail("valid shortcut config is applied");
  if (!harness.called || !same_settings(harness.applied, configured) ||
      !same_settings(active, configured) || !error.empty())
    return fail("successful reload applies and commits the candidate");
  return true;
}

bool test_invalid_config_preserves_active(
    const std::filesystem::path& config_path,
    const ShortcutSettings& configured) {
  ShortcutSettings active = configured;
  const ShortcutSettings original = active;
  ApplyHarness harness;
  std::string error;
  if (plainroot::billiards::internal::reload_shortcut_settings(
          config_path, &active, apply_settings, &harness, &error))
    return fail("duplicate shortcut chords are rejected");
  if (harness.called)
    return fail("invalid config is rejected before toolkit apply");
  if (!same_settings(active, original))
    return fail("invalid config leaves active shortcuts unchanged");
  if (error.empty()) return fail("invalid config reports a diagnostic");
  return true;
}

bool test_apply_failure_preserves_active(
    const std::filesystem::path& config_path,
    const ShortcutSettings& configured) {
  ShortcutSettings active;
  active.help = "F2";
  active.about = "Alt+A";
  active.reload = "Alt+R";
  active.quit = "Alt+Q";
  const ShortcutSettings original = active;
  ApplyHarness harness;
  harness.succeed = false;
  std::string error;
  if (plainroot::billiards::internal::reload_shortcut_settings(
          config_path, &active, apply_settings, &harness, &error))
    return fail("toolkit apply rejection fails the reload");
  if (!harness.called)
    return fail("valid candidate reaches toolkit apply");
  if (!same_settings(harness.candidate, configured))
    return fail("toolkit apply receives the validated candidate");
  if (!same_settings(active, original))
    return fail("toolkit apply rejection leaves active shortcuts unchanged");
  if (error != "simulated toolkit rejection")
    return fail("toolkit apply error is preserved");
  return true;
}

}  // namespace

int main() {
  TemporaryDirectory directory;
  const auto valid_path = directory.path() / "valid.lua";
  const auto invalid_path = directory.path() / "duplicate.lua";
  if (!write_settings(valid_path, "Ctrl+H", "Alt+A", "Alt+R", "Alt+Q")) {
    fail("writes the valid shortcut config fixture");
    return 1;
  }
  if (!write_settings(invalid_path, "Ctrl+H", "Ctrl+H", "Alt+R", "Alt+Q")) {
    fail("writes the duplicate shortcut config fixture");
    return 1;
  }

  ShortcutSettings configured;
  configured.help = "Ctrl+H";
  configured.about = "Alt+A";
  configured.reload = "Alt+R";
  configured.quit = "Alt+Q";

  bool passed = true;
  passed = test_missing_config_uses_defaults(directory) && passed;
  passed = test_successful_reload(valid_path, configured) && passed;
  passed = test_invalid_config_preserves_active(invalid_path, configured) &&
           passed;
  passed = test_apply_failure_preserves_active(valid_path, configured) &&
           passed;
  if (!passed) return 1;
  std::cout << "Billiards shortcut config transaction tests passed\n";
  return 0;
}
