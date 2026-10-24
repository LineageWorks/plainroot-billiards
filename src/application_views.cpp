#include "application.hpp"
#include "lua_models.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/ui/widgets.h>

#include <array>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace plainroot::billiards {
const plainroot_toolkit_lua_action_definition_v1*
billiards_action_definitions(uint32_t* count);

namespace {

bool resolve_file_within_root(const std::filesystem::path& root,
                              std::string_view relative_utf8,
                              std::filesystem::path* resolved) {
  if (resolved == nullptr || relative_utf8.empty() ||
      relative_utf8.size() > 4096)
    return false;
  const std::filesystem::path relative{std::string(relative_utf8)};
  if (relative.is_absolute()) return false;
  std::error_code filesystem_error;
  const auto canonical_root = std::filesystem::canonical(root, filesystem_error);
  if (filesystem_error) return false;
  const auto candidate =
      std::filesystem::canonical(canonical_root / relative, filesystem_error);
  if (filesystem_error || !std::filesystem::is_regular_file(candidate))
    return false;
  const auto within_root = candidate.lexically_relative(canonical_root);
  if (within_root.empty() || within_root.is_absolute() ||
      *within_root.begin() == "..")
    return false;
  *resolved = candidate;
  return true;
}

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
  const auto destination = std::find_if(
      self->route_destination_ids_.begin(),
      self->route_destination_ids_.end(),
      [route](const auto& entry) { return entry.first == route; });
  if (destination != self->route_destination_ids_.end())
    self->activate_view(destination->second);
}

bool BilliardsApplication::load_application_manifest(std::string* error) {
  if (manifest_ != nullptr) return true;
  constexpr std::string_view capability_ids[]{
      "commands.dispatch", "dialogs.present", "forms.validate",
      "models.read",      "state.read",      "state.write",
      "storage.local.read", "storage.local.write",
  };
  std::array<plainroot_toolkit_lua_capability_definition_v1,
             std::size(capability_ids)>
      capabilities{};
  for (std::size_t index = 0; index < capabilities.size(); ++index) {
    capabilities[index].struct_size = sizeof(capabilities[index]);
    capabilities[index].id_utf8 = capability_ids[index].data();
    capabilities[index].id_length =
        static_cast<uint32_t>(capability_ids[index].size());
  }

  std::error_code filesystem_error;
  const auto root = std::filesystem::canonical(ui_directory_, filesystem_error);
  if (filesystem_error) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }
  std::filesystem::path manifest_path;
  if (!resolve_file_within_root(root, "application.lua", &manifest_path)) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  plainroot_toolkit_lua_application_manifest_options_v1 options{};
  options.struct_size = sizeof(options);
  options.translate = translate_lua_message;
  options.user_data = this;
  options.capabilities = capabilities.data();
  options.capability_count = static_cast<uint32_t>(capabilities.size());
  std::array<char, 1024> message{};
  if (plainroot_toolkit_lua_application_manifest_load_v1(
          manifest_path.c_str(), &options, &manifest_, message.data(),
          message.size()) != PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
    if (error != nullptr) {
      *error = translated("Unable to assemble the billiards interface.");
      if (message[0] != '\0') {
        error->append(": ");
        error->append(message.data());
      }
    }
    return false;
  }

  plainroot_toolkit_lua_manifest_identity_v1 identity{};
  identity.struct_size = sizeof(identity);
  plainroot_toolkit_lua_manifest_window_v1 window{};
  window.struct_size = sizeof(window);
  if (plainroot_toolkit_lua_application_manifest_get_identity_v1(
          manifest_, &identity) != PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
      plainroot_toolkit_lua_application_manifest_window_count_v1(manifest_) !=
          1 ||
      plainroot_toolkit_lua_application_manifest_get_window_v1(
          manifest_, 0, &window) != PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
      identity.id_utf8 == nullptr || window.title_utf8 == nullptr ||
      window.initial_route_utf8 == nullptr) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }
  application_id_.assign(identity.id_utf8, identity.id_length);
  window_title_.assign(window.title_utf8, window.title_length);
  initial_route_.assign(window.initial_route_utf8,
                        window.initial_route_length);

  const auto resource_count =
      plainroot_toolkit_lua_application_manifest_resource_count_v1(manifest_);
  view_paths_.clear();
  view_paths_.reserve(resource_count);
  for (uint32_t index = 0; index < resource_count; ++index) {
    plainroot_toolkit_lua_manifest_resource_v1 resource{};
    resource.struct_size = sizeof(resource);
    if (plainroot_toolkit_lua_application_manifest_get_resource_v1(
            manifest_, index, &resource) !=
            PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
        resource.resource_type !=
            PLAINROOT_TOOLKIT_LUA_MANIFEST_RESOURCE_VIEW ||
        resource.id_utf8 == nullptr || resource.path_utf8 == nullptr) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }
    const std::string resource_id(resource.id_utf8, resource.id_length);
    std::filesystem::path resolved;
    if (!resolve_file_within_root(
            root,
            std::string_view(resource.path_utf8, resource.path_length),
            &resolved) ||
        !view_paths_.emplace(resource_id, std::move(resolved)).second) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }
  }

  const auto route_count =
      plainroot_toolkit_lua_application_manifest_route_count_v1(manifest_);
  route_definitions_.clear();
  route_definitions_.reserve(route_count);
  for (uint32_t index = 0; index < route_count; ++index) {
    plainroot_toolkit_lua_manifest_route_v1 source{};
    source.struct_size = sizeof(source);
    if (plainroot_toolkit_lua_application_manifest_get_route_v1(
            manifest_, index, &source) != PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }
    plainroot_toolkit_lua_route_definition_v1 route{};
    route.struct_size = sizeof(route);
    route.route_id_utf8 = source.id_utf8;
    route.route_id_length = source.id_length;
    route_definitions_.push_back(route);
  }
  return true;
}

bool BilliardsApplication::create_views(std::string* error) {
  if (!load_application_manifest(error)) return false;

  uint32_t action_count = 0;
  const auto* actions = billiards_action_definitions(&action_count);
  plainroot_toolkit_lua_view_options_v1 validation_options{};
  validation_options.struct_size = sizeof(validation_options);
  validation_options.translate = translate_lua_message;
  validation_options.user_data = this;
  validation_options.application = application_;
  validation_options.state_store = state_store_;
  validation_options.action_event = action_event;
  validation_options.action_definitions = actions;
  validation_options.action_definition_count = action_count;
  validation_options.route = route_event;

  std::vector<plainroot_toolkit_lua_manifest_view_source_v1> sources;
  sources.reserve(view_paths_.size());
  for (const auto& [resource_id, path] : view_paths_) {
    plainroot_toolkit_lua_manifest_view_source_v1 source{};
    source.struct_size = sizeof(source);
    source.resource_id_utf8 = resource_id.data();
    source.resource_id_length = static_cast<uint32_t>(resource_id.size());
    source.resolved_path_utf8 = path.c_str();
    source.view_options = &validation_options;
    sources.push_back(source);
  }
  std::array<char, 1024> validation_error{};
  if (plainroot_toolkit_lua_application_manifest_validate_views_v1(
          manifest_, context_, sources.data(),
          static_cast<uint32_t>(sources.size()), validation_error.data(),
          validation_error.size()) != PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
    if (error != nullptr) {
      *error = translated("Unable to assemble the billiards interface.");
      if (validation_error[0] != '\0') {
        error->append(": ");
        error->append(validation_error.data());
      }
    }
    return false;
  }

  if (!create_page(View::home, "home", error) ||
      !create_page(View::league_setup, "league_setup", error) ||
      !create_page(View::league_matches, "league_matches", error) ||
      !create_page(View::league_standings, "league_standings", error) ||
      !create_page(View::tournament_setup, "tournament_setup", error) ||
      !create_page(View::tournament_bracket, "tournament_bracket", error) ||
      !create_page(View::open_match, "open_match", error))
    return false;

  const auto home_index = static_cast<std::size_t>(View::home);
  for (uint32_t index = 0;
       index < plainroot_toolkit_lua_view_dialog_fragment_count_v1(
                   views_[home_index]);
       ++index) {
    plainroot_toolkit_lua_dialog_fragment_v1 fragment{};
    fragment.struct_size = sizeof(fragment);
    if (plainroot_toolkit_lua_view_get_dialog_fragment_v1(
            views_[home_index], index, &fragment) !=
        PLAINROOT_TOOLKIT_LUA_RESULT_OK)
      continue;
    if (fragment.id_utf8 != nullptr && fragment.widget != nullptr &&
        std::string_view(fragment.id_utf8, fragment.id_length) == "about")
      about_dialog_ = fragment.widget;
  }
  if (about_dialog_ == nullptr) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  plainroot_toolkit_lua_navigation_manifest_v1 manifest{};
  manifest.struct_size = sizeof(manifest);
  if (plainroot_toolkit_lua_view_get_navigation_v1(
          views_[static_cast<std::size_t>(View::home)], &manifest) !=
          PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
      manifest.destination_count == 0) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  plainroot_toolkit_navigation_host_options_v1 host_options{};
  host_options.struct_size = sizeof(host_options);
  host_options.application_title_utf8 = window_title_.data();
  host_options.application_title_length =
      static_cast<uint32_t>(window_title_.size());
  if (plainroot_toolkit_navigation_host_create_v1(
          context_, &host_options, &navigation_host_) !=
      PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  plainroot_toolkit_navigation_adaptive_options_v1 adaptive{};
  adaptive.struct_size = sizeof(adaptive);
  adaptive.open_navigation_utf8 = manifest.open_navigation_utf8;
  adaptive.open_navigation_length = manifest.open_navigation_length;
  adaptive.close_navigation_utf8 = manifest.close_navigation_utf8;
  adaptive.close_navigation_length = manifest.close_navigation_length;
  if (plainroot_toolkit_navigation_host_set_adaptive_v1(
          navigation_host_, &adaptive) != PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  const std::pair<std::string_view, View> pages[]{
      {"home", View::home},
      {"league_setup", View::league_setup},
      {"league_matches", View::league_matches},
      {"league_standings", View::league_standings},
      {"tournament_setup", View::tournament_setup},
      {"tournament_bracket", View::tournament_bracket},
      {"open_match", View::open_match},
  };
  const auto find_page = [&](std::string_view page_id) -> plainroot_ui_widget* {
    const auto found = std::find_if(
        std::begin(pages), std::end(pages),
        [page_id](const auto& item) { return item.first == page_id; });
    return found == std::end(pages)
               ? nullptr
               : page_widgets_[static_cast<std::size_t>(found->second)];
  };

  route_destination_ids_.clear();
  route_destination_ids_.reserve(manifest.destination_count);
  uint32_t start_destination_id = 0;
  for (uint32_t index = 0; index < manifest.destination_count; ++index) {
    plainroot_toolkit_lua_navigation_destination_v1 destination{};
    destination.struct_size = sizeof(destination);
    if (plainroot_toolkit_lua_view_get_navigation_destination_v1(
            views_[static_cast<std::size_t>(View::home)], index,
            &destination) != PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }

    plainroot_ui_widget* content = nullptr;
    if (destination.tab_count == 0) {
      const std::string_view page_id(destination.page_id_utf8,
                                     destination.page_id_length);
      content = find_page(page_id);
    } else {
      content = plainroot_ui_tabs_create_v1(context_, 1.0F);
      if (content != nullptr) {
        for (uint32_t tab_index = 0; tab_index < destination.tab_count;
             ++tab_index) {
          plainroot_toolkit_lua_navigation_tab_v1 tab{};
          tab.struct_size = sizeof(tab);
          if (plainroot_toolkit_lua_view_get_navigation_tab_v1(
                  views_[static_cast<std::size_t>(View::home)], index,
                  tab_index, &tab) != PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
            content = nullptr;
            break;
          }
          auto* page = find_page(
              std::string_view(tab.page_id_utf8, tab.page_id_length));
          auto* tab_widget = plainroot_ui_tab_create_v1(
              context_, tab.label_utf8, tab.label_length);
          if (page == nullptr || tab_widget == nullptr ||
              plainroot_ui_widget_add_child_v1(tab_widget, page) !=
                  PLAINROOT_UI_RESULT_OK ||
              plainroot_ui_widget_add_child_v1(content, tab_widget) !=
                  PLAINROOT_UI_RESULT_OK) {
            content = nullptr;
            break;
          }
        }
      }
    }

    if (content == nullptr ||
        plainroot_toolkit_navigation_host_add_destination_v2(
            navigation_host_, destination.destination_id,
            destination.label_utf8, destination.label_length,
            destination.icon, content) != PLAINROOT_TOOLKIT_RESULT_OK) {
      if (error != nullptr)
        *error = translated("Unable to add a billiards navigation destination.");
      return false;
    }
    route_destination_ids_.emplace_back(
        std::string(destination.route_id_utf8, destination.route_id_length),
        destination.destination_id);
    if (initial_route_.size() == destination.route_id_length &&
        std::string_view(initial_route_) ==
            std::string_view(destination.route_id_utf8,
                             destination.route_id_length))
      start_destination_id = destination.destination_id;
  }

  if (start_destination_id == 0) {
    if (error != nullptr)
      *error = translated("Unable to select the home view.");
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
          navigation_host_, start_destination_id) !=
      PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to select the home view.");
    return false;
  }

  app_bar_action_bindings_.clear();
  app_bar_action_bindings_.reserve(manifest.action_count);
  std::vector<std::vector<plainroot_toolkit_app_bar_action_v2>>
      destination_actions(manifest.destination_count);
  std::optional<plainroot_toolkit_app_bar_action_v2> global_action;
  uint32_t registered_action_count = 0;
  const auto* registered_actions =
      billiards_action_definitions(&registered_action_count);
  for (uint32_t index = 0; index < manifest.action_count; ++index) {
    plainroot_toolkit_lua_navigation_action_v1 declared{};
    declared.struct_size = sizeof(declared);
    if (plainroot_toolkit_lua_view_get_navigation_action_v1(
            views_[home_index], index, &declared) !=
            PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
        declared.action_id_utf8 == nullptr || declared.label_utf8 == nullptr) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }
    const std::string_view action_id(declared.action_id_utf8,
                                     declared.action_id_length);
    const bool registered = registered_actions != nullptr && std::any_of(
        registered_actions, registered_actions + registered_action_count,
        [action_id](const auto& definition) {
          return definition.action_id_utf8 != nullptr &&
                 std::string_view(definition.action_id_utf8,
                                  definition.action_id_length) == action_id;
        });
    if (!registered) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }

    app_bar_action_bindings_.push_back(
        {this, std::string(action_id)});
    auto& binding = app_bar_action_bindings_.back();
    plainroot_toolkit_app_bar_action_v2 descriptor{};
    descriptor.struct_size = sizeof(descriptor);
    descriptor.action_id = index + 1;
    descriptor.icon = declared.icon;
    descriptor.accessible_name_utf8 = declared.label_utf8;
    descriptor.accessible_name_length = declared.label_length;
    descriptor.enabled = 1;
    descriptor.activated = app_bar_action_activated;
    descriptor.user_data = &binding;

    if (declared.destination_route_length == 0) {
      global_action = descriptor;
      continue;
    }
    const std::string_view route(declared.destination_route_utf8,
                                 declared.destination_route_length);
    const auto destination = std::find_if(
        route_destination_ids_.begin(), route_destination_ids_.end(),
        [route](const auto& item) { return item.first == route; });
    if (destination == route_destination_ids_.end()) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }
    const auto destination_index = static_cast<std::size_t>(
        destination - route_destination_ids_.begin());
    destination_actions[destination_index].push_back(descriptor);
  }
  if (plainroot_toolkit_navigation_host_set_global_action_v2(
          navigation_host_, global_action ? &*global_action : nullptr) !=
      PLAINROOT_TOOLKIT_RESULT_OK) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }
  for (size_t index = 0; index < destination_actions.size(); ++index) {
    auto& actions_for_destination = destination_actions[index];
    if (actions_for_destination.empty()) continue;
    if (plainroot_toolkit_navigation_host_set_destination_actions_v2(
            navigation_host_, route_destination_ids_[index].second,
            actions_for_destination.data(),
            static_cast<uint32_t>(actions_for_destination.size())) !=
        PLAINROOT_TOOLKIT_RESULT_OK) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }
  }
  return true;
}

bool BilliardsApplication::create_page(View view, const char* resource_id,
                                       std::string* error) {
  auto* page = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 0.0F, 0.0F);
  if (page == nullptr) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }

  (void)view;
  std::vector<TextCollection> initial_collections;
  const auto model_count =
      plainroot_toolkit_lua_application_manifest_model_count_v1(manifest_);
  initial_collections.reserve(model_count);
  for (uint32_t index = 0; index < model_count; ++index) {
    plainroot_toolkit_lua_manifest_model_v1 model{};
    model.struct_size = sizeof(model);
    if (plainroot_toolkit_lua_application_manifest_get_model_v1(
            manifest_, index, &model) != PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
        model.id_utf8 == nullptr) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }
    initial_collections.emplace_back(
        manifest_, std::string_view(model.id_utf8, model.id_length));
    if (!initial_collections.back().valid()) {
      if (error != nullptr)
        *error = translated("Unable to assemble the billiards interface.");
      return false;
    }
  }
  std::vector<plainroot_toolkit_lua_model_collection_v1> models;
  models.reserve(initial_collections.size());
  for (auto& collection : initial_collections)
    models.push_back(collection.prepare());

  if (!create_view(view, resource_id, page, models.data(),
                   static_cast<uint32_t>(models.size()), error))
    return false;
  page_widgets_[static_cast<std::size_t>(view)] = page;

  return true;
}

bool BilliardsApplication::create_view(
    View view, const char* resource_id, plainroot_ui_widget* parent,
    const plainroot_toolkit_lua_model_collection_v1* models,
    uint32_t model_count, std::string* error) {
  const auto path_iterator = view_paths_.find(resource_id);
  if (path_iterator == view_paths_.end()) {
    if (error != nullptr)
      *error = translated("Unable to assemble the billiards interface.");
    return false;
  }
  const auto& path = path_iterator->second;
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
  options.route_definitions = route_definitions_.data();
  options.route_definition_count =
      static_cast<uint32_t>(route_definitions_.size());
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
      error->append(resource_id);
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
    const char* context, uint32_t context_length,
    uint32_t* translated_length) {
  if (message == nullptr || translated_length == nullptr) return nullptr;
  try {
    thread_local std::string translated_message;
    if (message_length == 0) {
      translated_message.clear();
      *translated_length = 0;
      return translated_message.c_str();
    }
    const std::string source(message, message_length);
    const char* result = context != nullptr && context_length != 0
        ? plainroot_i18n_pgettext_v1(
              "plainroot-billiards",
              std::string(context, context_length).c_str(), source.c_str())
        : plainroot_i18n_gettext_v1("plainroot-billiards", source.c_str());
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

void BilliardsApplication::app_bar_action_activated(
    void* user_data, plainroot_ui_widget*) {
  auto* binding = static_cast<AppBarActionBinding*>(user_data);
  if (binding == nullptr || binding->application == nullptr) return;
  const plainroot_toolkit_lua_action_event_v1 event{
      sizeof(plainroot_toolkit_lua_action_event_v1),
      binding->action_id.data(),
      static_cast<uint32_t>(binding->action_id.size()), nullptr, 0};
  action_event(binding->application, &event);
}

}  // namespace plainroot::billiards
