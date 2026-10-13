#include "tournament_ui.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/ui/theme.h>

#include <cstdio>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

std::uint32_t length(const char* text) {
  return static_cast<std::uint32_t>(std::string_view(text).size());
}

void set_error(std::string* error, const char* message) {
  if (error != nullptr) *error = _(message);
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

bool TournamentUi::append(plainroot_ui_widget* parent,
                          plainroot_ui_widget* child, std::string* error) {
  if (parent != nullptr && child != nullptr &&
      plainroot_ui_widget_add_child_v1(parent, child) == PLAINROOT_UI_RESULT_OK)
    return true;
  set_error(error, "Unable to assemble the tournament view.");
  return false;
}

bool TournamentUi::add_label(plainroot_ui_widget* parent, const char* text,
                             std::uint32_t color, std::string* error) {
  return append(parent, plainroot_ui_label_create_v1(
                            context_, text, length(text), color, 0.0F),
                error);
}

bool TournamentUi::build(plainroot_ui_context* context, TournamentStore* store,
                         plainroot_ui_widget* parent, std::string* error) {
  context_ = context;
  store_ = store;
  auto* scroll = plainroot_ui_scroll_area_create_v1(context_, 0, 0, 1.0F);
  auto* padding =
      plainroot_ui_padding_create_v1(context_, 20, 16, 20, 16, 1.0F);
  auto* content = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 12.0F, 1.0F);
  if (!append(parent, scroll, error) || !append(scroll, padding, error) ||
      !append(padding, content, error) ||
      !add_label(content, _("Single-elimination tournament"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(content,
                 _("Set up an independent roster, choose match length, and "
                   "play through a bracket."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  auto* tabs = plainroot_ui_tabs_create_v1(context_, 1.0F);
  auto* setup_tab = plainroot_ui_tab_create_v1(
      context_, _("Tournament settings"), length(_("Tournament settings")));
  auto* bracket_tab = plainroot_ui_tab_create_v1(
      context_, _("Bracket"), length(_("Bracket")));
  if (!append(content, tabs, error) || !append(tabs, setup_tab, error) ||
      !append(tabs, bracket_tab, error))
    return false;

  auto make_page = [this, error](plainroot_ui_widget* tab) {
    auto* page = plainroot_ui_scroll_area_create_v1(context_, 0, 0, 1.0F);
    auto* page_padding =
        plainroot_ui_padding_create_v1(context_, 12, 12, 12, 12, 1.0F);
    auto* page_content = plainroot_ui_box_create_v1(
        context_, PLAINROOT_UI_AXIS_VERTICAL, 12.0F, 1.0F);
    if (!append(tab, page, error) || !append(page, page_padding, error) ||
        !append(page_padding, page_content, error))
      return static_cast<plainroot_ui_widget*>(nullptr);
    return page_content;
  };
  auto* setup = make_page(setup_tab);
  auto* bracket = make_page(bracket_tab);
  if (setup == nullptr || bracket == nullptr ||
      !build_setup_page(setup, error) ||
      !build_bracket_page(bracket, error))
    return false;

  status_ = plainroot_ui_label_create_v1(
      context_, _("Ready"), length(_("Ready")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  if (!append(content, status_, error)) return false;
  refresh();
  return true;
}

bool TournamentUi::build_setup_page(plainroot_ui_widget* parent,
                                    std::string* error) {
  if (!add_label(parent, _("Tournament name"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error))
    return false;
  title_ = plainroot_ui_text_field_create_v1(
      context_, "", 0, _("Tournament name"), length(_("Tournament name")),
      128, 0.0F, on_setup_changed, this);
  if (!append(parent, title_, error) ||
      !add_label(parent, _("Players, one per line"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error))
    return false;
  players_ = plainroot_ui_text_area_create_v1(
      context_, "", 0, _("One player per line"),
      length(_("One player per line")), 0, 6, 0.0F, on_setup_changed, this);
  if (!append(parent, players_, error) ||
      !add_label(parent,
                 _("Choose an odd best-of rack count so every match has a "
                   "winner."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;
  racks_per_match_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Racks per match"), length(_("Racks per match")), 1, 99,
      2, 1, 0.0F, on_setup_changed, this);
  if (!append(parent, racks_per_match_, error)) return false;
  auto* save = plainroot_ui_button_create_v1(
      context_, _("Save tournament settings"),
      length(_("Save tournament settings")), 0.0F, on_save_setup, this);
  auto* generate = plainroot_ui_button_create_v1(
      context_, _("Generate or restart bracket"),
      length(_("Generate or restart bracket")), 0.0F, on_generate, this);
  return append(parent, save, error) && append(parent, generate, error) &&
         add_label(parent,
                   _("Saving settings clears this tournament's bracket. The "
                     "league roster and results remain separate."),
                   PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error);
}

bool TournamentUi::build_bracket_page(plainroot_ui_widget* parent,
                                      std::string* error) {
  if (!add_label(parent, _("Bracket"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error))
    return false;
  bracket_name_ = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  bracket_status_ = plainroot_ui_label_create_v1(
      context_, _("Save tournament settings, then generate a bracket."),
      length(_("Save tournament settings, then generate a bracket.")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  bracket_title_ = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  bracket_list_ = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 8.0F, 0.0F);
  pagination_ = plainroot_ui_pagination_create_v1(
      context_, _("Previous"), length(_("Previous")), _("Next"),
      length(_("Next")), _("Tournament round navigation"),
      length(_("Tournament round navigation")), 0.0F, on_page_changed, this);
  champion_ = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  return append(parent, bracket_name_, error) &&
         append(parent, bracket_status_, error) &&
         append(parent, bracket_title_, error) &&
         append(parent, bracket_list_, error) &&
         append(parent, pagination_, error) &&
         append(parent, champion_, error);
}

void TournamentUi::on_setup_changed(void* data, plainroot_ui_widget*) {
  static_cast<TournamentUi*>(data)->setup_dirty_ = true;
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
  const char* player_text = nullptr;
  std::uint32_t player_length = 0;
  double racks = 1;
  if (plainroot_ui_text_field_get_text_v1(title_, &title_text, &title_length) !=
          PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_text_field_get_text_v1(players_, &player_text,
                                          &player_length) !=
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
  std::istringstream lines(std::string(player_text, player_length));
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
  (void)plainroot_ui_number_stepper_set_value_v1(racks_per_match_, rack_count_);
  (void)plainroot_ui_widget_set_text_v1(
      title_, settings.name.c_str(),
      static_cast<std::uint32_t>(settings.name.size()));
  (void)plainroot_ui_widget_set_text_v1(
      bracket_name_, settings.name.c_str(),
      static_cast<std::uint32_t>(settings.name.size()));
  std::string roster;
  for (const auto& player : players) {
    roster += player.name;
    roster.push_back('\n');
  }
  (void)plainroot_ui_widget_set_text_v1(
      players_, roster.c_str(), static_cast<std::uint32_t>(roster.size()));
  setup_dirty_ = false;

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
