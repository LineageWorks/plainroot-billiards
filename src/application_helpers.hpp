#pragma once

#include <plainroot/i18n/i18n.h>
#include <plainroot/validation/validation.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace plainroot::billiards::detail {

inline std::string_view translated(std::string_view message) {
  if (message.empty()) return {};
  const std::string source(message);
  const char* result =
      plainroot_i18n_gettext_v1("plainroot-billiards", source.c_str());
  return result == nullptr || result == source.c_str()
             ? message
             : std::string_view(result);
}

inline std::string trim_ascii(std::string value) {
  const auto is_space = [](unsigned char ch) { return std::isspace(ch) != 0; };
  value.erase(value.begin(),
              std::find_if_not(value.begin(), value.end(), is_space));
  value.erase(std::find_if_not(value.rbegin(), value.rend(), is_space).base(),
              value.end());
  return value;
}

inline std::string duplicate_key(std::string_view value) {
  std::string result(value);
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char ch) {
                   return static_cast<char>(std::tolower(ch));
                 });
  return result;
}

inline bool validate_text(std::string_view text, uint32_t maximum_bytes) {
  const auto result = plainroot::validation::Validators::Text::with(
                          text, {.maximum_input_bytes = maximum_bytes})
                          .isNotBlank()
                          .hasMaximumBytes(maximum_bytes)
                          .validate("text");
  return result.valid();
}

inline bool validate_integer_range(double value, double minimum,
                                   double maximum) {
  return std::isfinite(value) && std::floor(value) == value &&
         plainroot::validation::Validators::Numbers::with(value)
             .isInRange(minimum, maximum)
             .validate("value")
             .valid();
}

}  // namespace plainroot::billiards::detail
