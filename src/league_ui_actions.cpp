#include <plainroot/i18n/i18n.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <sstream>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "league_ui.hpp"

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)
#define _F(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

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

void LeagueUi::on_save_league(void* data, plainroot_ui_widget*) {
  static_cast<LeagueUi*>(data)->save_league();
}

void LeagueUi::on_setup_changed(void* data, plainroot_ui_widget*) {
  static_cast<LeagueUi*>(data)->setup_dirty_ = true;
}

void LeagueUi::on_generate_schedule(void* data, plainroot_ui_widget*) {
  static_cast<LeagueUi*>(data)->generate_schedule();
}

void LeagueUi::on_record_result(void* data, plainroot_ui_widget*) {
  static_cast<LeagueUi*>(data)->record_result();
}

void LeagueUi::on_add_rack(void* data, plainroot_ui_widget* button) {
  static_cast<LeagueUi*>(data)->add_rack(button);
}

void LeagueUi::on_round_page_changed(void* data, plainroot_ui_widget*,
                                     std::uint32_t page_index, std::uint32_t) {
  static_cast<LeagueUi*>(data)->show_round_page(page_index);
}

void LeagueUi::save_league() {
  const char* text = nullptr;
  std::uint32_t text_length = 0;
  if (plainroot_ui_text_field_get_text_v1(roster_, &text, &text_length) !=
      PLAINROOT_UI_RESULT_OK) {
    set_status(_("Could not read the player list."));
    return;
  }
  std::istringstream lines(std::string(text, text_length));
  std::vector<std::string> names;
  std::unordered_set<std::string> seen;
  std::string line;
  while (std::getline(lines, line)) {
    auto name = trim(std::move(line));
    if (name.empty()) continue;
    if (name.size() > 128) {
      set_status(_("Player names must be 128 UTF-8 bytes or shorter."));
      return;
    }
    if (!seen.insert(duplicate_key(name)).second) {
      set_status(_("Player names must be unique."));
      return;
    }
    names.push_back(std::move(name));
  }
  if (names.size() < 2) {
    set_status(_("Add at least two players before saving the roster."));
    return;
  }
  double racks_per_match = 1;
  if (plainroot_ui_number_stepper_get_value_v1(racks_per_match_selector_,
                                               &racks_per_match) !=
          PLAINROOT_UI_RESULT_OK ||
      racks_per_match < 1 || racks_per_match > 99 ||
      !valid_rack_count(static_cast<std::uint32_t>(racks_per_match))) {
    set_status(_("Choose a rack count from 1 to 99."));
    return;
  }
  std::string error;
  const auto rack_count = static_cast<std::uint32_t>(racks_per_match);
  if (!store_->replace_players(names, rack_count, &error)) {
    if (error == "Choose a rack count from 1 to 99.")
      set_status(_("Choose a rack count from 1 to 99."));
    else set_storage_error(error);
    return;
  }
  racks_per_match_ = rack_count;
  setup_dirty_ = false;
  refresh_views();
  set_status(
      _("League saved. The previous schedule and results were cleared."));
}

void LeagueUi::generate_schedule() {
  if (setup_dirty_) {
    set_status(_("Save the league setup before generating a schedule."));
    return;
  }
  std::string error;
  if (!store_->generate_schedule(&error)) {
    if (error == "At least two players are required.")
      set_status(_("Save at least two players first."));
    else set_storage_error(error);
    return;
  }
  refresh_views();
  set_status(_("Round-robin schedule generated."));
}

void LeagueUi::record_result() {
  double match_number = 1;
  double score_a = 0;
  double score_b = 0;
  if (plainroot_ui_number_stepper_get_value_v1(match_number_, &match_number) !=
          PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_number_stepper_get_value_v1(score_a_, &score_a) !=
          PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_number_stepper_get_value_v1(score_b_, &score_b) !=
          PLAINROOT_UI_RESULT_OK) {
    set_status(_("Could not read the score fields."));
    return;
  }
  std::string error;
  if (!store_->record_result(static_cast<std::size_t>(match_number),
                             static_cast<int>(score_a),
                             static_cast<int>(score_b), &error)) {
    if (error == "No match has that number.")
      set_status(_("No scheduled match has that number."));
    else if (error ==
             "The score does not complete the configured match format.")
      set_status(_("This score does not complete the saved best-of format."));
    else set_storage_error(error);
    return;
  }
  refresh_views();
  set_status(_("Match score saved."));
}

void LeagueUi::add_rack(plainroot_ui_widget* button) {
  for (const auto& row : match_rows_) {
    if (button != row.add_rack_a && button != row.add_rack_b) continue;
    if (row.match_number == 0) return;
    std::string error;
    if (!store_->add_rack(row.match_number, button == row.add_rack_a, &error)) {
      if (error == "The match has already ended.")
        set_status(_("This match has already ended."));
      else if (error == "No match has that number.")
        set_status(_("No scheduled match has that number."));
      else set_storage_error(error);
      refresh_views();
      return;
    }
    refresh_views();
    set_status(_("Rack added to the match."));
    return;
  }
}

void LeagueUi::set_status(const std::string& message) {
  (void)plainroot_ui_widget_set_text_v1(
      status_, message.c_str(), static_cast<std::uint32_t>(message.size()));
}

void LeagueUi::set_storage_error(const std::string& detail) {
  const auto* localized_format = _F("Storage error: %s");
  const int size = std::snprintf(nullptr, 0, localized_format, detail.c_str());
  if (size < 0) {
    set_status(localized_format);
    return;
  }
  std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
  std::snprintf(buffer.data(), buffer.size(), localized_format, detail.c_str());
  set_status(std::string(buffer.data(), static_cast<std::size_t>(size)));
}

}  // namespace plainroot::billiards
