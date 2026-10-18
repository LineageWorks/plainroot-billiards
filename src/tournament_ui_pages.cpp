#include "tournament_ui.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/ui/theme.h>

#include <string_view>

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

std::uint32_t length(const char* text) {
  return static_cast<std::uint32_t>(std::string_view(text).size());
}

void set_error(std::string* error, const char* message) {
  if (error != nullptr) *error = _(message);
}

}  // namespace

bool TournamentUi::append(plainroot_ui_widget* parent,
                          plainroot_ui_widget* child, std::string* error) {
  if (parent != nullptr && child != nullptr &&
      plainroot_ui_widget_add_child_v1(parent, child) == PLAINROOT_UI_RESULT_OK)
    return true;
  set_error(error, "Unable to assemble the tournament view.");
  return false;
}

bool TournamentUi::add_label(plainroot_ui_widget* parent, const char* text,
                             std::uint32_t color, std::string* error,
                             std::uint32_t typography) {
  auto* label = plainroot_ui_label_create_v1(
      context_, text, length(text), color, 0.0F);
  if (label == nullptr ||
      plainroot_ui_label_set_typography_v1(label, typography) !=
          PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to assemble the tournament view.");
    return false;
  }
  return append(parent, label, error);
}

bool TournamentUi::build(plainroot_ui_context* context, TournamentStore* store,
                         plainroot_ui_widget* parent, std::string* error) {
  context_ = context;
  store_ = store;
  if (!add_label(parent, _("Single-elimination tournament"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_HEADLINE_LARGE) ||
      !add_label(parent,
                 _("Set up an independent roster, choose match length, and "
                   "play through a bracket."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  auto* tabs = plainroot_ui_tabs_create_v1(context_, 1.0F);
  auto* setup_tab = plainroot_ui_tab_create_v1(
      context_, _("Tournament settings"), length(_("Tournament settings")));
  auto* bracket_tab = plainroot_ui_tab_create_v1(
      context_, _("Bracket"), length(_("Bracket")));
  if (!append(parent, tabs, error) || !append(tabs, setup_tab, error) ||
      !append(tabs, bracket_tab, error))
    return false;

  auto make_page = [this, error](plainroot_ui_widget* tab) {
    auto* page_padding =
        plainroot_ui_padding_create_v1(context_, 0, 12, 0, 12, 0.0F);
    auto* page_content = plainroot_ui_box_create_v1(
        context_, PLAINROOT_UI_AXIS_VERTICAL, 16.0F, 0.0F);
    if (!append(tab, page_padding, error) ||
        !append(page_padding, page_content, error))
      return static_cast<plainroot_ui_widget*>(nullptr);
    return page_content;
  };
  auto* setup = make_page(setup_tab);
  auto* bracket = make_page(bracket_tab);
  if (setup == nullptr || bracket == nullptr ||
      !build_setup_page(setup, error) ||
      !build_bracket_page(bracket, error))
    return false;

  status_ = plainroot_ui_label_create_v1(
      context_, _("Ready"), length(_("Ready")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  if (!append(parent, status_, error)) return false;
  refresh();
  return true;
}

bool TournamentUi::build_setup_page(plainroot_ui_widget* parent,
                                    std::string* error) {
  auto* card = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_OUTLINED, 0.0F);
  if (!append(parent, card, error) ||
      !add_label(card, _("Tournament settings"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_HEADLINE_SMALL) ||
      !add_label(card, _("Tournament name"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_TITLE_MEDIUM))
    return false;
  title_ = plainroot_ui_text_field_create_v1(
      context_, "", 0, _("Tournament name"), length(_("Tournament name")),
      128, 0.0F, on_setup_changed, this);
  if (!append(card, title_, error) ||
      !add_label(card, _("Players"), PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_TITLE_MEDIUM))
    return false;
  if (!players_.build(context_, card, on_setup_changed,
                      on_roster_status, this, error) ||
      !add_label(card,
                 _("Choose an odd best-of rack count so every match has a "
                   "winner."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;
  racks_per_match_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Racks per match"), length(_("Racks per match")), 1, 99,
      2, 1, 0.0F, on_setup_changed, this);
  if (!append(card, racks_per_match_, error)) return false;
  auto* save = plainroot_ui_button_create_v1(
      context_, _("Save tournament settings"),
      length(_("Save tournament settings")), 0.0F, on_save_setup, this);
  auto* generate = plainroot_ui_button_create_v1(
      context_, _("Generate or restart bracket"),
      length(_("Generate or restart bracket")), 0.0F, on_generate, this);
  if (plainroot_ui_button_set_style_v1(
          save, PLAINROOT_UI_BUTTON_STYLE_FILLED) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_button_set_style_v1(
          generate, PLAINROOT_UI_BUTTON_STYLE_OUTLINED) !=
          PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to assemble the tournament view.");
    return false;
  }
  return append(card, save, error) && append(card, generate, error) &&
         add_label(card,
                   _("Saving settings clears this tournament's bracket. The "
                     "league roster and results remain separate."),
                   PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error);
}

bool TournamentUi::build_bracket_page(plainroot_ui_widget* parent,
                                      std::string* error) {
  auto* card = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_OUTLINED, 0.0F);
  if (!append(parent, card, error) ||
      !add_label(card, _("Bracket"), PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_HEADLINE_SMALL))
    return false;
  bracket_name_ = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_V3, 0.0F);
  if (bracket_name_ != nullptr)
    (void)plainroot_ui_label_set_typography_v1(
        bracket_name_, PLAINROOT_UI_LABEL_TITLE_LARGE);
  bracket_status_ = plainroot_ui_label_create_v1(
      context_, _("Save tournament settings, then generate a bracket."),
      length(_("Save tournament settings, then generate a bracket.")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  bracket_title_ = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_V3, 0.0F);
  if (bracket_title_ != nullptr)
    (void)plainroot_ui_label_set_typography_v1(
        bracket_title_, PLAINROOT_UI_LABEL_TITLE_LARGE);
  bracket_list_ = plainroot_ui_list_create_v1(context_, 0.0F);
  pagination_ = plainroot_ui_pagination_create_v1(
      context_, _("Previous"), length(_("Previous")), _("Next"),
      length(_("Next")), _("Tournament round navigation"),
      length(_("Tournament round navigation")), 0.0F, on_page_changed, this);
  champion_ = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  if (champion_ != nullptr)
    (void)plainroot_ui_label_set_typography_v1(
        champion_, PLAINROOT_UI_LABEL_TITLE_LARGE);
  return append(card, bracket_name_, error) &&
         append(card, bracket_status_, error) &&
         append(card, bracket_title_, error) &&
         append(card, bracket_list_, error) &&
         append(card, pagination_, error) &&
         append(card, champion_, error);
}

}  // namespace plainroot::billiards
