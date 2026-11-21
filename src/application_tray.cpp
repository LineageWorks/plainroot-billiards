#include "application.hpp"
#include "application_helpers.hpp"

#include <plainroot/ui/style.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace plainroot::billiards {
using detail::translated;

namespace {

constexpr uint32_t kTrayIconSize = 32;

std::array<uint8_t, kTrayIconSize * kTrayIconSize * 4> billiards_tray_icon() {
  std::array<uint8_t, kTrayIconSize * kTrayIconSize * 4> pixels{};
  constexpr std::array<uint8_t, 3> rim{104, 140, 238};
  constexpr std::array<uint8_t, 3> ball{22, 27, 40};
  constexpr std::array<uint8_t, 3> plate{248, 250, 255};
  for (uint32_t y = 0; y < kTrayIconSize; ++y) {
    for (uint32_t x = 0; x < kTrayIconSize; ++x) {
      const float dx = x + 0.5F - kTrayIconSize * 0.5F;
      const float dy = y + 0.5F - kTrayIconSize * 0.5F;
      const float radius = std::hypot(dx, dy);
      const float upper_loop = std::hypot(dx, dy + 2.6F);
      const float lower_loop = std::hypot(dx, dy - 2.4F);
      const bool eight = (upper_loop >= 1.3F && upper_loop <= 3.1F) ||
                         (lower_loop >= 1.5F && lower_loop <= 3.4F);
      const auto &color = radius > 13.3F ? rim : radius > 8.8F || eight ? ball : plate;
      auto *pixel = pixels.data() + (y * kTrayIconSize + x) * 4;
      std::copy(color.begin(), color.end(), pixel);
      pixel[3] = std::lround(255 * std::clamp(15.6F - radius, 0.0F, 1.0F));
    }
  }
  return pixels;
}

}  // namespace

bool BilliardsApplication::create_application_menu(std::string* error) {
  auto* menu = plainroot_ui_menu_create_v1(context_, nullptr, 0);
  const auto about_label = translated("About");
  auto* about = plainroot_ui_menu_item_create_v1(
      context_, about_label.data(), static_cast<uint32_t>(about_label.size()), 0,
      [](void* data, plainroot_ui_widget*) {
        static_cast<BilliardsApplication*>(data)->show_about_dialog();
      }, this);
  const auto minimize_label = translated("Minimize to tray");
  minimize_item_ = plainroot_ui_menu_item_create_v1(
      context_, minimize_label.data(), static_cast<uint32_t>(minimize_label.size()), 0,
      [](void* data, plainroot_ui_widget*) {
        auto& app = *static_cast<BilliardsApplication*>(data);
        // Complete the menu action before releasing the surface that hosts it.
        (void)plainroot_toolkit_application_post_v1(
            app.application_, [](void* owner) {
              static_cast<BilliardsApplication*>(owner)->minimize_to_tray();
            }, &app, nullptr);
      }, this);
  const auto menu_label = translated("Application menu");
  const plainroot_toolkit_navigation_menu_v1 binding{
      sizeof(binding), 0x10000, PLAINROOT_UI_ICON_MORE, menu_label.data(),
      static_cast<uint32_t>(menu_label.size()), 1, menu};
  if (menu != nullptr && about != nullptr && minimize_item_ != nullptr &&
      plainroot_ui_widget_add_child_v1(menu, about) == PLAINROOT_UI_RESULT_OK &&
      plainroot_ui_widget_add_child_v1(menu, minimize_item_) == PLAINROOT_UI_RESULT_OK &&
      plainroot_ui_widget_set_enabled_v1(minimize_item_, 0) == PLAINROOT_UI_RESULT_OK &&
      plainroot_toolkit_navigation_host_set_global_menu_v1(
          navigation_host_, &binding) == PLAINROOT_TOOLKIT_RESULT_OK)
    return true;
  if (error != nullptr) *error = translated("Unable to assemble the billiards interface.");
  return false;
}

void BilliardsApplication::create_tray_item() {
  const auto pixels = billiards_tray_icon();
  const plainroot_toolkit_image_data_v1 icon{
      sizeof(icon), kTrayIconSize, kTrayIconSize, kTrayIconSize * 4,
      pixels.data(), pixels.size()};
  const plainroot_toolkit_tray_item_options_v1 options{
      sizeof(options), application_id_.c_str(), window_title_.c_str(),
      nullptr, &icon,
      [](void* data) {
        static_cast<BilliardsApplication*>(data)->restore_from_tray();
      },
      [](void* data, uint32_t available) {
        auto& app = *static_cast<BilliardsApplication*>(data);
        if (available == 0) app.restore_from_tray();
        (void)plainroot_ui_widget_set_enabled_v1(app.minimize_item_, available);
        if (app.window_ != nullptr)
          (void)plainroot_toolkit_window_request_redraw(app.window_);
      }, this};
  (void)plainroot_toolkit_tray_item_create_v1(&options, &tray_item_);
}

void BilliardsApplication::minimize_to_tray() {
  if (window_ == nullptr ||
      plainroot_toolkit_tray_item_is_available_v1(tray_item_) == 0)
    return;
  plainroot_toolkit_window_state_v1 state{};
  state.struct_size = sizeof(state);
  if (plainroot_toolkit_window_get_state(window_, &state) ==
          PLAINROOT_TOOLKIT_RESULT_OK &&
      (state.flags & PLAINROOT_TOOLKIT_WINDOW_CONFIGURED) != 0) {
    restored_width_ = std::max(1U, state.width);
    restored_height_ = std::max(1U, state.height);
  }
  if (plainroot_toolkit_window_destroy(window_) == PLAINROOT_TOOLKIT_RESULT_OK)
    window_ = nullptr;
}

void BilliardsApplication::restore_from_tray() {
  if (window_ != nullptr) return;
  std::string error;
  if (!create_window(&error))
    std::fprintf(stderr, "plainroot-billiards: %s\n", error.c_str());
}

}  // namespace plainroot::billiards
