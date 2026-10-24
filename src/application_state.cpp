#include "application.hpp"

#include <plainroot/i18n/i18n.h>

#include <array>
#include <cmath>
#include <string_view>

namespace plainroot::billiards {
namespace {

constexpr std::array<const char*, 20> kStateNames{{"league.racks",
                 "league.round",
                 "league.setup_status",
                 "league.matches_status",
                 "league.players_status",
                 "league.standings_status",
                 "tournament.racks",
                 "tournament.round",
                 "tournament.name",
                 "tournament.setup_status",
                 "tournament.bracket_status",
                 "tournament.players_status",
                 "tournament.champion",
                 "open_match.score_a",
                 "open_match.score_b",
                 "open_match.status",
                 "league.has_players",
                 "league.can_save",
                 "tournament.has_players",
                 "tournament.can_save"}};

std::string_view translated(const char* message) {
  if (message == nullptr || message[0] == '\0') return {};
  const char* result =
      plainroot_i18n_gettext_v1("plainroot-billiards", message);
  return result == nullptr || result == message ? std::string_view(message)
                                                : std::string_view(result);
}

}  // namespace

bool BilliardsApplication::create_state(std::string* error) {
  std::array<plainroot_state_key_definition_v1,
             static_cast<std::size_t>(StateKey::count)>
      definitions{};
  for (std::size_t index = 0; index < definitions.size(); ++index) {
    definitions[index].struct_size = sizeof(definitions[index]);
    definitions[index].name = kStateNames[index];
    definitions[index].name_size = std::char_traits<char>::length(kStateNames[index]);
    if (index == static_cast<std::size_t>(StateKey::league_racks) ||
        index == static_cast<std::size_t>(StateKey::league_round) ||
        index == static_cast<std::size_t>(StateKey::tournament_racks) ||
        index == static_cast<std::size_t>(StateKey::tournament_round))
      definitions[index].type = PLAINROOT_STATE_VALUE_F64;
    else if (index >= static_cast<std::size_t>(StateKey::league_has_players))
      definitions[index].type = PLAINROOT_STATE_VALUE_BOOL;
    else
      definitions[index].type = PLAINROOT_STATE_VALUE_TEXT;
  }

  if (plainroot_state_store_create_v1(definitions.data(), definitions.size(),
                                      nullptr, &state_store_) !=
      PLAINROOT_STATE_OK) {
    if (error != nullptr)
      *error = translated("Unable to create application state.");
    return false;
  }
  for (std::size_t index = 0; index < state_keys_.size(); ++index) {
    if (plainroot_state_store_get_key_v1(
            state_store_, kStateNames[index],
            std::char_traits<char>::length(kStateNames[index]),
            &state_keys_[index]) != PLAINROOT_STATE_OK) {
      if (error != nullptr)
        *error = translated("Unable to create application state.");
      return false;
    }
  }
  if (plainroot_toolkit_application_attach_state_store_v1(
          application_, state_store_) != PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to attach application state.");
    return false;
  }

  const auto initial = [&](StateKey key, const char* value) {
    return set_state_text(key, translated(value));
  };
  const bool initialized = set_state_number(StateKey::league_racks, 1.0) &&
         set_state_number(StateKey::league_round, 1.0) &&
         initial(StateKey::league_setup_status, "") &&
         initial(StateKey::league_matches_status,
                 "Save the league setup before generating a schedule.") &&
         initial(StateKey::league_players_status,
                 "Add at least two players before saving the roster.") &&
         initial(StateKey::league_standings_status,
                 "Generate a schedule to see standings.") &&
         set_state_number(StateKey::tournament_racks, 1.0) &&
         set_state_number(StateKey::tournament_round, 1.0) &&
         initial(StateKey::tournament_name, "Tournament") &&
         initial(StateKey::tournament_setup_status, "") &&
         initial(StateKey::tournament_bracket_status,
                 "Save tournament settings, then generate a bracket.") &&
         initial(StateKey::tournament_players_status,
                 "Add at least two tournament players.") &&
         initial(StateKey::tournament_champion, "") &&
         initial(StateKey::open_match_score_a, "0") &&
         initial(StateKey::open_match_score_b, "0") &&
         initial(StateKey::open_match_status, "") &&
         set_state_booleans(StateKey::league_has_players, false,
                            StateKey::league_can_save, false) &&
         set_state_booleans(StateKey::tournament_has_players, false,
                            StateKey::tournament_can_save, false);
  if (!initialized && error != nullptr)
    *error = translated("Unable to initialize application state.");
  return initialized;
}

bool BilliardsApplication::set_state_text(StateKey key,
                                          std::string_view value) {
  if (state_store_ == nullptr) return false;
  plainroot_state_snapshot* snapshot = nullptr;
  if (plainroot_state_store_acquire_snapshot_v1(state_store_, &snapshot) !=
          PLAINROOT_STATE_OK ||
      snapshot == nullptr)
    return false;
  plainroot_state_transaction* transaction = nullptr;
  const auto begin = plainroot_state_transaction_begin_v1(snapshot, &transaction);
  plainroot_state_snapshot_release_v1(snapshot);
  if (begin != PLAINROOT_STATE_OK || transaction == nullptr) return false;

  plainroot_state_value_v1 state_value{};
  state_value.struct_size = sizeof(state_value);
  state_value.type = PLAINROOT_STATE_VALUE_TEXT;
  state_value.as.text.data = value.data();
  state_value.as.text.size = value.size();
  const auto set = plainroot_state_transaction_set_v1(
      transaction, state_keys_[static_cast<std::size_t>(key)], &state_value);
  uint64_t revision = 0;
  const auto commit = set == PLAINROOT_STATE_OK
                          ? plainroot_state_transaction_commit_v1(transaction,
                                                                 &revision)
                          : set;
  if (set != PLAINROOT_STATE_OK)
    (void)plainroot_state_transaction_abort_v1(transaction);
  plainroot_state_transaction_release_v1(transaction);
  return commit == PLAINROOT_STATE_OK || commit == PLAINROOT_STATE_UNCHANGED;
}

bool BilliardsApplication::set_state_number(StateKey key, double value) {
  if (state_store_ == nullptr || !std::isfinite(value)) return false;
  plainroot_state_snapshot* snapshot = nullptr;
  if (plainroot_state_store_acquire_snapshot_v1(state_store_, &snapshot) !=
          PLAINROOT_STATE_OK ||
      snapshot == nullptr)
    return false;
  plainroot_state_transaction* transaction = nullptr;
  const auto begin = plainroot_state_transaction_begin_v1(snapshot, &transaction);
  plainroot_state_snapshot_release_v1(snapshot);
  if (begin != PLAINROOT_STATE_OK || transaction == nullptr) return false;

  plainroot_state_value_v1 state_value{};
  state_value.struct_size = sizeof(state_value);
  state_value.type = PLAINROOT_STATE_VALUE_F64;
  state_value.as.f64 = value;
  const auto set = plainroot_state_transaction_set_v1(
      transaction, state_keys_[static_cast<std::size_t>(key)], &state_value);
  uint64_t revision = 0;
  const auto commit = set == PLAINROOT_STATE_OK
                          ? plainroot_state_transaction_commit_v1(transaction,
                                                                 &revision)
                          : set;
  if (set != PLAINROOT_STATE_OK)
    (void)plainroot_state_transaction_abort_v1(transaction);
  plainroot_state_transaction_release_v1(transaction);
  return commit == PLAINROOT_STATE_OK || commit == PLAINROOT_STATE_UNCHANGED;
}

bool BilliardsApplication::set_state_booleans(StateKey first_key,
                                              bool first_value,
                                              StateKey second_key,
                                              bool second_value) {
  if (state_store_ == nullptr) return false;
  plainroot_state_snapshot* snapshot = nullptr;
  if (plainroot_state_store_acquire_snapshot_v1(state_store_, &snapshot) !=
          PLAINROOT_STATE_OK ||
      snapshot == nullptr)
    return false;
  plainroot_state_transaction* transaction = nullptr;
  const auto begin = plainroot_state_transaction_begin_v1(snapshot, &transaction);
  plainroot_state_snapshot_release_v1(snapshot);
  if (begin != PLAINROOT_STATE_OK || transaction == nullptr) return false;

  plainroot_state_value_v1 state_value{};
  state_value.struct_size = sizeof(state_value);
  state_value.type = PLAINROOT_STATE_VALUE_BOOL;
  state_value.as.boolean = first_value ? 1U : 0U;
  const auto set_first = plainroot_state_transaction_set_v1(
      transaction, state_keys_[static_cast<std::size_t>(first_key)],
      &state_value);
  state_value.as.boolean = second_value ? 1U : 0U;
  const auto set_second = set_first == PLAINROOT_STATE_OK
                              ? plainroot_state_transaction_set_v1(
                                    transaction,
                                    state_keys_[static_cast<std::size_t>(second_key)],
                                    &state_value)
                              : set_first;
  uint64_t revision = 0;
  const auto commit = set_second == PLAINROOT_STATE_OK
                          ? plainroot_state_transaction_commit_v1(transaction,
                                                                 &revision)
                          : set_second;
  if (set_second != PLAINROOT_STATE_OK)
    (void)plainroot_state_transaction_abort_v1(transaction);
  plainroot_state_transaction_release_v1(transaction);
  return commit == PLAINROOT_STATE_OK || commit == PLAINROOT_STATE_UNCHANGED;
}

bool BilliardsApplication::get_state_text(StateKey key,
                                          std::string* value) const {
  if (state_store_ == nullptr || value == nullptr) return false;
  plainroot_state_snapshot* snapshot = nullptr;
  if (plainroot_state_store_acquire_snapshot_v1(state_store_, &snapshot) !=
          PLAINROOT_STATE_OK ||
      snapshot == nullptr)
    return false;
  plainroot_state_value_v1 state_value{};
  state_value.struct_size = sizeof(state_value);
  const auto result = plainroot_state_snapshot_get_v1(
      snapshot, state_keys_[static_cast<std::size_t>(key)], &state_value);
  if (result == PLAINROOT_STATE_OK &&
      state_value.type == PLAINROOT_STATE_VALUE_TEXT)
    value->assign(state_value.as.text.data, state_value.as.text.size);
  plainroot_state_snapshot_release_v1(snapshot);
  return result == PLAINROOT_STATE_OK &&
         state_value.type == PLAINROOT_STATE_VALUE_TEXT;
}

bool BilliardsApplication::get_state_number(StateKey key,
                                           double* value) const {
  if (state_store_ == nullptr || value == nullptr) return false;
  plainroot_state_snapshot* snapshot = nullptr;
  if (plainroot_state_store_acquire_snapshot_v1(state_store_, &snapshot) !=
          PLAINROOT_STATE_OK ||
      snapshot == nullptr)
    return false;
  plainroot_state_value_v1 state_value{};
  state_value.struct_size = sizeof(state_value);
  const auto result = plainroot_state_snapshot_get_v1(
      snapshot, state_keys_[static_cast<std::size_t>(key)], &state_value);
  if (result == PLAINROOT_STATE_OK &&
      state_value.type == PLAINROOT_STATE_VALUE_F64)
    *value = state_value.as.f64;
  plainroot_state_snapshot_release_v1(snapshot);
  return result == PLAINROOT_STATE_OK &&
         state_value.type == PLAINROOT_STATE_VALUE_F64;
}

void BilliardsApplication::set_status(StateKey key, std::string_view value) {
  (void)set_state_text(key, value);
}

}  // namespace plainroot::billiards
