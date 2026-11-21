#pragma once

#include <plainroot/state/state.h>
#include <plainroot/toolkit/toolkit.h>
#include <plainroot/toolkit_lua/toolkit_lua.h>
#include <plainroot/ui/widgets.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "league.hpp"
#include "shortcut_config.hpp"
#include "store.hpp"
#include "tournament.hpp"

namespace plainroot::billiards {

class BilliardsApplication final {
 public:
  BilliardsApplication(Store* league_store, TournamentStore* tournament_store,
                       std::filesystem::path ui_directory,
                       std::string font_path, std::string language_tag,
                       std::filesystem::path shortcut_config_path = {});
  ~BilliardsApplication();
  BilliardsApplication(const BilliardsApplication&) = delete;
  BilliardsApplication& operator=(const BilliardsApplication&) = delete;

  bool initialize(std::string* error);
  int run(std::string* error);

 private:
  enum class View : std::size_t {
    home,
    league_setup,
    league_matches,
    league_standings,
    tournament_setup,
    tournament_bracket,
    open_match,
    count,
  };

  enum class StateKey : std::size_t {
    league_racks,
    league_round,
    league_setup_status,
    league_matches_status,
    league_players_status,
    league_standings_status,
    tournament_racks,
    tournament_round,
    tournament_name,
    tournament_setup_status,
    tournament_bracket_status,
    tournament_players_status,
    tournament_champion,
    open_match_score_a,
    open_match_score_b,
    open_match_status,
    league_has_players,
    league_can_save,
    tournament_has_players,
    tournament_can_save,
    count,
  };

  struct PendingAction;
  struct PendingRefresh;
  struct AppBarActionBinding {
    BilliardsApplication* application = nullptr;
    std::string action_id;
  };

  bool create_ui_context(std::string* error);
  bool create_application(std::string* error);
  bool create_state(std::string* error);
  bool load_saved_data(std::string* error);
  bool create_views(std::string* error);
  bool create_window(std::string* error);
  bool create_application_menu(std::string* error);
  void create_tray_item();
  void minimize_to_tray();
  void restore_from_tray();
  bool initialize_shortcuts(std::string* error);
  bool reload_shortcuts(std::string* error);
  bool apply_shortcut_settings(const internal::ShortcutSettings& settings,
                               std::string* error);
  bool load_application_manifest(std::string* error);
  bool create_view(View view, const char* resource_id,
                   plainroot_ui_widget* parent,
                   const plainroot_toolkit_lua_model_collection_v1* models,
                   uint32_t model_count, std::string* error);
  bool create_page(View view, const char* resource_id, std::string* error);

  static const char* translate_lua_message(
      void* user_data, const char* message, uint32_t message_length,
      const char* context, uint32_t context_length,
      uint32_t* translated_length);
  static void action_event(
      void* user_data, const plainroot_toolkit_lua_action_event_v1* event);
  static void app_bar_action_activated(void* user_data,
                                       plainroot_ui_widget* action);
  static void route_event(void* user_data, const char* route_id,
                          uint32_t route_id_length);
  static void run_pending_action(void* user_data);
  static void destroy_pending_action(void* user_data);
  static void run_pending_refresh(void* user_data);
  static void destroy_pending_refresh(void* user_data);
  static void string_changed(void* user_data, const char* binding_id,
                             uint32_t binding_id_length, const char* value,
                             uint32_t value_length);
  static void number_changed(void* user_data, const char* binding_id,
                             uint32_t binding_id_length, double value);
  static void help_shortcut_activated(
      void* user_data, plainroot_toolkit_application* application,
      plainroot_toolkit_window* window, const char* action_id);
  static void about_shortcut_activated(
      void* user_data, plainroot_toolkit_application* application,
      plainroot_toolkit_window* window, const char* action_id);
  static void reload_shortcuts_activated(
      void* user_data, plainroot_toolkit_application* application,
      plainroot_toolkit_window* window, const char* action_id);
  static void quit_shortcut_activated(
      void* user_data, plainroot_toolkit_application* application,
      plainroot_toolkit_window* window, const char* action_id);

  void execute_action(std::string_view action, uint64_t id, bool flag);
  void on_string_changed(std::string_view binding_id,
                         std::string_view value);
  void on_number_changed(std::string_view binding_id, double value);
  void queue_refresh(uint32_t flags);
  void refresh_after_input(uint32_t flags);

  void update_all_views();
  void update_player_collections();
  void update_league_players();
  void update_tournament_players();
  void update_league_matches();
  void update_standings();
  void update_tournament_matches();
  bool refresh_league_data(std::string* error);
  bool refresh_tournament_data(std::string* error);

  void generate_league_schedule();
  void save_league_setup();
  void add_league_player();
  void save_tournament_setup();
  void add_tournament_player();
  void generate_tournament_bracket();
  void add_open_match_rack(bool player_a);
  void reset_open_match();
  void add_rack(bool tournament, uint64_t match_id, bool player_a);
  void remove_player(bool tournament, uint64_t player_id);
  void clear_players(bool tournament);
  bool validate_roster(const std::vector<std::string>& names,
                       bool tournament, std::string* status) const;

  bool set_state_text(StateKey key, std::string_view value);
  bool set_state_number(StateKey key, double value);
  bool set_state_booleans(StateKey first_key, bool first_value,
                          StateKey second_key, bool second_value);
  bool get_state_text(StateKey key, std::string* value) const;
  bool get_state_number(StateKey key, double* value) const;
  bool reset_view_form(View view);
  bool reset_view_validation(View view);
  bool accept_view_form(View view);
  bool validate_view(View view);
  bool validate_view_field(View view, std::string_view binding,
                           StateKey error_status);
  bool get_view_text(View view, std::string_view binding,
                     std::string* value) const;
  bool set_view_text(View view, std::string_view binding,
                     std::string_view value);
  void set_status(StateKey key, std::string_view value);
  void set_storage_error(StateKey key, const std::string& detail);
  void activate_view(uint32_t destination);
  void show_about_dialog();
  void show_help_dialog(plainroot_toolkit_window* window);

  Store* league_store_ = nullptr;
  TournamentStore* tournament_store_ = nullptr;
  std::filesystem::path ui_directory_;
  std::filesystem::path shortcut_config_path_;
  std::string font_path_;
  std::string language_tag_;
  plainroot_toolkit_lua_application_manifest* manifest_ = nullptr;
  std::unordered_map<std::string, std::filesystem::path> view_paths_;
  std::vector<plainroot_toolkit_lua_route_definition_v1> route_definitions_;
  std::string application_id_;
  std::string window_title_;
  plainroot_toolkit_tray_item* tray_item_ = nullptr;
  plainroot_ui_widget* minimize_item_ = nullptr;
  uint32_t restored_width_ = 0;
  uint32_t restored_height_ = 0;
  std::string initial_route_;

  plainroot_toolkit_application* application_ = nullptr;
  plainroot_ui_context* context_ = nullptr;
  plainroot_toolkit_navigation_host* navigation_host_ = nullptr;
  plainroot_toolkit_window* window_ = nullptr;
  plainroot_state_store* state_store_ = nullptr;
  std::array<plainroot_state_key_v1,
             static_cast<std::size_t>(StateKey::count)>
      state_keys_{};
  std::array<plainroot_ui_widget*, static_cast<std::size_t>(View::count)>
      page_widgets_{};
  std::array<plainroot_toolkit_lua_view*,
             static_cast<std::size_t>(View::count)>
      views_{};
  std::vector<std::pair<std::string, uint32_t>> route_destination_ids_;
  std::vector<AppBarActionBinding> app_bar_action_bindings_;
  plainroot_ui_widget* about_dialog_ = nullptr;
  internal::ShortcutSettings active_shortcuts_;

  std::vector<std::string> league_players_;
  std::vector<std::string> tournament_players_;
  LeagueSettings league_settings_;
  std::vector<Player> league_player_records_;
  std::vector<Match> league_matches_;
  std::vector<Standing> league_standings_;
  TournamentSettings tournament_settings_;
  std::vector<TournamentPlayer> tournament_player_records_;
  std::vector<TournamentMatch> tournament_matches_;
  uint32_t league_round_count_ = 0;
  uint32_t tournament_round_count_ = 0;
  uint64_t open_match_score_a_ = 0;
  uint64_t open_match_score_b_ = 0;
  bool league_setup_dirty_ = false;
  bool tournament_setup_dirty_ = false;
  bool refresh_pending_ = false;
  uint32_t pending_refresh_flags_ = 0;
};

}  // namespace plainroot::billiards
