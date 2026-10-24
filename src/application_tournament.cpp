#include "application.hpp"
#include "application_helpers.hpp"

#include <cstdint>
#include <string>
#include <utility>

namespace plainroot::billiards {
using detail::translated;
using detail::trim_ascii;
using detail::validate_integer_range;
using detail::validate_text;

void BilliardsApplication::save_tournament_setup() {
  if (!validate_view_field(View::tournament_setup, "tournament_name",
                           StateKey::tournament_setup_status))
    return;
  std::string name;
  if (!get_view_text(View::tournament_setup, "tournament_name", &name)) {
    set_status(StateKey::tournament_setup_status,
               translated("Unable to read tournament settings."));
    return;
  }
  name = trim_ascii(std::move(name));
  if (!validate_text(name, 128)) {
    set_status(StateKey::tournament_setup_status,
               translated("Tournament names must be from 1 to 128 UTF-8 bytes."));
    return;
  }
  std::string status;
  if (!validate_roster(tournament_players_, true, &status)) {
    set_status(StateKey::tournament_setup_status, status);
    return;
  }
  double racks = 1.0;
  if (!get_state_number(StateKey::tournament_racks, &racks) ||
      !validate_integer_range(racks, 1, 99) ||
      !valid_rack_count(static_cast<uint32_t>(racks)) ||
      static_cast<uint32_t>(racks) % 2 == 0) {
    set_status(StateKey::tournament_setup_status,
               translated("Tournament matches require an odd rack count from 1 to 99."));
    return;
  }
  std::string error;
  if (!tournament_store_->save_setup(name, tournament_players_,
                                     static_cast<uint32_t>(racks), &error)) {
    set_storage_error(StateKey::tournament_setup_status, error);
    return;
  }
  tournament_setup_dirty_ = false;
  (void)accept_view_form(View::tournament_setup);
  if (!refresh_tournament_data(&error)) {
    set_storage_error(StateKey::tournament_setup_status, error);
    return;
  }
  update_tournament_players();
  update_tournament_matches();
  set_status(StateKey::tournament_setup_status,
             translated("Tournament settings saved. The old bracket was cleared."));
}

void BilliardsApplication::generate_tournament_bracket() {
  if (tournament_setup_dirty_) {
    set_status(StateKey::tournament_bracket_status,
               translated("Save tournament settings before generating the bracket."));
    return;
  }
  if (tournament_player_records_.size() < 2) {
    set_status(StateKey::tournament_bracket_status,
               translated("Add and save at least two players first."));
    return;
  }
  std::string error;
  if (!tournament_store_->generate_bracket(&error)) {
    set_storage_error(StateKey::tournament_bracket_status, error);
    return;
  }
  if (!refresh_tournament_data(&error)) {
    set_storage_error(StateKey::tournament_bracket_status, error);
    return;
  }
  update_tournament_matches();
  set_status(StateKey::tournament_bracket_status,
             translated("Tournament bracket generated."));
}

}  // namespace plainroot::billiards
