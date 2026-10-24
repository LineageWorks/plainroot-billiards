#include "application.hpp"
#include "lua_models.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/ui/widgets.h>

#include <array>
#include <limits>
#include <string>
#include <vector>

namespace plainroot::billiards {
const plainroot_toolkit_lua_action_definition_v1*
billiards_action_definitions(uint32_t* count);

namespace {

using RouteDefinition = plainroot_toolkit_lua_route_definition_v1;

constexpr uint32_t kHomeDestination = 1;
constexpr uint32_t kLeagueDestination = 2;
constexpr uint32_t kTournamentDestination = 3;
constexpr uint32_t kOpenMatchDestination = 4;
constexpr RouteDefinition kRoutes[]{
    {sizeof(RouteDefinition), "league", sizeof("league") - 1},
    {sizeof(RouteDefinition), "tournament", sizeof("tournament") - 1},
    {sizeof(RouteDefinition), "open_match", sizeof("open_match") - 1},
};

std::string_view translated(std::string_view message) {
  if (message.empty()) return {};
  const std::string source(message);
  const char* result =
      plainroot_i18n_gettext_v1("plainroot-billiards", source.c_str());
  return result == nullptr || result == source.c_str()
             ? message
             : std::string_view(result);
}

}  // namespace

void BilliardsApplication::route_event(void* user_data, const char* route_id,
                                       uint32_t route_id_length) {
  auto* self = static_cast<BilliardsApplication*>(user_data);
  if (self == nullptr || route_id == nullptr) return;
  const std::string_view route(route_id, route_id_length);
  if (route == "league")
    self->activate_view(kLeagueDestination);
  else if (route == "tournament")
    self->activate_view(kTournamentDestination);
  else if (route == "open_match")
    self->activate_view(kOpenMatchDestination);
}

bool BilliardsApplication::create_views(std::string* error) {
  plainroot_toolkit_navigation_host_options_v1 host_options{};
  host_options.struct_size = sizeof(host_options);
  const auto title = translated("Billiards Manager");
  host_options.application_title_utf8 = title.data();
  host_options.application_title_length = static_cast<uint32_t>(title.size());
  if (plainroot_toolkit_navigation_host_create_v1(
          context_, &host_options, &navigation_host_) !=
      PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }
  const auto open_label = translated("Open navigation");
  const auto close_label = translated("Close navigation");
  plainroot_toolkit_navigation_adaptive_options_v1 adaptive{};
  adaptive.struct_size = sizeof(adaptive);
  adaptive.open_navigation_utf8 = open_label.data();
  adaptive.open_navigation_length = static_cast<uint32_t>(open_label.size());
  adaptive.close_navigation_utf8 = close_label.data();
  adaptive.close_navigation_length = static_cast<uint32_t>(close_label.size());
  if (plainroot_toolkit_navigation_host_set_adaptive_v1(
          navigation_host_, &adaptive) != PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  if (!create_page(View::home, "home.ui.lua", error) ||
      !create_page(View::league_setup, "league_setup.ui.lua", error) ||
      !create_page(View::league_matches, "league_matches.ui.lua", error) ||
      !create_page(View::league_standings, "league_standings.ui.lua", error) ||
      !create_page(View::tournament_setup, "tournament_setup.ui.lua", error) ||
      !create_page(View::tournament_bracket, "tournament_bracket.ui.lua",
                   error) ||
      !create_page(View::open_match, "open_match.ui.lua", error))
    return false;

  auto* league_tabs = plainroot_ui_tabs_create_v1(context_, 1.0F);
  auto* tournament_tabs = plainroot_ui_tabs_create_v1(context_, 1.0F);
  if (league_tabs == nullptr || tournament_tabs == nullptr) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  const auto add_tab = [&](plainroot_ui_widget* tabs, View view,
                           const char* title) {
    const auto label = translated(title);
    auto* tab = plainroot_ui_tab_create_v1(
        context_, label.data(), static_cast<uint32_t>(label.size()));
    return tab != nullptr &&
           plainroot_ui_widget_add_child_v1(
               tab, page_widgets_[static_cast<std::size_t>(view)]) ==
               PLAINROOT_UI_RESULT_OK &&
           plainroot_ui_widget_add_child_v1(tabs, tab) ==
               PLAINROOT_UI_RESULT_OK;
  };
  if (!add_tab(league_tabs, View::league_setup, "Setup") ||
      !add_tab(league_tabs, View::league_matches, "Matches") ||
      !add_tab(league_tabs, View::league_standings, "Standings") ||
      !add_tab(tournament_tabs, View::tournament_setup, "Setup") ||
      !add_tab(tournament_tabs, View::tournament_bracket, "Bracket")) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  const auto add_destination = [&](uint32_t id, const char* title,
                                   plainroot_ui_widget* page) {
    const auto label = translated(title);
    return plainroot_toolkit_navigation_host_add_destination_v1(
               navigation_host_, id, label.data(),
               static_cast<uint32_t>(label.size()), page) ==
           PLAINROOT_TOOLKIT_RESULT_OK;
  };
  if (!add_destination(kHomeDestination, "Home",
                       page_widgets_[static_cast<std::size_t>(View::home)]) ||
      !add_destination(kLeagueDestination, "League", league_tabs) ||
      !add_destination(kTournamentDestination, "Tournament", tournament_tabs) ||
      !add_destination(
          kOpenMatchDestination, "Open match",
          page_widgets_[static_cast<std::size_t>(View::open_match)])) {
    if (error != nullptr)
      *error = translated("Unable to add a billiards navigation destination.");
    return false;
  }

  if (plainroot_ui_context_set_root_v1(
          context_, plainroot_toolkit_navigation_host_get_widget_v1(
                        navigation_host_)) != PLAINROOT_UI_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  if (plainroot_toolkit_navigation_host_set_active_v1(
          navigation_host_, kHomeDestination) !=
      PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to select the home view.");
    return false;
  }
  return true;
}

bool BilliardsApplication::create_page(View view, const char* file_name,
                                       std::string* error) {
  auto* page = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 0.0F, 0.0F);
  if (page == nullptr) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  std::vector<TextCollection> initial_collections;
  switch (view) {
    case View::league_setup:
      initial_collections.emplace_back("league_players",
                                       std::initializer_list<std::string_view>{"name", "remove_action"});
      break;
    case View::league_matches:
      initial_collections.emplace_back(
          "league_active_matches",
          std::initializer_list<std::string_view>{"player_a", "score_a",
                                                   "separator", "score_b",
                                                   "player_b", "action_a",
                                                   "action_b"});
      initial_collections.emplace_back(
          "league_completed_matches",
          std::initializer_list<std::string_view>{"player_a", "score_a",
                                                   "separator", "score_b",
                                                   "player_b", "action_a",
                                                   "action_b"});
      break;
    case View::league_standings:
      initial_collections.emplace_back(
          "league_standings",
          std::initializer_list<std::string_view>{
              "rank", "name", "played", "wins", "draws", "losses",
              "rack_difference", "points"});
      break;
    case View::tournament_setup:
      initial_collections.emplace_back(
          "tournament_players",
          std::initializer_list<std::string_view>{"name", "remove_action"});
      break;
    case View::tournament_bracket:
      initial_collections.emplace_back(
          "tournament_active_matches",
          std::initializer_list<std::string_view>{"player_a", "score_a",
                                                   "separator", "score_b",
                                                   "player_b", "action_a",
                                                   "action_b"});
      initial_collections.emplace_back(
          "tournament_completed_matches",
          std::initializer_list<std::string_view>{"player_a", "score_a",
                                                   "separator", "score_b",
                                                   "player_b", "result"});
      initial_collections.emplace_back(
          "tournament_waiting_matches",
          std::initializer_list<std::string_view>{"player_a", "separator",
                                                   "player_b"});
      break;
    case View::home:
    case View::open_match:
    case View::count:
      break;
  }
  std::vector<plainroot_toolkit_lua_model_collection_v1> models;
  models.reserve(initial_collections.size());
  for (auto& collection : initial_collections)
    models.push_back(collection.prepare());

  if (!create_view(view, file_name, page, models.data(),
                   static_cast<uint32_t>(models.size()), error))
    return false;
  page_widgets_[static_cast<std::size_t>(view)] = page;

  return true;
}

bool BilliardsApplication::create_view(
    View view, const char* file_name, plainroot_ui_widget* parent,
    const plainroot_toolkit_lua_model_collection_v1* models,
    uint32_t model_count, std::string* error) {
  const auto path = ui_directory_ / file_name;
  uint32_t action_count = 0;
  const auto* actions = billiards_action_definitions(&action_count);
  plainroot_toolkit_lua_view_options_v1 options{};
  options.struct_size = sizeof(options);
  options.translate = translate_lua_message;
  options.user_data = this;
  options.application = application_;
  options.state_store = state_store_;
  options.action_event = action_event;
  options.action_definitions = actions;
  options.action_definition_count = action_count;
  options.route = BilliardsApplication::route_event;
  options.route_definitions = kRoutes;
  options.route_definition_count =
      static_cast<uint32_t>(std::size(kRoutes));
  options.model_collections = models;
  options.model_collection_count = model_count;
  const auto index = static_cast<std::size_t>(view);
  std::array<char, 512> message{};
  if (plainroot_toolkit_lua_view_create_v1(
          context_, parent, path.c_str(), &options, &views_[index],
          message.data(), message.size()) != PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
    if (error != nullptr) {
      *error = translated("Unable to create a Lua billiards view.");
      error->append(": ");
      error->append(message.data());
      error->append(" (");
      error->append(file_name);
      error->append(")");
    }
    return false;
  }
  if (plainroot_toolkit_lua_view_set_string_changed_v1(
          views_[index], string_changed, this, message.data(),
          message.size()) != PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
      plainroot_toolkit_lua_view_set_number_changed_v1(
          views_[index], number_changed, this, message.data(),
          message.size()) != PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
    if (error != nullptr) {
      *error = translated("Unable to observe billiards form changes.");
      error->append(": ");
      error->append(message.data());
    }
    return false;
  }
  return true;
}

const char* BilliardsApplication::translate_lua_message(
    void*, const char* message, uint32_t message_length,
    const char*, uint32_t, uint32_t* translated_length) {
  if (message == nullptr || translated_length == nullptr) return nullptr;
  try {
    thread_local std::string translated_message;
    if (message_length == 0) {
      translated_message.clear();
      *translated_length = 0;
      return translated_message.c_str();
    }
    const std::string source(message, message_length);
    const char* result =
        plainroot_i18n_gettext_v1("plainroot-billiards", source.c_str());
    translated_message = result == nullptr ? source : result;
    if (translated_message.size() > std::numeric_limits<uint32_t>::max())
      return nullptr;
    *translated_length = static_cast<uint32_t>(translated_message.size());
    return translated_message.c_str();
  } catch (...) {
    return nullptr;
  }
}

void BilliardsApplication::activate_view(uint32_t destination) {
  if (navigation_host_ != nullptr)
    (void)plainroot_toolkit_navigation_host_set_active_v1(navigation_host_,
                                                          destination);
}

}  // namespace plainroot::billiards
