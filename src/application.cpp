#include "application.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/core/filesystem.hpp>
#include <plainroot/toolkit/toolkit.h>
#include <plainroot/ui/theme.h>
#include <plainroot/ui/style.h>

#include <array>
#include <string>
#include <string_view>

namespace plainroot::billiards {
namespace {

constexpr uint32_t kInitialWindowWidth = 1160;
constexpr uint32_t kInitialWindowHeight = 800;
constexpr uint32_t kMinimumWindowWidth = 320;
constexpr uint32_t kMinimumWindowHeight = 320;
constexpr uint32_t kMaximumWindowWidth = 1600;
constexpr uint32_t kMaximumWindowHeight = 1200;
constexpr float kContentMaximumWidth = 960.0F;
constexpr size_t kMaximumStylesheetBytes = 256 * 1024;

std::string_view translated(std::string_view message) {
  if (message.empty()) return {};
  const std::string source(message);
  const char* result =
      plainroot_i18n_gettext_v1("plainroot-billiards", source.c_str());
  return result == nullptr || result == source.c_str()
             ? message
             : std::string_view(result);
}

void assign_error(std::string* error, std::string_view message) {
  if (error != nullptr) error->assign(translated(message));
}

}  // namespace

BilliardsApplication::BilliardsApplication(
    Store* league_store, TournamentStore* tournament_store,
    std::filesystem::path ui_directory, std::string font_path,
    std::string language_tag,
    std::filesystem::path shortcut_config_path)
    : league_store_(league_store),
      tournament_store_(tournament_store),
      ui_directory_(std::move(ui_directory)),
      shortcut_config_path_(std::move(shortcut_config_path)),
      font_path_(std::move(font_path)),
      language_tag_(std::move(language_tag)) {}

BilliardsApplication::~BilliardsApplication() {
  plainroot_toolkit_tray_item_destroy_v1(tray_item_);
  if (context_ != nullptr) {
    uint8_t modal_open = 0;
    if (plainroot_ui_context_has_modal_v1(context_, &modal_open) ==
            PLAINROOT_UI_RESULT_OK &&
        modal_open != 0)
      (void)plainroot_ui_context_dismiss_modal_immediately_v1(context_);
  }
  if (window_ != nullptr) {
    (void)plainroot_toolkit_window_destroy(window_);
    window_ = nullptr;
  }
  for (auto*& view : views_) {
    if (view == nullptr) continue;
    std::array<char, 512> error{};
    (void)plainroot_toolkit_lua_view_destroy_v1(view, error.data(),
                                                error.size());
    view = nullptr;
  }
  if (manifest_ != nullptr) {
    plainroot_toolkit_lua_application_manifest_release_v1(manifest_);
    manifest_ = nullptr;
  }
  about_dialog_ = nullptr;
  if (navigation_host_ != nullptr) {
    plainroot_toolkit_navigation_host_destroy(navigation_host_);
    navigation_host_ = nullptr;
  }
  if (application_ != nullptr && state_store_ != nullptr)
    (void)plainroot_toolkit_application_detach_state_store_v1(
        application_, state_store_);
  if (state_store_ != nullptr) {
    (void)plainroot_state_store_close_v1(state_store_);
    plainroot_state_store_release_v1(state_store_);
    state_store_ = nullptr;
  }
  if (application_ != nullptr) {
    plainroot_toolkit_application_destroy(application_);
    application_ = nullptr;
  }
  if (context_ != nullptr) {
    plainroot_ui_context_destroy(context_);
    context_ = nullptr;
  }
}

bool BilliardsApplication::initialize(std::string* error) {
  if (league_store_ == nullptr || tournament_store_ == nullptr ||
      ui_directory_.empty()) {
    assign_error(error, "Unable to initialize the billiards application.");
    return false;
  }
  return create_ui_context(error) && create_application(error) &&
         create_state(error) && load_saved_data(error) && create_views(error) &&
         create_application_menu(error) && create_window(error) &&
         initialize_shortcuts(error) && (create_tray_item(), update_all_views(), true);
}

int BilliardsApplication::run(std::string* error) {
  if (application_ == nullptr) {
    assign_error(error, "The application is not initialized.");
    return 1;
  }
  std::array<char, 512> message{};
  const auto result = plainroot_toolkit_application_run_v1(
      application_, message.data(), message.size());
  if (result != PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      error->assign(message.data(), std::char_traits<char>::length(message.data()));
    return 1;
  }
  return 0;
}

bool BilliardsApplication::create_ui_context(std::string* error) {
  plainroot_ui_theme_v4 theme{};
  theme.struct_size = sizeof(theme);
  if (plainroot_ui_theme_default_v4(PLAINROOT_UI_THEME_LIGHT, &theme) !=
      PLAINROOT_UI_RESULT_OK) {
    assign_error(error, "Unable to load the default UI theme.");
    return false;
  }

  plainroot_ui_context_options_v1 options_v1{};
  options_v1.struct_size = sizeof(options_v1);
  options_v1.text_direction =
      plainroot_i18n_get_layout_direction_for_tag_v1(language_tag_.c_str()) ==
              PLAINROOT_I18N_LAYOUT_DIRECTION_RTL
          ? PLAINROOT_UI_TEXT_RTL
          : PLAINROOT_UI_TEXT_LTR;
  options_v1.language = language_tag_.c_str();
  plainroot_ui_context_options_v2 options_v2{};
  options_v2.struct_size = sizeof(options_v2);
  options_v2.base = options_v1;
  plainroot_ui_context_options_v3 options_v3{};
  options_v3.struct_size = sizeof(options_v3);
  options_v3.base = options_v2;
  options_v3.theme = &theme.base.base;
  plainroot_ui_context_options_v4 options_v4{};
  options_v4.struct_size = sizeof(options_v4);
  options_v4.base = options_v3;
  options_v4.theme = &theme.base;

  plainroot_toolkit_font_resolver_options_v1 font_options{};
  font_options.struct_size = sizeof(font_options);
  font_options.language = language_tag_.c_str();
  font_options.font_file_utf8 = font_path_.empty() ? nullptr : font_path_.c_str();
  auto* fonts = plainroot_toolkit_font_set_create_v1(&font_options);
  if (fonts == nullptr || plainroot_toolkit_font_set_face_count(fonts) == 0) {
    plainroot_toolkit_font_set_destroy(fonts);
    assign_error(error, "Unable to resolve system fonts for the active language.");
    return false;
  }
  plainroot_ui_context_options_v5 options_v5{};
  options_v5.struct_size = sizeof(options_v5);
  options_v5.base = options_v4;
  context_ = plainroot_toolkit_ui_context_create_with_fonts_v1(fonts,
                                                               &options_v5);
  plainroot_toolkit_font_set_destroy(fonts);
  if (context_ == nullptr) {
    assign_error(error, "Unable to create the billiards manager interface.");
    return false;
  }
  plainroot::core::filesystem::Buffer stylesheet_buffer;
  const auto stylesheet_path = ui_directory_ / "application.css";
  if (plainroot::core::filesystem::read_utf8(
          stylesheet_path.native(), stylesheet_buffer,
          {kMaximumStylesheetBytes}) != PLAINROOT_CORE_FS_OK) {
    assign_error(error, "Unable to create the billiards manager interface.");
    return false;
  }
  const auto stylesheet = stylesheet_buffer.text();
  if (plainroot_ui_context_set_stylesheet_v1(
          context_, stylesheet.data(), stylesheet.size()) !=
          PLAINROOT_UI_RESULT_OK) {
    assign_error(error, "Unable to create the billiards manager interface.");
    return false;
  }
  return true;
}

bool BilliardsApplication::create_application(std::string* error) {
  plainroot_toolkit_application_options_v1 options{};
  options.struct_size = sizeof(options);
  options.flags = PLAINROOT_TOOLKIT_APPLICATION_KEEP_ALIVE;
  std::array<char, 512> message{};
  application_ = plainroot_toolkit_application_create_v1(
      &options, message.data(), message.size());
  if (application_ == nullptr) {
    if (error != nullptr)
      error->assign(message.data(), std::char_traits<char>::length(message.data()));
    return false;
  }
  (void)plainroot_toolkit_application_follow_active_theme_v1(
      application_, context_, message.data(), message.size());
  return true;
}

bool BilliardsApplication::create_window(std::string* error) {
  plainroot_toolkit_window_options_v1 options{};
  options.struct_size = sizeof(options);
  options.title = window_title_.c_str();
  options.app_id = application_id_.c_str();
  options.initial_width = restored_width_ == 0 ? kInitialWindowWidth : restored_width_;
  options.initial_height = restored_height_ == 0 ? kInitialWindowHeight : restored_height_;
  options.minimum_width = kMinimumWindowWidth;
  options.minimum_height = kMinimumWindowHeight;
  options.maximum_width = kMaximumWindowWidth;
  options.maximum_height = kMaximumWindowHeight;
  options.content_max_width = kContentMaximumWidth;
  options.ui_context = context_;
  if (plainroot_ui_context_theme_color_v3(
          context_, PLAINROOT_UI_COLOR_SURFACE_V3, options.clear_color) !=
      PLAINROOT_UI_RESULT_OK) {
    assign_error(error, "Unable to load the default UI theme.");
    return false;
  }
  options.clear_color[3] = 1.0F;
  std::array<char, 512> message{};
  if (plainroot_toolkit_window_create_v1(
          application_, &options, [](void* data, plainroot_toolkit_window*) {
            auto& app = *static_cast<BilliardsApplication*>(data);
            plainroot_toolkit_application_quit(app.application_);
            return 1;
          }, this, &window_, message.data(), message.size()) != PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      error->assign(message.data(), std::char_traits<char>::length(message.data()));
    return false;
  }
  if (plainroot_toolkit_navigation_host_attach_window_v1(
          navigation_host_, window_) != PLAINROOT_TOOLKIT_RESULT_OK) {
    assign_error(error, "Unable to attach the adaptive navigation host.");
    (void)plainroot_toolkit_window_destroy(window_);
    window_ = nullptr;
    return false;
  }
  return true;
}

}  // namespace plainroot::billiards
