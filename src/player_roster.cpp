#include "player_roster.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/ui/theme.h>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

std::uint32_t length(const char* text) {
  return static_cast<std::uint32_t>(std::string_view(text).size());
}

std::string trim(std::string value) {
  const auto is_space = [](unsigned char ch) { return std::isspace(ch) != 0; };
  value.erase(value.begin(),
              std::find_if_not(value.begin(), value.end(), is_space));
  value.erase(std::find_if_not(value.rbegin(), value.rend(), is_space).base(),
              value.end());
  return value;
}

std::string duplicate_key(std::string_view value) {
  std::string key(value);
  std::transform(key.begin(), key.end(), key.begin(), [](unsigned char ch) {
    return static_cast<char>(std::tolower(ch));
  });
  return key;
}

}  // namespace

bool PlayerRoster::append(plainroot_ui_widget* parent,
                          plainroot_ui_widget* child, std::string* error) {
  if (parent != nullptr && child != nullptr &&
      plainroot_ui_widget_add_child_v1(parent, child) == PLAINROOT_UI_RESULT_OK)
    return true;
  if (error != nullptr) *error = _("Unable to create or update the player list.");
  return false;
}

bool PlayerRoster::build(plainroot_ui_context* context,
                         plainroot_ui_widget* parent,
                         plainroot_ui_value_changed_fn changed,
                         StatusCallback status, void* user_data,
                         std::string* error) {
  context_ = context;
  changed_ = changed;
  status_ = status;
  user_data_ = user_data;

  auto* input_row = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 8.0F, 0.0F);
  name_field_ = plainroot_ui_text_field_create_v1(
      context_, "", 0, _("Player name"), length(_("Player name")), 128, 1.0F,
      on_name_changed, this);
  auto* add = plainroot_ui_button_create_v1(
      context_, _("Add player"), length(_("Add player")), 0.0F, on_add, this);
  auto* scroll = plainroot_ui_scroll_area_create_v1(context_, 0.0F, 256.0F, 0.0F);
  list_ = plainroot_ui_list_create_v1(context_, 1.0F);
  auto* clear = plainroot_ui_button_create_v1(
      context_, _("Clear list"), length(_("Clear list")), 0.0F, on_clear, this);
  if (input_row == nullptr || name_field_ == nullptr || add == nullptr ||
      scroll == nullptr || list_ == nullptr || clear == nullptr ||
      plainroot_ui_widget_set_accessible_name_v1(
          scroll, _("Players"), length(_("Players"))) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_button_set_style_v1(add, PLAINROOT_UI_BUTTON_STYLE_FILLED) !=
          PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_button_set_style_v1(clear, PLAINROOT_UI_BUTTON_STYLE_FLAT) !=
          PLAINROOT_UI_RESULT_OK ||
      !append(parent, input_row, error) ||
      !append(input_row, name_field_, error) || !append(input_row, add, error) ||
      !append(parent, scroll, error) || !append(scroll, list_, error) ||
      !append(parent, clear, error)) {
    if (error != nullptr && error->empty())
      *error = _("Unable to create or update the player list.");
    return false;
  }
  return true;
}

bool PlayerRoster::append_player(const std::string& name, std::string* error) {
  auto* item = plainroot_ui_list_item_create_v1(context_, 0.0F);
  auto* label = plainroot_ui_label_create_v1(
      context_, name.data(), static_cast<std::uint32_t>(name.size()),
      PLAINROOT_UI_COLOR_ON_SURFACE_V3, 1.0F);
  auto* remove = plainroot_ui_button_create_v1(
      context_, "−", 3, 0.0F, on_remove, this);
  if (item == nullptr || label == nullptr || remove == nullptr ||
      plainroot_ui_widget_set_accessible_name_v1(
          remove, _("Remove player"), length(_("Remove player"))) !=
          PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_button_set_style_v1(remove, PLAINROOT_UI_BUTTON_STYLE_FLAT) !=
          PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_widget_add_child_v1(item, label) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_widget_add_child_v1(item, remove) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_widget_add_child_v1(list_, item) != PLAINROOT_UI_RESULT_OK) {
    if (error != nullptr) *error = _("Unable to create or update the player list.");
    return false;
  }
  try {
    entries_.push_back({item, remove});
    names_.push_back(name);
    return true;
  } catch (...) {
    if (plainroot_ui_widget_remove_child_v1(list_, item) !=
        PLAINROOT_UI_RESULT_OK) {
      if (!entries_.empty() && entries_.back().item == item)
        entries_.pop_back();
    } else if (!entries_.empty() && entries_.back().item == item) {
      entries_.pop_back();
    }
    if (names_.size() > entries_.size()) names_.pop_back();
    if (error != nullptr) *error = _("Unable to create or update the player list.");
    return false;
  }
}

bool PlayerRoster::clear_rows() {
  for (const auto& entry : entries_)
    if (plainroot_ui_widget_remove_child_v1(list_, entry.item) !=
        PLAINROOT_UI_RESULT_OK)
      return false;
  entries_.clear();
  names_.clear();
  return true;
}

bool PlayerRoster::set_names(const std::vector<std::string>& names,
                             std::string* error) {
  if (names_ == names) return true;
  if (!clear_rows()) {
    if (error != nullptr) *error = _("Unable to create or update the player list.");
    return false;
  }
  for (const auto& name : names) {
    if (!append_player(name, error)) {
      (void)clear_rows();
      return false;
    }
  }
  return true;
}

void PlayerRoster::add_player() {
  const char* text = nullptr;
  std::uint32_t text_length = 0;
  if (plainroot_ui_text_field_get_text_v1(name_field_, &text, &text_length) !=
      PLAINROOT_UI_RESULT_OK) {
    show_status(_("Could not read the player name."));
    return;
  }
  auto name = trim(std::string(text, text_length));
  if (name.empty()) {
    show_status(_("Enter a player name before adding."));
    return;
  }
  if (name.size() > 128) {
    show_status(_("Player names must be 128 UTF-8 bytes or shorter."));
    return;
  }
  const auto key = duplicate_key(name);
  if (std::any_of(names_.begin(), names_.end(), [&key](const auto& existing) {
        return duplicate_key(existing) == key;
      })) {
    show_status(_("Player names must be unique."));
    return;
  }
  if (names_.size() >= 256) {
    show_status(_("A roster can have at most 256 players."));
    return;
  }
  std::string error;
  if (!append_player(name, &error)) {
    show_status(error);
    return;
  }
  (void)plainroot_ui_widget_set_text_v1(name_field_, "", 0);
  notify_changed();
}

void PlayerRoster::remove_player(plainroot_ui_widget* button) {
  const auto found = std::find_if(entries_.begin(), entries_.end(),
      [button](const Entry& entry) { return entry.remove_button == button; });
  if (found == entries_.end()) return;
  const auto index = static_cast<std::size_t>(found - entries_.begin());
  if (plainroot_ui_widget_remove_child_v1(list_, found->item) !=
      PLAINROOT_UI_RESULT_OK) {
    show_status(_("Unable to create or update the player list."));
    return;
  }
  entries_.erase(found);
  names_.erase(names_.begin() + static_cast<std::ptrdiff_t>(index));
  notify_changed();
}

void PlayerRoster::clear_players() {
  if (names_.empty()) return;
  if (!clear_rows()) {
    show_status(_("Unable to create or update the player list."));
    return;
  }
  notify_changed();
}

void PlayerRoster::notify_changed() {
  if (changed_ != nullptr) changed_(user_data_, list_);
}

void PlayerRoster::show_status(const std::string& message) {
  if (status_ != nullptr) status_(user_data_, message);
}

void PlayerRoster::on_name_changed(void* data, plainroot_ui_widget*) {
  static_cast<PlayerRoster*>(data)->notify_changed();
}

void PlayerRoster::on_add(void* data, plainroot_ui_widget*) {
  static_cast<PlayerRoster*>(data)->add_player();
}

void PlayerRoster::on_remove(void* data, plainroot_ui_widget* button) {
  static_cast<PlayerRoster*>(data)->remove_player(button);
}

void PlayerRoster::on_clear(void* data, plainroot_ui_widget*) {
  static_cast<PlayerRoster*>(data)->clear_players();
}

}  // namespace plainroot::billiards
