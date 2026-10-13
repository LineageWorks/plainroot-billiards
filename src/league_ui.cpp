#include "league_ui.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/ui/theme.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)
#define _F(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

std::uint32_t length(const char* text) {
  return static_cast<std::uint32_t>(std::string_view(text).size());
}

void set_error(std::string* error, const char* message) {
  if (error != nullptr) *error = _(message);
}

void set_error_with_argument(std::string* error, const char* format,
                             const std::string& argument) {
  if (error == nullptr) return;
  const auto* localized_format = _F(format);
  const int size =
      std::snprintf(nullptr, 0, localized_format, argument.c_str());
  if (size < 0) {
    *error = localized_format;
    return;
  }
  std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
  std::snprintf(buffer.data(), buffer.size(), localized_format,
                argument.c_str());
  error->assign(buffer.data(), static_cast<std::size_t>(size));
}

}  // namespace

LeagueUi::~LeagueUi() {
  if (context_ != nullptr) plainroot_ui_context_destroy(context_);
}

bool LeagueUi::initialize(const std::string& font_path,
                          const char* language_tag, Store* store,
                          TournamentStore* tournament_store,
                          std::string* error) {
  store_ = store;
  tournament_store_ = tournament_store;
  std::ifstream font(font_path, std::ios::binary);
  if (!font) {
    set_error_with_argument(error, "Unable to open UI font: %s", font_path);
    return false;
  }
  font_data_.assign(std::istreambuf_iterator<char>(font),
                    std::istreambuf_iterator<char>());
  if (font_data_.empty()) {
    set_error(error, "The UI font file is empty.");
    return false;
  }

  plainroot_ui_theme_v3 theme{};
  theme.struct_size = sizeof(theme);
  if (plainroot_ui_theme_default_v3(PLAINROOT_UI_THEME_DARK, &theme) !=
      PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to load the default UI theme.");
    return false;
  }
  plainroot_ui_context_options_v1 base{};
  base.struct_size = sizeof(base);
  base.font_data = font_data_.data();
  base.font_data_size = font_data_.size();
  const std::string_view tag = language_tag == nullptr ? "" : language_tag;
  const auto language = tag.substr(0, tag.find_first_of("-_"));
  base.text_direction = language == "ar" || language == "he"
                            ? PLAINROOT_UI_TEXT_RTL
                            : PLAINROOT_UI_TEXT_LTR;
  base.language = language_tag;
  plainroot_ui_context_options_v2 v2{};
  v2.struct_size = sizeof(v2);
  v2.base = base;
  plainroot_ui_context_options_v3 v3{};
  v3.struct_size = sizeof(v3);
  v3.base = v2;
  v3.theme = &theme.base;
  plainroot_ui_context_options_v4 v4{};
  v4.struct_size = sizeof(v4);
  v4.base = v3;
  v4.theme = &theme;
  context_ = plainroot_ui_context_create_v4(&v4);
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
                         std::uint32_t color_role, std::string* error) {
  return append(parent,
                plainroot_ui_label_create_v1(context_, text, length(text),
                                             color_role, 0.0F),
                error);
}

plainroot_ui_widget* LeagueUi::create_page(plainroot_ui_widget* tab,
                                           std::string* error) {
  auto* scroll = plainroot_ui_scroll_area_create_v1(context_, 0, 0, 1.0F);
  auto* padding =
      plainroot_ui_padding_create_v1(context_, 20, 16, 20, 16, 1.0F);
  auto* content = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 12.0F, 1.0F);
  if (!append(tab, scroll, error) || !append(scroll, padding, error) ||
      !append(padding, content, error))
    return nullptr;
  return content;
}

bool LeagueUi::build(std::string* error) {
  auto* padding =
      plainroot_ui_padding_create_v1(context_, 24, 20, 24, 20, 1.0F);
  auto* content = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 12.0F, 1.0F);
  if (!append(padding, content, error) ||
      !add_label(content, _("Billiards Manager"), PLAINROOT_UI_COLOR_PRIMARY_V3,
                 error) ||
      !add_label(
          content,
          _("Choose a league or tournament, then manage players and results."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  tabs_ = plainroot_ui_tabs_create_v1(context_, 1.0F);
  auto* home_tab =
      plainroot_ui_tab_create_v1(context_, _("Home"), length(_("Home")));
  auto* league_tab =
      plainroot_ui_tab_create_v1(context_, _("League"), length(_("League")));
  auto* tournament_tab = plainroot_ui_tab_create_v1(
      context_, _("Tournament"), length(_("Tournament")));
  if (!append(content, tabs_, error) || !append(tabs_, home_tab, error) ||
      !append(tabs_, league_tab, error) ||
      !append(tabs_, tournament_tab, error))
    return false;

  auto* home_page = create_page(home_tab, error);
  if (home_page == nullptr ||
      !add_label(home_page, _("Choose a game mode"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(home_page,
                 _("Keep your round-robin league and knockout tournaments "
                   "separate."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;
  auto* choices = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 16.0F, 0.0F);
  auto* league_choice = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 8.0F, 1.0F);
  auto* tournament_choice = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 8.0F, 1.0F);
  if (!append(home_page, choices, error) ||
      !append(choices, league_choice, error) ||
      !append(choices, tournament_choice, error) ||
      !add_label(league_choice, _("League"), PLAINROOT_UI_COLOR_PRIMARY_V3,
                 error) ||
      !add_label(league_choice,
                 _("Schedule a round robin and follow standings across the "
                   "season."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(tournament_choice, _("Tournament"),
                 PLAINROOT_UI_COLOR_PRIMARY_V3, error) ||
      !add_label(tournament_choice,
                 _("Create a single-elimination bracket and advance winners "
                   "round by round."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;
  auto* league_button = plainroot_ui_button_create_v1(
      context_, _("Open league"), length(_("Open league")), 0.0F,
      on_open_league, this);
  auto* tournament_button = plainroot_ui_button_create_v1(
      context_, _("Open tournament"), length(_("Open tournament")), 0.0F,
      on_open_tournament, this);
  if (!append(league_choice, league_button, error) ||
      !append(tournament_choice, tournament_button, error))
    return false;

  auto* league_page = create_page(league_tab, error);
  auto* tournament_page = create_page(tournament_tab, error);
  if (league_page == nullptr || tournament_page == nullptr) return false;
  league_tabs_ = plainroot_ui_tabs_create_v1(context_, 1.0F);
  auto* setup_tab =
      plainroot_ui_tab_create_v1(context_, _("League"), length(_("League")));
  auto* matches_tab =
      plainroot_ui_tab_create_v1(context_, _("Matches"), length(_("Matches")));
  auto* standings_tab = plainroot_ui_tab_create_v1(context_, _("Standings"),
                                                   length(_("Standings")));
  if (!append(league_page, league_tabs_, error) ||
      !append(league_tabs_, setup_tab, error) ||
      !append(league_tabs_, matches_tab, error) ||
      !append(league_tabs_, standings_tab, error))
    return false;

  auto* setup_page = create_page(setup_tab, error);
  auto* matches_page = create_page(matches_tab, error);
  auto* standings_page = create_page(standings_tab, error);
  if (setup_page == nullptr || matches_page == nullptr ||
      standings_page == nullptr || !build_setup_page(setup_page, error) ||
      !build_matches_page(matches_page, error) ||
      !build_standings_page(standings_page, error))
    return false;
  if (!tournament_ui_.build(context_, tournament_store_, tournament_page,
                            error))
    return false;

  status_ = plainroot_ui_label_create_v1(
      context_, _("Ready"), length(_("Ready")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  if (!append(content, status_, error)) return false;
  if (plainroot_ui_context_set_root_v1(context_, padding) !=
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
  (void)plainroot_ui_tabs_set_active_v1(self->tabs_, 1);
}

void LeagueUi::on_open_tournament(void* data, plainroot_ui_widget*) {
  auto* self = static_cast<LeagueUi*>(data);
  (void)plainroot_ui_tabs_set_active_v1(self->tabs_, 2);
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
  std::string roster_text;
  for (const auto& player : players) {
    roster_text += player.name;
    roster_text.push_back('\n');
  }
  if (plainroot_ui_widget_set_text_v1(
          roster_, roster_text.c_str(),
          static_cast<std::uint32_t>(roster_text.size())) !=
      PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to load the saved player list.");
    return false;
  }
  setup_dirty_ = false;
  return true;
}

}  // namespace plainroot::billiards
