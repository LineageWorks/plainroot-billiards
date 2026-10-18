#include "league_ui.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/toolkit/toolkit.h>
#include <plainroot/ui/theme.h>

#include <string_view>

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

constexpr std::uint32_t kHomeDestination = 1;
constexpr std::uint32_t kLeagueDestination = 2;
constexpr std::uint32_t kTournamentDestination = 3;

std::uint32_t length(const char* text) {
  return static_cast<std::uint32_t>(std::string_view(text).size());
}

void set_error(std::string* error, const char* message) {
  if (error != nullptr) *error = _(message);
}

}  // namespace

LeagueUi::~LeagueUi() {
  if (navigation_host_ != nullptr)
    plainroot_toolkit_navigation_host_destroy(navigation_host_);
  if (context_ != nullptr) plainroot_ui_context_destroy(context_);
}

bool LeagueUi::initialize(const std::string& font_path,
                          const char* language_tag, Store* store,
                          TournamentStore* tournament_store,
                          std::string* error) {
  store_ = store;
  tournament_store_ = tournament_store;
  plainroot_ui_theme_v4 theme{};
  theme.struct_size = sizeof(theme);
  if (plainroot_ui_theme_default_v4(PLAINROOT_UI_THEME_DARK, &theme) !=
      PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to load the default UI theme.");
    return false;
  }
  plainroot_ui_context_options_v1 base{};
  base.struct_size = sizeof(base);
  base.text_direction =
      plainroot_i18n_get_layout_direction_for_tag_v1(language_tag) ==
              PLAINROOT_I18N_LAYOUT_DIRECTION_RTL
          ? PLAINROOT_UI_TEXT_RTL
          : PLAINROOT_UI_TEXT_LTR;
  base.language = language_tag;
  plainroot_ui_context_options_v2 v2{};
  v2.struct_size = sizeof(v2);
  v2.base = base;
  plainroot_ui_context_options_v3 v3{};
  v3.struct_size = sizeof(v3);
  v3.base = v2;
  v3.theme = &theme.base.base;
  plainroot_ui_context_options_v4 v4{};
  v4.struct_size = sizeof(v4);
  v4.base = v3;
  v4.theme = &theme.base;
  plainroot_toolkit_font_resolver_options_v1 font_options{};
  font_options.struct_size = sizeof(font_options);
  font_options.language = language_tag;
  font_options.font_file_utf8 = font_path.empty() ? nullptr : font_path.c_str();
  auto* fonts = plainroot_toolkit_font_set_create_v1(&font_options);
  if (fonts == nullptr) {
    set_error(error, "Unable to resolve system fonts for the active language.");
    return false;
  }
  plainroot_ui_context_options_v5 v5{};
  v5.struct_size = sizeof(v5);
  v5.base = v4;
  v5.theme = &theme;
  context_ = plainroot_toolkit_ui_context_create_with_fonts_v1(fonts, &v5);
  plainroot_toolkit_font_set_destroy(fonts);
  if (context_ == nullptr) {
    set_error(error, "Unable to create the billiards manager interface.");
    return false;
  }
  return build(error);
}

bool LeagueUi::append(plainroot_ui_widget* parent, plainroot_ui_widget* child,
                      std::string* error) {
  if (parent != nullptr && child != nullptr &&
      plainroot_ui_widget_add_child_v1(parent, child) == PLAINROOT_UI_RESULT_OK)
    return true;
  set_error(error, "Unable to assemble the league view.");
  return false;
}

bool LeagueUi::add_label(plainroot_ui_widget* parent, const char* text,
                         std::uint32_t color_role, std::string* error,
                         std::uint32_t typography) {
  auto* label = plainroot_ui_label_create_v1(
      context_, text, length(text), color_role, 0.0F);
  if (label == nullptr ||
      plainroot_ui_label_set_typography_v1(label, typography) !=
          PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to assemble the league view.");
    return false;
  }
  return append(parent, label, error);
}

plainroot_ui_widget* LeagueUi::create_tab_page(plainroot_ui_widget* tab,
                                               std::string* error) {
  auto* padding =
      plainroot_ui_padding_create_v1(context_, 0, 12, 0, 12, 0.0F);
  auto* content = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 16.0F, 0.0F);
  if (!append(tab, padding, error) ||
      !append(padding, content, error))
    return nullptr;
  return content;
}

bool LeagueUi::build(std::string* error) {
  plainroot_toolkit_navigation_host_options_v1 host_options{};
  host_options.struct_size = sizeof(host_options);
  host_options.application_title_utf8 = _("Billiards Manager");
  host_options.application_title_length = length(host_options.application_title_utf8);
  if (plainroot_toolkit_navigation_host_create_v1(
          context_, &host_options, &navigation_host_) !=
      PLAINROOT_TOOLKIT_RESULT_OK) {
    set_error(error, "Unable to assemble the league view.");
    return false;
  }
  plainroot_toolkit_navigation_adaptive_options_v1 adaptive{};
  adaptive.struct_size = sizeof(adaptive);
  adaptive.open_navigation_utf8 = _("Open navigation");
  adaptive.open_navigation_length = length(adaptive.open_navigation_utf8);
  adaptive.close_navigation_utf8 = _("Close navigation");
  adaptive.close_navigation_length = length(adaptive.close_navigation_utf8);
  if (plainroot_toolkit_navigation_host_set_adaptive_v1(
          navigation_host_, &adaptive) != PLAINROOT_TOOLKIT_RESULT_OK) {
    set_error(error, "Unable to assemble the league view.");
    return false;
  }

  auto* home_page = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 20.0F, 0.0F);
  if (home_page == nullptr ||
      !add_label(home_page, _("Choose a game mode"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_HEADLINE_LARGE) ||
      !add_label(home_page, _("Leagues and tournaments, in one place."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error,
                 PLAINROOT_UI_LABEL_BODY_MEDIUM))
    return false;
  auto* choices = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 16.0F, 0.0F);
  auto* league_choice = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_FILLED, 1.0F);
  auto* tournament_choice = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_FILLED, 1.0F);
  if (!append(home_page, choices, error) ||
      !append(choices, league_choice, error) ||
      !append(choices, tournament_choice, error) ||
      !add_label(league_choice, _("League"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error, PLAINROOT_UI_LABEL_TITLE_LARGE) ||
      !add_label(league_choice, _("Schedule and standings."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error,
                 PLAINROOT_UI_LABEL_BODY_SMALL) ||
      !add_label(tournament_choice, _("Tournament"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_TITLE_LARGE) ||
      !add_label(tournament_choice, _("Knockout bracket."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error,
                 PLAINROOT_UI_LABEL_BODY_SMALL))
    return false;
  auto* league_button = plainroot_ui_button_create_v1(
      context_, _("Open league"), length(_("Open league")), 0.0F,
      on_open_league, this);
  auto* tournament_button = plainroot_ui_button_create_v1(
      context_, _("Open tournament"), length(_("Open tournament")), 0.0F,
      on_open_tournament, this);
  if (plainroot_ui_button_set_style_v1(
          league_button, PLAINROOT_UI_BUTTON_STYLE_FILLED_TONAL) !=
          PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_button_set_style_v1(
          tournament_button, PLAINROOT_UI_BUTTON_STYLE_FILLED_TONAL) !=
          PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to assemble the league view.");
    return false;
  }
  if (!append(league_choice, league_button, error) ||
      !append(tournament_choice, tournament_button, error))
    return false;

  auto* league_page = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 12.0F, 0.0F);
  auto* tournament_page = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 12.0F, 0.0F);
  if (league_page == nullptr || tournament_page == nullptr) return false;
  league_tabs_ = plainroot_ui_tabs_create_v1(context_, 1.0F);
  auto* setup_tab =
      plainroot_ui_tab_create_v1(context_, _("Setup"), length(_("Setup")));
  auto* matches_tab =
      plainroot_ui_tab_create_v1(context_, _("Matches"), length(_("Matches")));
  auto* standings_tab = plainroot_ui_tab_create_v1(context_, _("Standings"),
                                                   length(_("Standings")));
  if (!append(league_page, league_tabs_, error) ||
      !append(league_tabs_, setup_tab, error) ||
      !append(league_tabs_, matches_tab, error) ||
      !append(league_tabs_, standings_tab, error))
    return false;

  auto* setup_page = create_tab_page(setup_tab, error);
  auto* matches_page = create_tab_page(matches_tab, error);
  auto* standings_page = create_tab_page(standings_tab, error);
  if (setup_page == nullptr || matches_page == nullptr ||
      standings_page == nullptr || !build_setup_page(setup_page, error) ||
      !build_matches_page(matches_page, error) ||
      !build_standings_page(standings_page, error))
    return false;
  if (!tournament_ui_.build(context_, tournament_store_, tournament_page,
                            error))
    return false;

  const auto add_destination = [this, error](std::uint32_t id,
                                             const char* label,
                                             plainroot_ui_widget* page) {
    if (plainroot_toolkit_navigation_host_add_destination_v1(
            navigation_host_, id, label, length(label), page) ==
        PLAINROOT_TOOLKIT_RESULT_OK)
      return true;
    set_error(error, "Unable to assemble the league view.");
    return false;
  };
  if (!add_destination(kHomeDestination, _("Home"), home_page) ||
      !add_destination(kLeagueDestination, _("League"), league_page) ||
      !add_destination(kTournamentDestination, _("Tournament"),
                       tournament_page))
    return false;

  status_ = plainroot_ui_label_create_v1(
      context_, _("Ready"), length(_("Ready")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  auto* root = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 0.0F, 1.0F);
  if (!append(root, plainroot_toolkit_navigation_host_get_widget_v1(
                        navigation_host_),
              error) ||
      !append(root, status_, error))
    return false;
  if (plainroot_ui_context_set_root_v1(context_, root) !=
      PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to set the billiards manager view as window content.");
    return false;
  }
  if (!load_league_setup(error)) return false;
  refresh_views();
  return true;
}

void LeagueUi::on_open_league(void* data, plainroot_ui_widget*) {
  auto* self = static_cast<LeagueUi*>(data);
  (void)plainroot_toolkit_navigation_host_set_active_v1(
      self->navigation_host_, kLeagueDestination);
}

void LeagueUi::on_open_tournament(void* data, plainroot_ui_widget*) {
  auto* self = static_cast<LeagueUi*>(data);
  (void)plainroot_toolkit_navigation_host_set_active_v1(
      self->navigation_host_, kTournamentDestination);
}

bool LeagueUi::load_league_setup(std::string* error) {
  LeagueSettings settings;
  std::vector<Player> players;
  if (!store_->load_settings(&settings, error) ||
      !store_->load_players(&players, error))
    return false;
  racks_per_match_ = settings.racks_per_match;
  if (plainroot_ui_number_stepper_set_value_v1(racks_per_match_selector_,
                                               racks_per_match_) !=
      PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to load the saved league settings.");
    return false;
  }
  std::vector<std::string> roster_names;
  roster_names.reserve(players.size());
  for (const auto& player : players) {
    roster_names.push_back(player.name);
  }
  if (!roster_.set_names(roster_names, error)) {
    set_error(error, "Unable to load the saved player list.");
    return false;
  }
  setup_dirty_ = false;
  return true;
}

}  // namespace plainroot::billiards
