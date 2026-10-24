#include "application.hpp"
#include "application_helpers.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <utility>

namespace plainroot::billiards {
using detail::duplicate_key;
using detail::translated;
using detail::trim_ascii;
using detail::validate_text;

void BilliardsApplication::add_league_player() {
  if (!validate_view(View::league_setup)) return;
  std::string name;
  if (!get_view_text(View::league_setup, "league_player_name", &name)) {
    set_status(StateKey::league_players_status,
               translated("Unable to read the player name."));
    return;
  }
  name = trim_ascii(std::move(name));
  if (!validate_text(name, 128)) {
    set_status(StateKey::league_players_status,
               name.empty() ? translated("Enter a player name before adding.")
                            : translated("Player names must be 128 UTF-8 bytes or shorter."));
    return;
  }
  if (league_players_.size() >= 256) {
    set_status(StateKey::league_players_status,
               translated("A billiards roster can have at most 256 players."));
    return;
  }
  const auto key = duplicate_key(name);
  if (std::any_of(league_players_.begin(), league_players_.end(),
                  [&key](const auto& existing) {
                    return duplicate_key(existing) == key;
                  })) {
    set_status(StateKey::league_players_status,
               translated("Player names must be unique."));
    return;
  }
  if (!reset_view_validation(View::league_setup)) {
    set_status(StateKey::league_players_status,
               translated("Unable to validate the form."));
    return;
  }
  std::array<char, 256> error{};
  (void)plainroot_toolkit_lua_view_reset_binding_v1(
      views_[static_cast<std::size_t>(View::league_setup)],
      "league_player_name", sizeof("league_player_name") - 1, error.data(),
      error.size());
  league_players_.push_back(std::move(name));
  league_setup_dirty_ = true;
  update_league_players();
  set_status(StateKey::league_players_status,
             league_players_.size() < 2
                 ? translated("Add at least two players before saving the roster.")
                 : std::string_view{});
}

void BilliardsApplication::add_tournament_player() {
  if (!validate_view_field(View::tournament_setup, "tournament_player_name",
                           StateKey::tournament_players_status))
    return;
  std::string name;
  if (!get_view_text(View::tournament_setup, "tournament_player_name", &name)) {
    set_status(StateKey::tournament_players_status,
               translated("Unable to read the player name."));
    return;
  }
  name = trim_ascii(std::move(name));
  if (!validate_text(name, 128)) {
    set_status(StateKey::tournament_players_status,
               name.empty() ? translated("Enter a player name before adding.")
                            : translated("Player names must be 128 UTF-8 bytes or shorter."));
    return;
  }
  if (tournament_players_.size() >= 256) {
    set_status(StateKey::tournament_players_status,
               translated("A billiards roster can have at most 256 players."));
    return;
  }
  const auto key = duplicate_key(name);
  if (std::any_of(tournament_players_.begin(), tournament_players_.end(),
                  [&key](const auto& existing) {
                    return duplicate_key(existing) == key;
                  })) {
    set_status(StateKey::tournament_players_status,
               translated("Player names must be unique."));
    return;
  }
  if (!reset_view_validation(View::tournament_setup)) {
    set_status(StateKey::tournament_players_status,
               translated("Unable to validate the form."));
    return;
  }
  tournament_players_.push_back(std::move(name));
  tournament_setup_dirty_ = true;
  (void)set_view_text(View::tournament_setup, "tournament_player_name", "");
  update_tournament_players();
  set_status(StateKey::tournament_players_status,
             tournament_players_.size() < 2
                 ? translated("Add at least two tournament players.")
                 : std::string_view{});
}

void BilliardsApplication::remove_player(bool tournament, uint64_t player_id) {
  auto& players = tournament ? tournament_players_ : league_players_;
  if (player_id == 0 || player_id > players.size()) return;
  players.erase(players.begin() + static_cast<std::ptrdiff_t>(player_id - 1));
  if (tournament)
    tournament_setup_dirty_ = true;
  else
    league_setup_dirty_ = true;
  if (tournament)
    update_tournament_players();
  else
    update_league_players();
  if (tournament)
    set_status(StateKey::tournament_players_status,
               players.size() < 2
                   ? translated("Add at least two tournament players.")
                   : std::string_view{});
  else
    set_status(StateKey::league_players_status,
               players.size() < 2
                   ? translated("Add at least two players before saving the roster.")
                   : std::string_view{});
}

void BilliardsApplication::clear_players(bool tournament) {
  auto& players = tournament ? tournament_players_ : league_players_;
  players.clear();
  if (tournament)
    tournament_setup_dirty_ = true;
  else
    league_setup_dirty_ = true;
  if (tournament)
    update_tournament_players();
  else
    update_league_players();
  set_status(tournament ? StateKey::tournament_players_status
                        : StateKey::league_players_status,
             translated(tournament ? "Add at least two tournament players."
                                    : "Add at least two players before saving the roster."));
}

}  // namespace plainroot::billiards
