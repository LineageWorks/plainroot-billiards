#include "league_ui.hpp"
#include "store.hpp"

#include <plainroot/core/log.hpp>
#include <plainroot/i18n/i18n.h>
#include <plainroot/toolkit/toolkit.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>

namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

class LoggingLifetime final {
 public:
  ~LoggingLifetime() { plainroot::core::logging::shutdown(); }
};

struct WindowBinding {
  plainroot_toolkit_window* window = nullptr;
};

int close_window(void* data, plainroot_toolkit_window*) {
  auto* binding = static_cast<WindowBinding*>(data);
  return binding->window != nullptr ? 1 : 0;
}

void log(plainroot_log_level_v1 level, std::string_view component,
         std::string_view message) {
  (void)plainroot::core::logging::write(level, component, message);
}

std::string default_font_path() {
  constexpr std::array candidates{
      "/usr/share/fonts/TTF/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
      "/usr/share/fonts/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
      "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
  };
  for (const char* path : candidates)
    if (std::filesystem::is_regular_file(path)) return path;
  return {};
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

void usage() {
  std::puts(_("Usage: plainroot-billiards [--font FONT_PATH] [--data-dir PATH]"));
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

  std::string font_path = default_font_path();
  auto data_directory = default_data_directory();
  if (data_directory.empty()) {
    std::fprintf(stderr, "%s\n",
                 _("No home directory is available for billiards data."));
    return 1;
  }
  for (int i = 1; i < argc; ++i) {
    const std::string_view argument(argv[i]);
    if (argument == "--help" || argument == "-h") {
      usage();
      return 0;
    }
    if ((argument == "--font" || argument == "--data-dir") && i + 1 < argc) {
      const std::filesystem::path value(argv[++i]);
      if (argument == "--font")
        font_path = value.string();
      else
        data_directory = value;
      continue;
    }
    usage();
    return 2;
  }
  if (font_path.empty()) {
    std::fprintf(stderr, "%s\n",
                 _("No supported system font found; pass --font FONT_PATH."));
    return 1;
  }

  std::error_code filesystem_error;
  std::filesystem::create_directories(data_directory, filesystem_error);
  if (filesystem_error) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "storage", filesystem_error.message());
    return 1;
  }
  plainroot::billiards::Store store;
  const auto database_path = data_directory / "league.sqlite3";
  std::string error;
  if (!store.open(database_path.string(), &error)) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "storage", error);
    return 1;
  }
  plainroot::billiards::TournamentStore tournament_store;
  const auto tournament_database_path = data_directory / "tournament.sqlite3";
  if (!tournament_store.open(tournament_database_path.string(), &error)) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "storage", error);
    return 1;
  }

  plainroot::billiards::LeagueUi ui;
  if (!ui.initialize(font_path, plainroot_i18n_language_tag_v1(), &store,
                     &tournament_store, &error)) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "startup", error);
    return 1;
  }

  plainroot_toolkit_application_options_v1 app_options{};
  app_options.struct_size = sizeof(app_options);
  auto* application = plainroot_toolkit_application_create_v1(
      &app_options, message.data(), message.size());
  if (application == nullptr) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "application", message.data());
    return 1;
  }

  plainroot_toolkit_window_options_v1 window_options{};
  window_options.struct_size = sizeof(window_options);
  window_options.title = _("Billiards Manager");
  window_options.app_id = "org.plainroot.Billiards";
  window_options.initial_width = 980;
  window_options.initial_height = 900;
  window_options.minimum_width = 680;
  window_options.minimum_height = 600;
  window_options.maximum_width = 1440;
  window_options.maximum_height = 1400;
  window_options.content_max_width = 1120;
  window_options.ui_context = ui.context();
  window_options.clear_color[0] = 0.055F;
  window_options.clear_color[1] = 0.065F;
  window_options.clear_color[2] = 0.085F;
  window_options.clear_color[3] = 1.0F;

  WindowBinding binding;
  plainroot_toolkit_window* window = nullptr;
  if (plainroot_toolkit_window_create_v1(
          application, &window_options, close_window, &binding, &window,
          message.data(), message.size()) != PLAINROOT_TOOLKIT_RESULT_OK) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "window", message.data());
    plainroot_toolkit_application_destroy(application);
    return 1;
  }
  binding.window = window;

  log(PLAINROOT_LOG_LEVEL_INFO, "startup",
      "starting Billiards Manager");
  const auto result = plainroot_toolkit_application_run_v1(
      application, message.data(), message.size());
  if (result != PLAINROOT_TOOLKIT_RESULT_OK)
    log(PLAINROOT_LOG_LEVEL_ERROR, "application", message.data());
  else
    log(PLAINROOT_LOG_LEVEL_INFO, "application", "window closed");

  (void)plainroot_toolkit_window_destroy(window);
  plainroot_toolkit_application_destroy(application);
  return result == PLAINROOT_TOOLKIT_RESULT_OK ? 0 : 1;
}
