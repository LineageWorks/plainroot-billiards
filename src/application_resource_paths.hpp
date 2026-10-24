#ifndef PLAINROOT_BILLIARDS_APPLICATION_RESOURCE_PATHS_HPP
#define PLAINROOT_BILLIARDS_APPLICATION_RESOURCE_PATHS_HPP

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace plainroot::billiards::internal {

inline bool resolve_file_within_root(const std::filesystem::path &root,
                                     std::string_view relative_utf8,
                                     std::filesystem::path *resolved) {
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

}  // namespace plainroot::billiards::internal

#endif
