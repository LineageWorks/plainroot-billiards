#include <plainroot/i18n/i18n.h>
#include <plainroot/ui/style.h>

#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "league_ui.hpp"

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)
#define _F(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

std::uint32_t length(const char* text) {
  return static_cast<std::uint32_t>(std::char_traits<char>::length(text));
}

std::string format_round(const char* translated_format, std::size_t round) {
  const int size = std::snprintf(nullptr, 0, translated_format, round);
  if (size < 0) return translated_format;
  std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
  std::snprintf(buffer.data(), buffer.size(), translated_format, round);
  return {buffer.data(), static_cast<std::size_t>(size)};
}

std::string format_match_rules(const char* translated_format,
                               std::uint32_t racks_per_match) {
  const auto target = racks_per_match / 2 + 1;
  const int size =
      std::snprintf(nullptr, 0, translated_format, racks_per_match, target);
  if (size < 0) return translated_format;
  std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
  std::snprintf(buffer.data(), buffer.size(), translated_format,
                racks_per_match, target);
  return {buffer.data(), static_cast<std::size_t>(size)};
}

bool set_rack_button(plainroot_ui_widget* button, bool active) {
  return plainroot_ui_widget_set_visible_v1(button, active ? 1 : 0) ==
             PLAINROOT_UI_RESULT_OK &&
         plainroot_ui_widget_set_enabled_v1(button, active ? 1 : 0) ==
             PLAINROOT_UI_RESULT_OK;
}

}  // namespace

void LeagueUi::refresh_views() {
  std::vector<Player> players;
  std::vector<Match> matches;
  std::string error;
  if (!store_->load_players(&players, &error) ||
      !store_->load_matches(&matches, &error)) {
    set_storage_error(error);
    return;
  }
  refresh_rounds(players, matches);
  const auto rules = format_match_rules(
      _F("Maximum racks: %u; racks needed to win: %u."), racks_per_match_);
  (void)plainroot_ui_widget_set_text_v1(
      match_format_, rules.c_str(), static_cast<std::uint32_t>(rules.size()));
  const auto standings =
      calculate_standings(players, matches, racks_per_match_);
  if (standings.size() > std::numeric_limits<std::uint32_t>::max()) {
    set_status(_("Unable to refresh league standings."));
    return;
  }
  constexpr std::uint32_t column_count = 7;
  std::vector<std::string> values;
  values.reserve(standings.size() * column_count);
  for (std::size_t index = 0; index < standings.size(); ++index) {
    const auto& standing = standings[index];
    const auto difference = standing.racks_for - standing.racks_against;
    values.push_back(std::to_string(index + 1));
    values.push_back(standing.name);
    values.push_back(std::to_string(standing.points));
    values.push_back(std::to_string(standing.wins));
    values.push_back(std::to_string(standing.draws));
    values.push_back(std::to_string(standing.losses));
    values.push_back((difference > 0 ? "+" : "") + std::to_string(difference));
  }
  std::vector<plainroot_ui_table_cell_v1> cells;
  cells.reserve(values.size());
  for (const auto& value : values) {
    plainroot_ui_table_cell_v1 cell{};
    cell.struct_size = sizeof(cell);
    cell.utf8 = value.data();
    cell.utf8_length = static_cast<std::uint32_t>(value.size());
    cells.push_back(cell);
  }
  if (plainroot_ui_table_set_rows_v1(
          standings_table_, cells.data(),
          static_cast<std::uint32_t>(standings.size()),
          column_count) != PLAINROOT_UI_RESULT_OK)
    set_status(_("Unable to refresh league standings."));
}

void LeagueUi::refresh_rounds(const std::vector<Player>& players,
                              const std::vector<Match>& matches) {
  if (players.size() < 2) {
    const auto* message = _("Save at least two players to begin.");
    (void)plainroot_ui_widget_set_text_v1(rounds_status_, message,
                                          length(message));
  } else if (matches.empty()) {
    const auto* message = _("Generate a schedule to see the match list.");
    (void)plainroot_ui_widget_set_text_v1(rounds_status_, message,
                                          length(message));
  } else {
    (void)plainroot_ui_widget_set_text_v1(rounds_status_, "", 0);
  }

  matches_source_.reset(players, matches);
  if (matches_source_.page_count() >
      std::numeric_limits<std::uint32_t>::max()) {
    set_status(_("Unable to refresh match rounds."));
    return;
  }
  if (plainroot_ui_pagination_set_page_count_v1(
          rounds_pagination_,
          static_cast<std::uint32_t>(matches_source_.page_count())) !=
      PLAINROOT_UI_RESULT_OK) {
    set_status(_("Unable to refresh match rounds."));
    return;
  }
  std::uint32_t page_index = 0;
  std::uint32_t page_count = 0;
  if (plainroot_ui_pagination_get_page_v1(rounds_pagination_, &page_index,
                                          &page_count) !=
          PLAINROOT_UI_RESULT_OK ||
      page_count != matches_source_.page_count()) {
    set_status(_("Unable to refresh match rounds."));
    return;
  }
  show_round_page(page_index);
}

bool LeagueUi::ensure_match_row(std::size_t index) {
  if (index < match_rows_.size()) return true;
  MatchRowWidgets row;
  auto* layout = plainroot_ui_list_item_create_v1(context_, 0.0F);
  row.layout = layout;
  auto* columns =
      plainroot_ui_grid_create_v1(context_, 3, 0.0F, 0.0F, 1.0F);
  auto* player_a_alignment = plainroot_ui_alignment_create_v1(
      context_, PLAINROOT_UI_ALIGN_START, PLAINROOT_UI_ALIGN_STRETCH, 0.0F);
  auto* score_alignment = plainroot_ui_alignment_create_v1(
      context_, PLAINROOT_UI_ALIGN_CENTER, PLAINROOT_UI_ALIGN_STRETCH, 0.0F);
  auto* score_group = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 8.0F, 0.0F);
  auto* player_b_alignment = plainroot_ui_alignment_create_v1(
      context_, PLAINROOT_UI_ALIGN_END, PLAINROOT_UI_ALIGN_STRETCH, 0.0F);
  auto* player_a_group = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 8.0F, 1.0F);
  row.number = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  row.player_a = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_V3, 1.0F);
  row.add_rack_a = plainroot_ui_icon_button_create_v1(
      context_, PLAINROOT_UI_ICON_ADD, _("Add a rack to player A"),
      length(_("Add a rack to player A")), 0.0F, on_add_rack, this);
  row.score_a = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  row.versus = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  row.score_b = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  row.add_rack_b = plainroot_ui_icon_button_create_v1(
      context_, PLAINROOT_UI_ICON_ADD, _("Add a rack to player B"),
      length(_("Add a rack to player B")), 0.0F, on_add_rack, this);
  row.player_b = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_V3, 1.0F);
  std::string error;
  if (layout == nullptr || columns == nullptr || player_a_alignment == nullptr ||
      player_a_group == nullptr ||
      score_alignment == nullptr || score_group == nullptr ||
      player_b_alignment == nullptr || row.number == nullptr ||
      row.player_a == nullptr || row.add_rack_a == nullptr ||
      row.score_a == nullptr || row.versus == nullptr ||
      row.score_b == nullptr || row.add_rack_b == nullptr ||
      row.player_b == nullptr || !append(rounds_list_, layout, &error) ||
      !append(layout, columns, &error) ||
      !append(columns, player_a_alignment, &error) ||
      !append(columns, score_alignment, &error) ||
      !append(columns, player_b_alignment, &error) ||
      !append(player_a_alignment, player_a_group, &error) ||
      !append(player_a_group, row.number, &error) ||
      !append(player_a_group, row.player_a, &error) ||
      !append(score_alignment, score_group, &error) ||
      !append(score_group, row.add_rack_a, &error) ||
      !append(score_group, row.score_a, &error) ||
      !append(score_group, row.versus, &error) ||
      !append(score_group, row.score_b, &error) ||
      !append(score_group, row.add_rack_b, &error) ||
      !append(player_b_alignment, row.player_b, &error)) {
    set_status(error.empty() ? _("Unable to refresh match rounds.") : error);
    return false;
  }
  (void)plainroot_ui_widget_set_visible_v1(layout, 0);
  (void)plainroot_ui_label_set_typography_v1(
      row.score_a, PLAINROOT_UI_LABEL_TITLE_LARGE);
  (void)plainroot_ui_label_set_typography_v1(
      row.versus, PLAINROOT_UI_LABEL_LABEL_LARGE);
  (void)plainroot_ui_label_set_typography_v1(
      row.score_b, PLAINROOT_UI_LABEL_TITLE_LARGE);
  (void)set_rack_button(row.add_rack_a, false);
  (void)set_rack_button(row.add_rack_b, false);
  match_rows_.push_back(row);
  return true;
}

void LeagueUi::show_round_page(std::uint32_t page_index) {
  const auto set_text = [this](plainroot_ui_widget* widget,
                               const std::string& text) {
    return plainroot_ui_widget_set_text_v1(
               widget, text.c_str(), static_cast<std::uint32_t>(text.size())) ==
           PLAINROOT_UI_RESULT_OK;
  };
  const bool has_page = page_index < matches_source_.page_count();
  const auto title =
      has_page ? format_round(_F("Round %zu"),
                              matches_source_.round_number(page_index))
               : std::string();
  if (!set_text(rounds_title_, title)) {
    set_status(_("Unable to refresh match rounds."));
    return;
  }

  for (auto& row : match_rows_) {
    if (plainroot_ui_widget_set_visible_v1(row.layout, 0) !=
            PLAINROOT_UI_RESULT_OK ||
        !set_text(row.number, "") || !set_text(row.player_a, "") ||
        !set_text(row.score_a, "") || !set_text(row.versus, "") ||
        !set_text(row.score_b, "") || !set_text(row.player_b, "") ||
        !set_rack_button(row.add_rack_a, false) ||
        !set_rack_button(row.add_rack_b, false)) {
      set_status(_("Unable to refresh match rounds."));
      return;
    }
    row.match_number = 0;
  }

  if (!has_page) return;
  auto iterator = matches_source_.iterator(page_index);
  const MatchDataItem* item = nullptr;
  std::size_t index = 0;
  while (iterator.next(&item)) {
    if (!ensure_match_row(index)) return;
    auto& row = match_rows_[index++];
    const std::string number =
        item->bye ? std::string() : "#" + std::to_string(item->number);
    const std::string score_a =
        item->score_a.has_value() ? std::to_string(*item->score_a) : "—";
    const std::string score_b =
        item->score_b.has_value() ? std::to_string(*item->score_b) : "—";
    row.match_number = item->bye ? 0 : item->number;
    if (!set_text(row.number, number) ||
        !set_text(row.player_a, item->player_a) ||
        !set_text(row.score_a, item->bye ? "" : score_a) ||
        !set_text(row.versus, item->bye ? _("Bye") : _("vs")) ||
        !set_text(row.score_b, item->bye ? "" : score_b) ||
        !set_text(row.player_b, item->player_b) ||
        !set_rack_button(row.add_rack_a, !item->bye && !item->finished) ||
        !set_rack_button(row.add_rack_b, !item->bye && !item->finished)) {
      set_status(_("Unable to refresh match rounds."));
      return;
    }
    if (plainroot_ui_widget_set_visible_v1(row.layout, 1) !=
        PLAINROOT_UI_RESULT_OK) {
      set_status(_("Unable to refresh match rounds."));
      return;
    }
  }
}

}  // namespace plainroot::billiards
