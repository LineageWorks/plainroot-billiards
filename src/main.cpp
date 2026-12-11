#include "application.hpp"
#include "build_config.hpp"
#include "store.hpp"

#include <plainroot/core/filesystem.hpp>
#include <plainroot/core/log.hpp>
#include <plainroot/i18n/i18n.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

class LoggingLifetime final {
 public:
  ~LoggingLifetime() { plainroot::core::logging::shutdown(); }
};

void log(plainroot_log_level_v1 level, std::string_view component,
         std::string_view message) {
  (void)plainroot::core::logging::write(level, component, message);
}

std::filesystem::path default_data_directory() {
  if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg != nullptr &&
      std::filesystem::path(xdg).is_absolute())
    return std::filesystem::path(xdg) / "plainroot" / "billiards";
  if (const char* home = std::getenv("HOME"); home != nullptr)
    return std::filesystem::path(home) / ".local" / "share" / "plainroot" /
           "billiards";
  return {};
}

std::filesystem::path ui_directory() {
  const std::filesystem::path installed(PLAINROOT_BILLIARDS_INSTALL_UI_DIR);
  std::error_code error;
  const auto executable = std::filesystem::read_symlink("/proc/self/exe", error);
  if (error) return installed;

  const auto directory = executable.parent_path();
  if (std::filesystem::equivalent(directory, PLAINROOT_BILLIARDS_BUILD_DIR,
                                  error))
    return PLAINROOT_BILLIARDS_SOURCE_UI_DIR;

  const auto relative =
      installed.lexically_relative(PLAINROOT_BILLIARDS_INSTALL_BIN_DIR);
  if (!relative.empty()) {
    const auto relocated = (directory / relative).lexically_normal();
    if (std::filesystem::is_regular_file(relocated / "application.lua", error) &&
        std::filesystem::is_regular_file(relocated / "application.css", error))
      return relocated;
  }
  return installed;
}

void usage() {
  std::puts(_("Usage: plainroot-billiards [--data-dir PATH] [--font FONT_PATH] "
              "[--shortcut-config PATH]"));
}

}  // namespace

int main(int argc, char** argv) {
  std::string logging_error;
  if (plainroot::core::logging::configure(
          {"plainroot-billiards", PLAINROOT_LOG_LEVEL_INFO}, &logging_error) !=
      PLAINROOT_LOG_RESULT_OK) {
    std::fprintf(stderr, "plainroot-billiards: %s\n", logging_error.c_str());
    return 1;
  }
  LoggingLifetime logging_lifetime;

  plainroot_i18n_options_v1 i18n_options{};
  i18n_options.struct_size = sizeof(i18n_options);
  i18n_options.fallback_language_tag = "en-US";
  std::array<char, 512> message{};
  if (plainroot_i18n_initialize_v1(&i18n_options, message.data(),
                                   message.size()) !=
          PLAINROOT_I18N_RESULT_OK ||
      plainroot_i18n_bind_domain_v1("plainroot-billiards", nullptr,
                                    message.data(), message.size()) !=
          PLAINROOT_I18N_RESULT_OK) {
    std::fprintf(stderr, "plainroot-billiards: %s\n", message.data());
    return 1;
  }

  std::string font_path;
  std::filesystem::path shortcut_config_path;
  auto data_directory = default_data_directory();
  if (data_directory.empty()) {
    std::fprintf(stderr, "%s\n",
                 _("No home directory is available for billiards data."));
    return 1;
  }
  for (int index = 1; index < argc; ++index) {
    const std::string_view argument(argv[index]);
    if (argument == "--help" || argument == "-h") {
      usage();
      return 0;
    }
    if ((argument == "--font" || argument == "--data-dir" ||
         argument == "--shortcut-config") &&
        index + 1 < argc) {
      const std::filesystem::path value(argv[++index]);
      if (argument == "--font")
        font_path = value.string();
      else if (argument == "--data-dir")
        data_directory = value;
      else
        shortcut_config_path = value;
      continue;
    }
    usage();
    return 2;
  }

  int32_t native_error = 0;
  const auto directory_result = plainroot::core::filesystem::create_directories(
      data_directory.string(), &native_error);
  if (directory_result != PLAINROOT_CORE_FS_OK) {
    const auto filesystem_error =
        std::error_code(native_error, std::generic_category());
    const auto error_message = native_error != 0
                                   ? filesystem_error.message()
                                   : "unable to create data directory";
    log(PLAINROOT_LOG_LEVEL_ERROR, "storage", error_message);
    return 1;
  }

  plainroot::billiards::Store league_store;
  const auto league_path = data_directory / "league.sqlite3";
  std::string error;
  if (!league_store.open(league_path.string(), &error)) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "storage", error);
    return 1;
  }
  plainroot::billiards::TournamentStore tournament_store;
  const auto tournament_path = data_directory / "tournament.sqlite3";
  if (!tournament_store.open(tournament_path.string(), &error)) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "storage", error);
    return 1;
  }

  plainroot::billiards::BilliardsApplication application(
      &league_store, &tournament_store, ui_directory(), std::move(font_path),
      plainroot_i18n_language_tag_v1(), std::move(shortcut_config_path));
  if (!application.initialize(&error)) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "startup", error);
    return 1;
  }
  log(PLAINROOT_LOG_LEVEL_INFO, "startup",
      "starting Billiards League Manager");
  const int result = application.run(&error);
  if (result != 0)
    log(PLAINROOT_LOG_LEVEL_ERROR, "application", error);
  else
    log(PLAINROOT_LOG_LEVEL_INFO, "application", "window closed");
  return result;
}
