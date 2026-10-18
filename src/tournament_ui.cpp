#include "tournament_ui.hpp"

#include <plainroot/i18n/i18n.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string_view>
#include <unordered_set>
#include <vector>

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

void TournamentUi::on_setup_changed(void* data, plainroot_ui_widget*) {
  static_cast<TournamentUi*>(data)->setup_dirty_ = true;
}

void TournamentUi::on_roster_status(void* data, const std::string& message) {
  static_cast<TournamentUi*>(data)->set_status(message);
}

void TournamentUi::on_save_setup(void* data, plainroot_ui_widget*) {
  static_cast<TournamentUi*>(data)->save_setup();
}

void TournamentUi::on_generate(void* data, plainroot_ui_widget*) {
  static_cast<TournamentUi*>(data)->generate_bracket();
}

void TournamentUi::on_add_rack(void* data, plainroot_ui_widget* button) {
  static_cast<TournamentUi*>(data)->add_rack(button);
}

void TournamentUi::on_page_changed(void* data, plainroot_ui_widget*,
                                   std::uint32_t page_index, std::uint32_t) {
  static_cast<TournamentUi*>(data)->show_round(page_index);
}

void TournamentUi::save_setup() {
  const char* title_text = nullptr;
  std::uint32_t title_length = 0;
  double racks = 1;
  if (plainroot_ui_text_field_get_text_v1(title_, &title_text, &title_length) !=
          PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_number_stepper_get_value_v1(racks_per_match_, &racks) !=
          PLAINROOT_UI_RESULT_OK) {
    set_status(_("Could not read tournament settings."));
    return;
  }
  const auto tournament_name = trim(std::string(title_text, title_length));
  if (tournament_name.empty() || tournament_name.size() > 128) {
    set_status(_("Tournament names must be from 1 to 128 UTF-8 bytes."));
    return;
  }
  const auto names = players_.names();
  std::unordered_set<std::string> seen;
  for (const auto& name : names) {
    if (name.size() > 128) {
      set_status(_("Player names must be 128 UTF-8 bytes or shorter."));
      return;
    }
    if (!seen.insert(duplicate_key(name)).second) {
      set_status(_("Player names must be unique."));
      return;
    }
  }
  if (names.size() < 2) {
    set_status(_("Add at least two tournament players."));
    return;
  }
  if (names.size() > 256) {
    set_status(_("A tournament can have at most 256 players."));
    return;
  }
  if (racks < 1 || racks > 99 || static_cast<std::uint32_t>(racks) % 2 == 0) {
    set_status(_("Tournament matches need an odd best-of rack count."));
    return;
  }
  std::string error;
  if (!store_->save_setup(tournament_name, names,
                          static_cast<std::uint32_t>(racks), &error)) {
    set_storage_error(error);
    return;
  }
  setup_dirty_ = false;
  set_status(_("Tournament settings saved. The old bracket was cleared."));
  refresh();
}

void TournamentUi::generate_bracket() {
  if (setup_dirty_) {
    set_status(_("Save tournament settings before generating the bracket."));
    return;
  }
  std::string error;
  std::vector<TournamentPlayer> players;
  if (!store_->load_players(&players, &error)) {
    set_storage_error(error);
    return;
  }
  if (players.size() < 2) {
    set_status(_("Add and save at least two players first."));
    return;
  }
  if (!store_->generate_bracket(&error)) {
    set_storage_error(error);
    return;
  }
  refresh();
  set_status(_("Tournament bracket generated."));
}

void TournamentUi::add_rack(plainroot_ui_widget* button) {
  for (const auto& row : rows_) {
    if (button != row.add_rack_a && button != row.add_rack_b) continue;
    if (row.match_id == 0) return;
    std::string error;
    if (!store_->add_rack(row.match_id, button == row.add_rack_a, &error)) {
      set_storage_error(error);
      refresh();
      return;
    }
    refresh();
    set_status(_("Rack added to the tournament match."));
    return;
  }
}

void TournamentUi::refresh() {
  if (store_ == nullptr || context_ == nullptr) return;
  TournamentSettings settings;
  std::vector<TournamentPlayer> players;
  std::string error;
  if (!store_->load_settings(&settings, &error) ||
      !store_->load_players(&players, &error) ||
      !store_->load_matches(&matches_, &error)) {
    set_storage_error(error);
    return;
  }
  rack_count_ = settings.racks_per_match;
  (void)plainroot_ui_widget_set_text_v1(
      bracket_name_, settings.name.c_str(),
      static_cast<std::uint32_t>(settings.name.size()));
  if (!setup_dirty_) {
    (void)plainroot_ui_number_stepper_set_value_v1(racks_per_match_, rack_count_);
    (void)plainroot_ui_widget_set_text_v1(
        title_, settings.name.c_str(),
        static_cast<std::uint32_t>(settings.name.size()));
    std::vector<std::string> roster_names;
    roster_names.reserve(players.size());
    for (const auto& player : players) roster_names.push_back(player.name);
    std::string roster_error;
    if (!players_.set_names(roster_names, &roster_error)) {
      set_status(roster_error);
      return;
    }
    setup_dirty_ = false;
  }

  if (!settings.started) {
    const auto* message = _("Save tournament settings, then generate a bracket.");
    (void)plainroot_ui_widget_set_text_v1(bracket_status_, message, length(message));
  } else {
    (void)plainroot_ui_widget_set_text_v1(bracket_status_, "", 0);
  }
  std::uint32_t rounds = 0;
  for (const auto& match : matches_) rounds = std::max(rounds, match.round);
  (void)plainroot_ui_pagination_set_page_count_v1(pagination_, rounds);
  std::uint32_t page = 0;
  std::uint32_t count = 0;
  if (plainroot_ui_pagination_get_page_v1(pagination_, &page, &count) ==
      PLAINROOT_UI_RESULT_OK)
    show_round(page);

  const auto final = std::find_if(matches_.begin(), matches_.end(),
      [rounds](const auto& match) {
        return rounds != 0 && match.round == rounds && match.winner_id != 0;
      });
  if (final != matches_.end()) {
    const auto label = std::string(_("Champion: %s"));
    const int size = std::snprintf(nullptr, 0, label.c_str(), final->winner.c_str());
    if (size >= 0) {
      std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
      std::snprintf(buffer.data(), buffer.size(), label.c_str(), final->winner.c_str());
      (void)plainroot_ui_widget_set_text_v1(
          champion_, buffer.data(), static_cast<std::uint32_t>(size));
    }
  } else {
    (void)plainroot_ui_widget_set_text_v1(champion_, "", 0);
  }
}

void TournamentUi::set_status(const std::string& message) {
  (void)plainroot_ui_widget_set_text_v1(
      status_, message.c_str(), static_cast<std::uint32_t>(message.size()));
}

void TournamentUi::set_storage_error(const std::string& detail) {
  const auto* format = _("Storage error: %s");
  const int size = std::snprintf(nullptr, 0, format, detail.c_str());
  if (size < 0) {
    set_status(format);
    return;
  }
  std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
  std::snprintf(buffer.data(), buffer.size(), format, detail.c_str());
  set_status(std::string(buffer.data(), static_cast<std::size_t>(size)));
}

}  // namespace plainroot::billiards
