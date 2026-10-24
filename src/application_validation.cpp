#include "application.hpp"
#include "application_helpers.hpp"

#include <array>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace plainroot::billiards {
using detail::duplicate_key;
using detail::translated;
using detail::validate_text;

bool BilliardsApplication::validate_view(View view) {
  const auto index = static_cast<std::size_t>(view);
  if (views_[index] == nullptr) return false;
  uint32_t valid = 0;
  std::array<char, 512> error{};
  if (plainroot_toolkit_lua_view_validate_v1(
          views_[index], &valid, error.data(), error.size()) !=
      PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
    const auto key = view == View::tournament_setup
                         ? StateKey::tournament_setup_status
                         : StateKey::league_setup_status;
    set_status(key, translated("Unable to validate the form."));
    return false;
  }
  return valid != 0;
}

bool BilliardsApplication::validate_view_field(
    View view, std::string_view binding, StateKey error_status) {
  const auto index = static_cast<std::size_t>(view);
  if (views_[index] == nullptr) return false;
  uint32_t valid = 0;
  std::array<char, 512> error{};
  if (plainroot_toolkit_lua_view_validate_field_v1(
          views_[index], binding.data(), static_cast<uint32_t>(binding.size()),
          &valid, error.data(), error.size()) !=
      PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
    set_status(error_status, translated("Unable to validate the form."));
    return false;
  }
  return valid != 0;
}

bool BilliardsApplication::get_view_text(View view, std::string_view binding,
                                         std::string* value) const {
  if (value == nullptr) return false;
  const auto index = static_cast<std::size_t>(view);
  if (views_[index] == nullptr) return false;
  const char* text = nullptr;
  uint32_t size = 0;
  std::array<char, 512> error{};
  if (plainroot_toolkit_lua_view_get_string_v1(
          views_[index], binding.data(), static_cast<uint32_t>(binding.size()),
          &text, &size, error.data(), error.size()) !=
          PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
      text == nullptr)
    return false;
  value->assign(text, size);
  return true;
}

bool BilliardsApplication::set_view_text(View view, std::string_view binding,
                                         std::string_view value) {
  const auto index = static_cast<std::size_t>(view);
  if (views_[index] == nullptr) return false;
  std::array<char, 512> error{};
  return plainroot_toolkit_lua_view_set_string_v1(
             views_[index], binding.data(),
             static_cast<uint32_t>(binding.size()), value.data(),
             static_cast<uint32_t>(value.size()), error.data(), error.size()) ==
         PLAINROOT_TOOLKIT_LUA_RESULT_OK;
}

bool BilliardsApplication::reset_view_form(View view) {
  const auto index = static_cast<std::size_t>(view);
  if (views_[index] == nullptr) return false;
  std::array<char, 512> error{};
  return plainroot_toolkit_lua_view_form_reset_v1(
             views_[index], error.data(), error.size()) ==
         PLAINROOT_TOOLKIT_LUA_RESULT_OK;
}

bool BilliardsApplication::reset_view_validation(View view) {
  const auto index = static_cast<std::size_t>(view);
  if (views_[index] == nullptr) return false;
  std::array<char, 512> error{};
  return plainroot_toolkit_lua_view_reset_validation_v1(
             views_[index], error.data(), error.size()) ==
         PLAINROOT_TOOLKIT_LUA_RESULT_OK;
}

bool BilliardsApplication::accept_view_form(View view) {
  const auto index = static_cast<std::size_t>(view);
  if (views_[index] == nullptr) return false;
  std::array<char, 512> error{};
  return plainroot_toolkit_lua_view_form_accept_v1(
             views_[index], error.data(), error.size()) ==
         PLAINROOT_TOOLKIT_LUA_RESULT_OK;
}

bool BilliardsApplication::validate_roster(
    const std::vector<std::string>& names, bool tournament,
    std::string* status) const {
  const auto fail = [status](std::string_view message) {
    if (status != nullptr) status->assign(translated(message));
    return false;
  };
  if (names.size() < 2)
    return fail(tournament ? "Add at least two tournament players."
                           : "Add at least two players before saving the roster.");
  if (names.size() > 256)
    return fail("A billiards roster can have at most 256 players.");

  std::unordered_set<std::string> seen;
  for (const auto& name : names) {
    if (!validate_text(name, 128)) {
      if (name.empty())
        return fail("Enter a player name before adding.");
      return fail("Player names must be 128 UTF-8 bytes or shorter.");
    }
    if (!seen.insert(duplicate_key(name)).second)
      return fail("Player names must be unique.");
  }
  if (status != nullptr) status->clear();
  return true;
}

}  // namespace plainroot::billiards
