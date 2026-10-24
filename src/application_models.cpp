#include "application.hpp"
#include "lua_models.hpp"

#include <plainroot/i18n/i18n.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>
#include <utility>

namespace plainroot::billiards {
namespace {

std::string_view translated(std::string_view message) {
  if (message.empty()) return {};
  const std::string source(message);
  const char* result =
      plainroot_i18n_gettext_v1("plainroot-billiards", source.c_str());
  return result == nullptr || result == source.c_str()
             ? message
             : std::string_view(result);
}

std::string format_number(const char* language_tag, double value) {
  std::array<char, 128> buffer{};
  size_t length = 0;
  if (plainroot_i18n_format_number_for_tag_v1(
          language_tag, value, 1, 0, 0, 0, buffer.data(), buffer.size(),
          &length) == PLAINROOT_I18N_RESULT_OK)
    return std::string(buffer.data(), length);
  std::array<char, 64> fallback{};
  const auto result = std::to_chars(fallback.data(),
                                    fallback.data() + fallback.size(), value,
                                    std::chars_format::fixed, 0);
  return result.ec == std::errc{} ? std::string(fallback.data(), result.ptr)
                                  : std::string("0");
}

std::string replace_number_placeholders(
    std::string_view format, const std::vector<std::string>& values) {
  std::string result(format);
  for (std::size_t index = 0; index < values.size(); ++index) {
    const std::string token = "%" + std::to_string(index + 1);
    std::size_t position = 0;
    while ((position = result.find(token, position)) != std::string::npos) {
      result.replace(position, token.size(), values[index]);
      position += values[index].size();
    }
  }
  return result;
}

std::string rack_action(std::string_view player) {
  return replace_number_placeholders(translated("Add a rack to %1"),
                                     {std::string(player)});
}

std::string remove_action(std::string_view player) {
  return replace_number_placeholders(translated("Remove %1"),
                                     {std::string(player)});
}

std::string format_champion(const char* language_tag, std::string_view name) {
  const std::string format(translated("Champion: %s"));
  const auto position = format.find("%s");
  if (position == std::string::npos) return format + " " + std::string(name);
  std::string result(format);
  result.replace(position, 2, name);
  (void)language_tag;
  return result;
}

bool update_collection(plainroot_toolkit_lua_view* view,
                       TextCollection& collection) {
  if (view == nullptr) return true;
  auto native = collection.prepare();
  std::array<char, 512> error{};
  return plainroot_toolkit_lua_view_set_collection_v1(
             view, &native, error.data(), error.size()) ==
         PLAINROOT_TOOLKIT_LUA_RESULT_OK;
}

std::string score_text(const char* language_tag,
                       const std::optional<int>& score) {
  return format_number(language_tag, score.value_or(0));
}

uint32_t bounded_round(double selected, uint32_t available_rounds) {
  const double maximum = static_cast<double>(std::max(1u, available_rounds));
  const double finite = std::isfinite(selected) ? selected : 1.0;
  return static_cast<uint32_t>(
      std::clamp(std::floor(finite), 1.0, maximum));
}

}  // namespace

bool BilliardsApplication::load_saved_data(std::string* error) {
  return refresh_league_data(error) && refresh_tournament_data(error);
}

bool BilliardsApplication::refresh_league_data(std::string* error) {
  if (!league_store_->load_settings(&league_settings_, error) ||
      !league_store_->load_players(&league_player_records_, error) ||
      !league_store_->load_matches(&league_matches_, error))
    return false;

  if (!league_setup_dirty_) {
    league_players_.clear();
    league_players_.reserve(league_player_records_.size());
    for (const auto& player : league_player_records_)
      league_players_.push_back(player.name);
    (void)set_state_number(StateKey::league_racks,
                           static_cast<double>(league_settings_.racks_per_match));
  }

  league_round_count_ = 0;
  for (const auto& match : league_matches_)
    league_round_count_ = std::max(
        league_round_count_, static_cast<uint32_t>(match.round));
  double selected_round = 1.0;
  if (get_state_number(StateKey::league_round, &selected_round) &&
      std::isfinite(selected_round)) {
    const auto maximum = std::max(1u, league_round_count_);
    selected_round = std::clamp(selected_round, 1.0,
                                static_cast<double>(maximum));
    (void)set_state_number(StateKey::league_round, selected_round);
  }

  if (league_players_.size() < 2) {
    set_status(StateKey::league_players_status,
               translated("Add at least two players before saving the roster."));
  } else {
    set_status(StateKey::league_players_status, "");
  }
  if (league_matches_.empty()) {
    const auto message = league_player_records_.size() < 2
                             ? translated("Save at least two players first.")
                             : translated(
                                   "Save the league setup before generating a schedule.");
    set_status(StateKey::league_matches_status, message);
    set_status(StateKey::league_standings_status,
               translated("Generate a schedule to see standings."));
  } else {
    set_status(StateKey::league_matches_status, "");
    set_status(StateKey::league_standings_status, "");
  }
  return true;
}

bool BilliardsApplication::refresh_tournament_data(std::string* error) {
  if (!tournament_store_->load_settings(&tournament_settings_, error) ||
      !tournament_store_->load_players(&tournament_player_records_, error) ||
      !tournament_store_->load_matches(&tournament_matches_, error))
    return false;

  if (!tournament_setup_dirty_) {
    tournament_players_.clear();
    tournament_players_.reserve(tournament_player_records_.size());
    for (const auto& player : tournament_player_records_)
      tournament_players_.push_back(player.name);
    (void)set_state_number(
        StateKey::tournament_racks,
        static_cast<double>(tournament_settings_.racks_per_match));
    (void)set_state_text(StateKey::tournament_name,
                         tournament_settings_.name);
  }

  tournament_round_count_ = 0;
  for (const auto& match : tournament_matches_)
    tournament_round_count_ = std::max(tournament_round_count_, match.round);
  double selected_round = 1.0;
  if (get_state_number(StateKey::tournament_round, &selected_round) &&
      std::isfinite(selected_round)) {
    selected_round = std::clamp(
        selected_round, 1.0,
        static_cast<double>(std::max(1u, tournament_round_count_)));
    (void)set_state_number(StateKey::tournament_round, selected_round);
  }

  if (tournament_players_.size() < 2) {
    set_status(StateKey::tournament_players_status,
               translated("Add at least two tournament players."));
  } else {
    set_status(StateKey::tournament_players_status, "");
  }
  if (!tournament_settings_.started) {
    set_status(StateKey::tournament_bracket_status,
               translated("Save tournament settings, then generate a bracket."));
  } else {
    set_status(StateKey::tournament_bracket_status, "");
  }
  return true;
}

void BilliardsApplication::update_all_views() {
  if (!tournament_setup_dirty_ && views_[static_cast<std::size_t>(View::tournament_setup)] != nullptr) {
    (void)set_view_text(View::tournament_setup, "tournament_name",
                        tournament_settings_.name);
    (void)accept_view_form(View::tournament_setup);
  }
  update_player_collections();
  update_league_matches();
  update_standings();
  update_tournament_matches();
}

void BilliardsApplication::update_player_collections() {
  update_league_players();
  update_tournament_players();
}

void BilliardsApplication::update_league_players() {
  (void)set_state_booleans(StateKey::league_has_players,
                           !league_players_.empty(),
                           StateKey::league_can_save,
                           league_players_.size() >= 2);
  TextCollection league("league_players", {"name", "remove_action"});
  for (std::size_t index = 0; index < league_players_.size(); ++index)
    league.add(static_cast<uint64_t>(index + 1),
               {league_players_[index], remove_action(league_players_[index])});
  if (!update_collection(views_[static_cast<std::size_t>(View::league_setup)],
                         league))
    set_status(StateKey::league_setup_status,
               translated("Unable to update the player list."));
}

void BilliardsApplication::update_tournament_players() {
  (void)set_state_booleans(StateKey::tournament_has_players,
                           !tournament_players_.empty(),
                           StateKey::tournament_can_save,
                           tournament_players_.size() >= 2);
  TextCollection tournament("tournament_players", {"name", "remove_action"});
  for (std::size_t index = 0; index < tournament_players_.size(); ++index)
    tournament.add(static_cast<uint64_t>(index + 1),
                   {tournament_players_[index],
                    remove_action(tournament_players_[index])});
  if (!update_collection(
          views_[static_cast<std::size_t>(View::tournament_setup)],
          tournament))
    set_status(StateKey::tournament_setup_status,
               translated("Unable to update the player list."));
}

void BilliardsApplication::update_league_matches() {
  double selected_round = 1.0;
  (void)get_state_number(StateKey::league_round, &selected_round);
  const auto round = bounded_round(selected_round, league_round_count_);
  if (selected_round != static_cast<double>(round))
    (void)set_state_number(StateKey::league_round,
                           static_cast<double>(round));

  const auto make = [this, round](bool completed) {
    TextCollection collection(completed ? "league_completed_matches"
                                        : "league_active_matches",
                              {"player_a", "score_a", "separator", "score_b",
                               "player_b", "action_a", "action_b"});
    for (const auto& match : league_matches_) {
      if (match.round != round || match.result_finalized != completed) continue;
      collection.add(static_cast<uint64_t>(match.id),
                     {match.player_a, score_text(language_tag_.c_str(), match.score_a),
                      std::string(translated("vs")),
                      score_text(language_tag_.c_str(), match.score_b),
                      match.player_b, rack_action(match.player_a),
                      rack_action(match.player_b)});
    }
    return collection;
  };
  auto active = make(false);
  auto completed = make(true);
  if (!update_collection(
          views_[static_cast<std::size_t>(View::league_matches)], active) ||
      !update_collection(
          views_[static_cast<std::size_t>(View::league_matches)], completed))
    set_status(StateKey::league_matches_status,
               translated("Unable to update the match list."));
}

void BilliardsApplication::update_standings() {
  league_standings_ = calculate_standings(
      league_player_records_, league_matches_,
      league_settings_.racks_per_match);
  TextCollection collection("league_standings",
                            {"rank", "name", "played", "wins", "draws",
                             "losses", "rack_difference", "points"});
  for (std::size_t index = 0; index < league_standings_.size(); ++index) {
    const auto& standing = league_standings_[index];
    const auto difference = standing.racks_for - standing.racks_against;
    auto formatted_difference = format_number(
        language_tag_.c_str(), static_cast<double>(difference));
    if (difference > 0)
      formatted_difference.insert(formatted_difference.begin(), '+');
    collection.add(static_cast<uint64_t>(standing.player_id),
                   {format_number(language_tag_.c_str(),
                                  static_cast<double>(index + 1)),
                    standing.name,
                    format_number(language_tag_.c_str(),
                                  static_cast<double>(standing.played)),
                    format_number(language_tag_.c_str(),
                                  static_cast<double>(standing.wins)),
                    format_number(language_tag_.c_str(),
                                  static_cast<double>(standing.draws)),
                    format_number(language_tag_.c_str(),
                                  static_cast<double>(standing.losses)),
                    std::move(formatted_difference),
                    format_number(language_tag_.c_str(),
                                  static_cast<double>(standing.points))});
  }
  if (!update_collection(
          views_[static_cast<std::size_t>(View::league_standings)], collection))
    set_status(StateKey::league_standings_status,
               translated("Unable to update the standings."));
}

void BilliardsApplication::update_tournament_matches() {
  double selected_round = 1.0;
  (void)get_state_number(StateKey::tournament_round, &selected_round);
  const auto round = bounded_round(selected_round, tournament_round_count_);
  if (selected_round != static_cast<double>(round))
    (void)set_state_number(StateKey::tournament_round,
                           static_cast<double>(round));
  TextCollection active("tournament_active_matches",
                        {"player_a", "score_a", "separator", "score_b",
                         "player_b", "action_a", "action_b"});
  TextCollection completed("tournament_completed_matches",
                           {"player_a", "score_a", "separator", "score_b",
                            "player_b", "result"});
  TextCollection waiting("tournament_waiting_matches",
                         {"player_a", "separator", "player_b"});

  for (const auto& match : tournament_matches_) {
    if (match.round != round ||
        (match.result_finalized && match.player_a_id == 0 &&
         match.player_b_id == 0))
      continue;
    const bool bye_a = match.ready_a && match.player_a_id == 0;
    const bool bye_b = match.ready_b && match.player_b_id == 0;
    const bool bye = bye_a || bye_b;
    const bool playable = match.ready_a && match.ready_b &&
                          match.player_a_id != 0 && match.player_b_id != 0;
    const std::string name_a = match.player_a.empty()
                                   ? (bye_a ? "" : std::string(translated("TBD")))
                                   : match.player_a;
    const std::string name_b = match.player_b.empty()
                                   ? (bye_b ? "" : std::string(translated("TBD")))
                                   : match.player_b;
    if (playable && !match.result_finalized) {
      active.add(static_cast<uint64_t>(match.id),
                 {name_a, score_text(language_tag_.c_str(), match.score_a),
                  std::string(translated("vs")),
                  score_text(language_tag_.c_str(), match.score_b), name_b,
                  rack_action(name_a), rack_action(name_b)});
    } else if (match.result_finalized || bye) {
      std::string result = bye ? std::string(translated("Bye")) :
          replace_number_placeholders(translated("Winner: %1"),
                                      {match.winner});
      completed.add(static_cast<uint64_t>(match.id),
                    {name_a, match.score_a ? score_text(language_tag_.c_str(), match.score_a) : "",
                     std::string(translated(bye ? "Bye" : "vs")),
                     match.score_b ? score_text(language_tag_.c_str(), match.score_b) : "",
                     name_b, std::move(result)});
    } else {
      waiting.add(static_cast<uint64_t>(match.id),
                  {name_a, std::string(translated("vs")), name_b});
    }
  }

  const auto view = views_[static_cast<std::size_t>(View::tournament_bracket)];
  bool success = update_collection(view, active) &&
                 update_collection(view, completed) &&
                 update_collection(view, waiting);

  std::string champion;
  if (tournament_round_count_ > 0) {
    const auto final = std::find_if(
        tournament_matches_.begin(), tournament_matches_.end(),
        [this](const TournamentMatch& match) {
          return match.round == tournament_round_count_ &&
                 match.winner_id != 0;
        });
    if (final != tournament_matches_.end())
      champion = format_champion(language_tag_.c_str(), final->winner);
  }
  (void)set_state_text(StateKey::tournament_champion, champion);
  if (!success)
    set_status(StateKey::tournament_bracket_status,
               translated("Unable to update the tournament bracket."));
}

}  // namespace plainroot::billiards
