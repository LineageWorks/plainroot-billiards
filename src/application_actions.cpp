#include "application.hpp"

#include "application_helpers.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <new>
#include <string>
#include <string_view>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace plainroot::billiards {
using detail::translated;

namespace {

using ActionDefinition = plainroot_toolkit_lua_action_definition_v1;
using ArgumentDefinition =
    plainroot_toolkit_lua_action_argument_definition_v1;

constexpr ArgumentDefinition kPlayerIdArgument{
    sizeof(ArgumentDefinition), "player_id", sizeof("player_id") - 1,
    PLAINROOT_TOOLKIT_LUA_ACTION_VALUE_U64};
constexpr ArgumentDefinition kMatchRackArguments[]{
    {sizeof(ArgumentDefinition), "match_id", sizeof("match_id") - 1,
     PLAINROOT_TOOLKIT_LUA_ACTION_VALUE_U64},
    {sizeof(ArgumentDefinition), "player_a", sizeof("player_a") - 1,
     PLAINROOT_TOOLKIT_LUA_ACTION_VALUE_BOOL},
};

constexpr ActionDefinition kActions[]{
    {sizeof(ActionDefinition), "navigation.open_match",
     sizeof("navigation.open_match") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "application.about",
     sizeof("application.about") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "application.close_about",
     sizeof("application.close_about") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "open_match.add_rack_a",
     sizeof("open_match.add_rack_a") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "open_match.add_rack_b",
     sizeof("open_match.add_rack_b") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "open_match.new",
     sizeof("open_match.new") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "league.player_add",
     sizeof("league.player_add") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "league.player_remove",
     sizeof("league.player_remove") - 1, &kPlayerIdArgument, 1},
    {sizeof(ActionDefinition), "league.player_clear",
     sizeof("league.player_clear") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "league.save_setup",
     sizeof("league.save_setup") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "league.generate_schedule",
     sizeof("league.generate_schedule") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "league.add_rack",
     sizeof("league.add_rack") - 1, kMatchRackArguments, 2},
    {sizeof(ActionDefinition), "tournament.player_add",
     sizeof("tournament.player_add") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "tournament.player_remove",
     sizeof("tournament.player_remove") - 1, &kPlayerIdArgument, 1},
    {sizeof(ActionDefinition), "tournament.player_clear",
     sizeof("tournament.player_clear") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "tournament.save_setup",
     sizeof("tournament.save_setup") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "tournament.generate_bracket",
     sizeof("tournament.generate_bracket") - 1, nullptr, 0},
    {sizeof(ActionDefinition), "tournament.add_rack",
     sizeof("tournament.add_rack") - 1, kMatchRackArguments, 2},
};

bool argument_u64(const plainroot_toolkit_lua_action_event_v1* event,
                  std::string_view name, uint64_t* value) {
  if (event == nullptr || value == nullptr) return false;
  for (uint32_t index = 0; index < event->argument_count; ++index) {
    const auto& argument = event->arguments[index];
    if (argument.name_utf8 != nullptr &&
        std::string_view(argument.name_utf8, argument.name_length) == name &&
        argument.value_type == PLAINROOT_TOOLKIT_LUA_ACTION_VALUE_U64) {
      *value = argument.value.u64;
      return true;
    }
  }
  return false;
}

bool argument_bool(const plainroot_toolkit_lua_action_event_v1* event,
                   std::string_view name, bool* value) {
  if (event == nullptr || value == nullptr) return false;
  for (uint32_t index = 0; index < event->argument_count; ++index) {
    const auto& argument = event->arguments[index];
    if (argument.name_utf8 != nullptr &&
        std::string_view(argument.name_utf8, argument.name_length) == name &&
        argument.value_type == PLAINROOT_TOOLKIT_LUA_ACTION_VALUE_BOOL) {
      *value = argument.value.boolean != 0;
      return true;
    }
  }
  return false;
}

}  // namespace

struct BilliardsApplication::PendingAction {
  BilliardsApplication* owner = nullptr;
  std::string action;
  uint64_t id = 0;
  bool flag = false;
};

struct BilliardsApplication::PendingRefresh {
  BilliardsApplication* owner = nullptr;
  uint32_t flags = 0;
};

const plainroot_toolkit_lua_action_definition_v1*
billiards_action_definitions(uint32_t* count) {
  if (count != nullptr) *count = static_cast<uint32_t>(std::size(kActions));
  return kActions;
}

void BilliardsApplication::action_event(
    void* user_data, const plainroot_toolkit_lua_action_event_v1* event) {
  auto* self = static_cast<BilliardsApplication*>(user_data);
  if (self == nullptr || event == nullptr || event->action_id_utf8 == nullptr)
    return;
  try {
    std::unique_ptr<PendingAction> pending(new (std::nothrow) PendingAction);
    if (!pending) return;
    pending->owner = self;
    pending->action.assign(event->action_id_utf8, event->action_id_length);
    if (pending->action.ends_with(".player_remove")) {
      if (!argument_u64(event, "player_id", &pending->id)) return;
    } else if (pending->action.ends_with(".add_rack")) {
      if (!argument_u64(event, "match_id", &pending->id) ||
          !argument_bool(event, "player_a", &pending->flag))
        return;
    }
    const auto posted = plainroot_toolkit_application_post_v1(
        self->application_, run_pending_action, pending.get(),
        destroy_pending_action);
    if (posted == PLAINROOT_TOOLKIT_RESULT_OK)
      (void)pending.release();
    else {
      const auto status = pending->action.starts_with("open_match.")
                              ? StateKey::open_match_status
                              : StateKey::league_setup_status;
      self->set_status(status,
                       translated("Unable to queue the requested action."));
    }
  } catch (...) {
    const auto status = event->action_id_utf8 != nullptr &&
                                std::string_view(event->action_id_utf8,
                                                 event->action_id_length)
                                    .starts_with("open_match.")
                            ? StateKey::open_match_status
                            : StateKey::league_setup_status;
    self->set_status(status,
                     translated("Unable to queue the requested action."));
  }
}

void BilliardsApplication::run_pending_action(void* user_data) {
  auto* pending = static_cast<PendingAction*>(user_data);
  if (pending == nullptr || pending->owner == nullptr) return;
  try {
    pending->owner->execute_action(pending->action, pending->id,
                                   pending->flag);
  } catch (...) {
    const auto status = pending->action.starts_with("open_match.")
                            ? StateKey::open_match_status
                            : StateKey::league_setup_status;
    pending->owner->set_status(
        status,
        translated("The requested action could not be completed."));
  }
}

void BilliardsApplication::destroy_pending_action(void* user_data) {
  delete static_cast<PendingAction*>(user_data);
}

void BilliardsApplication::execute_action(std::string_view action,
                                          uint64_t id, bool flag) {
  if (action == "navigation.open_match") {
    const auto destination = std::find_if(
        route_destination_ids_.begin(), route_destination_ids_.end(),
        [](const auto& item) { return item.first == "open_match"; });
    if (destination != route_destination_ids_.end())
      activate_view(destination->second);
  } else if (action == "application.about") {
    show_about_dialog();
  } else if (action == "application.close_about") {
    uint8_t modal_open = 0;
    if (context_ != nullptr &&
        plainroot_ui_context_has_modal_v1(context_, &modal_open) ==
            PLAINROOT_UI_RESULT_OK &&
        modal_open != 0)
      (void)plainroot_ui_context_dismiss_modal_v1(context_);
  } else if (action == "open_match.add_rack_a") {
    add_open_match_rack(true);
  } else if (action == "open_match.add_rack_b") {
    add_open_match_rack(false);
  } else if (action == "open_match.new") {
    reset_open_match();
  } else if (action == "league.player_add") {
    add_league_player();
  } else if (action == "league.player_remove") {
    remove_player(false, id);
  } else if (action == "league.player_clear") {
    clear_players(false);
  } else if (action == "league.save_setup") {
    save_league_setup();
  } else if (action == "league.generate_schedule") {
    generate_league_schedule();
  } else if (action == "league.add_rack") {
    add_rack(false, id, flag);
  } else if (action == "tournament.player_add") {
    add_tournament_player();
  } else if (action == "tournament.player_remove") {
    remove_player(true, id);
  } else if (action == "tournament.player_clear") {
    clear_players(true);
  } else if (action == "tournament.save_setup") {
    save_tournament_setup();
  } else if (action == "tournament.generate_bracket") {
    generate_tournament_bracket();
  } else if (action == "tournament.add_rack") {
    add_rack(true, id, flag);
  }
}

void BilliardsApplication::show_about_dialog() {
  if (context_ == nullptr || about_dialog_ == nullptr) return;
  uint8_t modal_open = 0;
  if (plainroot_ui_context_has_modal_v1(context_, &modal_open) !=
          PLAINROOT_UI_RESULT_OK ||
      modal_open != 0)
    return;
  plainroot_ui_modal_options_v1 options{};
  options.struct_size = sizeof(options);
  options.dismiss_on_escape = 1;
  options.dismiss_on_backdrop = 1;
  if (plainroot_ui_context_show_modal_v1(context_, about_dialog_, &options,
                                         nullptr, nullptr) !=
      PLAINROOT_UI_RESULT_OK) {
    std::fputs("plainroot-billiards: unable to open About dialog\n", stderr);
  }
}

void BilliardsApplication::string_changed(void* user_data,
                                          const char* binding_id,
                                          uint32_t binding_id_length,
                                          const char* value,
                                          uint32_t value_length) {
  auto* self = static_cast<BilliardsApplication*>(user_data);
  if (self == nullptr || binding_id == nullptr || value == nullptr) return;
  try {
    self->on_string_changed(
        std::string_view(binding_id, binding_id_length),
        std::string_view(value, value_length));
  } catch (...) {
  }
}

void BilliardsApplication::number_changed(void* user_data,
                                          const char* binding_id,
                                          uint32_t binding_id_length,
                                          double value) {
  auto* self = static_cast<BilliardsApplication*>(user_data);
  if (self == nullptr || binding_id == nullptr) return;
  try {
    self->on_number_changed(std::string_view(binding_id, binding_id_length),
                            value);
  } catch (...) {
  }
}

void BilliardsApplication::on_string_changed(std::string_view binding_id,
                                             std::string_view value) {
  if (binding_id == "tournament_name") {
    tournament_setup_dirty_ = true;
  } else if (binding_id == "open_player_a" ||
             binding_id == "open_player_b") {
    const bool player_a = binding_id == "open_player_a";
    std::string name = detail::trim_ascii(std::string(value));
    if (name.empty()) name = translated(player_a ? "Player A" : "Player B");
    const auto button_binding = player_a ? "open_player_a_button"
                                         : "open_player_b_button";
    if (!set_view_text(View::open_match, button_binding, name))
      set_status(StateKey::open_match_status,
                 translated("Unable to update the open match players."));
  }
}

void BilliardsApplication::add_open_match_rack(bool player_a) {
  auto& score = player_a ? open_match_score_a_ : open_match_score_b_;
  if (score == std::numeric_limits<uint64_t>::max()) {
    set_status(StateKey::open_match_status,
               translated("The open match rack counter has reached its limit."));
    return;
  }
  ++score;
  const auto key = player_a ? StateKey::open_match_score_a
                            : StateKey::open_match_score_b;
  if (!set_state_text(key, std::to_string(score))) {
    --score;
    throw std::runtime_error("unable to update the open match score");
  }
  set_status(StateKey::open_match_status, "");
}

void BilliardsApplication::reset_open_match() {
  open_match_score_a_ = 0;
  open_match_score_b_ = 0;
  if (!set_state_text(StateKey::open_match_score_a, "0") ||
      !set_state_text(StateKey::open_match_score_b, "0"))
    throw std::runtime_error("unable to reset the open match score");
  set_status(StateKey::open_match_status, "");
}

void BilliardsApplication::on_number_changed(std::string_view binding_id,
                                             double value) {
  if (binding_id == "league_racks") {
    league_setup_dirty_ = true;
  } else if (binding_id == "tournament_racks") {
    tournament_setup_dirty_ = true;
  } else if (binding_id == "league_round" && std::isfinite(value)) {
    queue_refresh(1u);
  } else if (binding_id == "tournament_round" && std::isfinite(value)) {
    queue_refresh(2u);
  }
}

void BilliardsApplication::queue_refresh(uint32_t flags) {
  pending_refresh_flags_ |= flags;
  if (refresh_pending_) return;
  std::unique_ptr<PendingRefresh> pending(
      new (std::nothrow) PendingRefresh{this, pending_refresh_flags_});
  if (!pending) {
    pending_refresh_flags_ = 0;
    return;
  }
  if (plainroot_toolkit_application_post_v1(
          application_, run_pending_refresh, pending.get(),
          destroy_pending_refresh) != PLAINROOT_TOOLKIT_RESULT_OK) {
    pending_refresh_flags_ = 0;
    return;
  }
  refresh_pending_ = true;
  (void)pending.release();
}

void BilliardsApplication::run_pending_refresh(void* user_data) {
  auto* pending = static_cast<PendingRefresh*>(user_data);
  if (pending == nullptr || pending->owner == nullptr) return;
  auto* self = pending->owner;
  self->refresh_pending_ = false;
  const uint32_t flags = self->pending_refresh_flags_ | pending->flags;
  self->pending_refresh_flags_ = 0;
  self->refresh_after_input(flags);
}

void BilliardsApplication::destroy_pending_refresh(void* user_data) {
  delete static_cast<PendingRefresh*>(user_data);
}

void BilliardsApplication::refresh_after_input(uint32_t flags) {
  if ((flags & 1u) != 0) update_league_matches();
  if ((flags & 2u) != 0) update_tournament_matches();
}

}  // namespace plainroot::billiards
