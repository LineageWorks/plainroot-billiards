#include "league_ui.hpp"

#include <plainroot/i18n/i18n.h>

#include <algorithm>
#include <cstdio>
#include <limits>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)
#define _F(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

std::string format_round(const char* translated_format, std::size_t round) {
  const int size = std::snprintf(nullptr, 0, translated_format, round);
  if (size < 0) return translated_format;
  std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
  std::snprintf(buffer.data(), buffer.size(), translated_format, round);
  return {buffer.data(), static_cast<std::size_t>(size)};
}

std::string format_match(const char* translated_format, std::size_t number,
                         const std::string& player_a,
                         const std::string& player_b,
                         const std::string& result) {
  const int size =
      std::snprintf(nullptr, 0, translated_format, number, player_a.c_str(),
                    player_b.c_str(), result.c_str());
  if (size < 0) return translated_format;
  std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
  std::snprintf(buffer.data(), buffer.size(), translated_format, number,
                player_a.c_str(), player_b.c_str(), result.c_str());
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
  std::string roster_text;
  for (const auto& player : players) {
    roster_text += player.name;
    roster_text.push_back('\n');
  }
  (void)plainroot_ui_widget_set_text_v1(
      roster_, roster_text.c_str(),
      static_cast<std::uint32_t>(roster_text.size()));
  const auto schedule = schedule_text(players, matches);
  (void)plainroot_ui_widget_set_text_v1(
      schedule_, schedule.c_str(), static_cast<std::uint32_t>(schedule.size()));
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
  constexpr std::uint32_t column_count = 6;
  std::vector<std::string> values;
  values.reserve(standings.size() * column_count);
  for (std::size_t index = 0; index < standings.size(); ++index) {
    const auto& standing = standings[index];
    const auto difference = standing.racks_for - standing.racks_against;
    values.push_back(std::to_string(index + 1));
    values.push_back(standing.name);
    values.push_back(std::to_string(standing.points));
    values.push_back(std::to_string(standing.wins));
    values.push_back(std::to_string(standing.losses));
    values.push_back((difference > 0 ? "+" : "") +
                     std::to_string(difference));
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
          static_cast<std::uint32_t>(standings.size()), column_count) !=
          PLAINROOT_UI_RESULT_OK)
    set_status(_("Unable to refresh league standings."));
}

std::string LeagueUi::schedule_text(const std::vector<Player>& players,
                                    const std::vector<Match>& matches) const {
  if (players.size() < 2) return _("Save at least two players to begin.");
  if (matches.empty()) return _("Generate a schedule to see the match list.");
  std::ostringstream output;
  std::size_t match_index = 0;
  std::size_t first = 0;
  while (first < matches.size()) {
    const auto round = matches[first].round;
    output << format_round(_F("Round %zu"), round) << '\n';
    std::unordered_set<std::int64_t> playing;
    std::size_t end = first;
    while (end < matches.size() && matches[end].round == round) {
      const auto& match = matches[end];
      playing.insert(match.player_a_id);
      playing.insert(match.player_b_id);
      ++match_index;
      std::string result;
      if (match_has_valid_result(match, racks_per_match_)) {
        result = std::to_string(*match.score_a) + ":" +
                 std::to_string(*match.score_b);
      } else {
        result = _("Pending");
      }
      output << format_match(_F("%zu. %s vs %s — %s"), match_index,
                             match.player_a, match.player_b, result)
             << '\n';
      ++end;
    }
    if (players.size() % 2 != 0) {
      const auto bye = std::find_if(
          players.begin(), players.end(),
          [&](const Player& player) { return !playing.contains(player.id); });
      if (bye != players.end()) output << _("Bye: ") << bye->name << '\n';
    }
    output << '\n';
    first = end;
  }
  return output.str();
}

}  // namespace plainroot::billiards
