#include "application.hpp"
#include "application_helpers.hpp"

#include <cstdint>
#include <string>
#include <utility>

namespace plainroot::billiards {
using detail::translated;
using detail::validate_integer_range;

void BilliardsApplication::save_league_setup() {
  std::string status;
  double racks = 1.0;
  if (!get_state_number(StateKey::league_racks, &racks) ||
      !validate_integer_range(racks, 1, 99) ||
      !valid_rack_count(static_cast<uint32_t>(racks))) {
    set_status(StateKey::league_setup_status,
               translated("Choose a rack count from 1 to 99."));
    return;
  }
  if (!validate_roster(league_players_, false, &status)) {
    set_status(StateKey::league_setup_status, status);
    return;
  }
  std::string error;
  if (!league_store_->replace_players(league_players_,
                                      static_cast<uint32_t>(racks), &error)) {
    set_storage_error(StateKey::league_setup_status, error);
    return;
  }
  league_setup_dirty_ = false;
  if (!refresh_league_data(&error)) {
    set_storage_error(StateKey::league_setup_status, error);
    return;
  }
  update_league_players();
  update_league_matches();
  update_standings();
  set_status(StateKey::league_setup_status,
             translated("League saved. The previous schedule and results were cleared."));
}

void BilliardsApplication::generate_league_schedule() {
  if (league_setup_dirty_) {
    set_status(StateKey::league_matches_status,
               translated("Save the league setup before generating a schedule."));
    return;
  }
  if (league_player_records_.size() < 2) {
    set_status(StateKey::league_matches_status,
               translated("Save at least two players first."));
    return;
  }
  std::string error;
  if (!league_store_->generate_schedule(&error)) {
    set_storage_error(StateKey::league_matches_status, error);
    return;
  }
  if (!refresh_league_data(&error)) {
    set_storage_error(StateKey::league_matches_status, error);
    return;
  }
  update_league_matches();
  update_standings();
  set_status(StateKey::league_matches_status,
             translated("Round-robin schedule generated."));
}

}  // namespace plainroot::billiards
