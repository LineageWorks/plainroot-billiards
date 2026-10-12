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
  const int size = std::snprintf(nullptr, 0, localized_format,
                                 argument.c_str());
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
                          std::string* error) {
  store_ = store;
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
    set_error(error, "Unable to create the billiards league interface.");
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

bool LeagueUi::build(std::string* error) {
  auto* scroll = plainroot_ui_scroll_area_create_v1(context_, 0, 0, 1.0F);
  auto* padding = plainroot_ui_padding_create_v1(context_, 28, 24, 28, 24, 1.0F);
  auto* content = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 12.0F, 1.0F);
  if (!append(scroll, padding, error) || !append(padding, content, error))
    return false;

  if (!add_label(content, _("Billiards League"), PLAINROOT_UI_COLOR_PRIMARY_V3,
                 error) ||
      !add_label(content,
                 _("Manage any number of players, schedule a single round "
                   "robin, and track rack scores."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content, _("Players"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error) ||
      !add_label(content,
                 _("Enter one player name per line. Saving the roster clears "
                   "the current schedule and results."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  roster_ = plainroot_ui_text_area_create_v1(
      context_, "", 0, _("One player per line"), length(_("One player per line")),
      0, 6, 0.0F, nullptr, nullptr);
  if (!append(content, roster_, error)) return false;
  auto* save = plainroot_ui_button_create_v1(
      context_, _("Save roster and reset results"),
      length(_("Save roster and reset results")), 0.0F,
      on_save_roster, this);
  if (!append(content, save, error)) return false;

  if (!add_label(content, _("Schedule"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error))
    return false;
  auto* generate = plainroot_ui_button_create_v1(
      context_, _("Generate round-robin schedule"),
      length(_("Generate round-robin schedule")), 0.0F,
      on_generate_schedule, this);
  if (!append(content, generate, error)) return false;
  schedule_ = plainroot_ui_text_area_create_v1(
      context_, "", 0, _("The schedule will appear here"),
      length(_("The schedule will appear here")), 0, 10, 0.0F, nullptr,
      nullptr);
  if (!append(content, schedule_, error)) return false;

  if (!add_label(content, _("Record a result"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(content,
                 _("Use the match number shown in the schedule. Every match "
                   "must have a winner; enter different rack scores."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;
  auto* score_row = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 10.0F, 0.0F);
  if (!append(content, score_row, error)) return false;
  match_number_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Match number"), length(_("Match number")), 1,
      9007199254740991.0, 1, 1, 1.0F, nullptr, nullptr);
  score_a_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Player A racks"), length(_("Player A racks")), 0, 999, 1,
      0, 1.0F, nullptr, nullptr);
  score_b_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Player B racks"), length(_("Player B racks")), 0, 999, 1,
      0, 1.0F, nullptr, nullptr);
  if (!append(score_row, match_number_, error) ||
      !append(score_row, score_a_, error) || !append(score_row, score_b_, error))
    return false;
  auto* record = plainroot_ui_button_create_v1(
      context_, _("Save match score"), length(_("Save match score")), 0.0F,
      on_record_result, this);
  if (!append(content, record, error)) return false;

  if (!add_label(content, _("Standings"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error))
    return false;
  standings_ = plainroot_ui_text_area_create_v1(
      context_, "", 0, _("Standings will appear here"),
      length(_("Standings will appear here")), 0, 8, 0.0F, nullptr, nullptr);
  if (!append(content, standings_, error)) return false;

  status_ = plainroot_ui_label_create_v1(
      context_, _("Ready"), length(_("Ready")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  if (!append(content, status_, error)) return false;
  if (plainroot_ui_context_set_root_v1(context_, scroll) !=
      PLAINROOT_UI_RESULT_OK) {
    set_error(error, "Unable to set the league view as window content.");
    return false;
  }
  refresh();
  return true;
}

}  // namespace plainroot::billiards
