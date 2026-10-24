#include <plainroot/toolkit_lua/toolkit_lua.h>

#include <array>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <unordered_set>

#ifndef PLAINROOT_BILLIARDS_TEST_MANIFEST_PATH
#define PLAINROOT_BILLIARDS_TEST_MANIFEST_PATH "ui/application.lua"
#endif

namespace {

bool fail(std::string_view message) {
  std::cerr << "FAIL: " << message << '\n';
  return false;
}

}  // namespace

int main() {
  constexpr std::string_view capability_ids[]{
      "commands.dispatch", "dialogs.present", "forms.validate",
      "models.read", "state.read", "state.write", "storage.local.read",
      "storage.local.write"};
  std::array<plainroot_toolkit_lua_capability_definition_v1,
             std::size(capability_ids)>
      capabilities{};
  for (std::size_t index = 0; index < capabilities.size(); ++index) {
    capabilities[index].struct_size = sizeof(capabilities[index]);
    capabilities[index].id_utf8 = capability_ids[index].data();
    capabilities[index].id_length =
        static_cast<uint32_t>(capability_ids[index].size());
  }

  plainroot_toolkit_lua_application_manifest_options_v1 options{};
  options.struct_size = sizeof(options);
  options.capabilities = capabilities.data();
  options.capability_count = static_cast<uint32_t>(capabilities.size());
  plainroot_toolkit_lua_application_manifest* manifest = nullptr;
  std::array<char, 1024> error{};
  if (plainroot_toolkit_lua_application_manifest_load_v1(
          PLAINROOT_BILLIARDS_TEST_MANIFEST_PATH, &options, &manifest,
          error.data(), error.size()) != PLAINROOT_TOOLKIT_LUA_RESULT_OK) {
    std::cerr << "FAIL: loads the Billiards application manifest: "
              << error.data() << '\n';
    return 1;
  }

  bool passed = true;
  plainroot_toolkit_lua_manifest_identity_v1 identity{};
  identity.struct_size = sizeof(identity);
  if (plainroot_toolkit_lua_application_manifest_get_identity_v1(
          manifest, &identity) != PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
      identity.id_utf8 == nullptr ||
      std::string_view(identity.id_utf8, identity.id_length) !=
          "org.plainroot.billiards")
    passed = fail("declares the expected application identity");

  const auto root =
      std::filesystem::canonical(PLAINROOT_BILLIARDS_TEST_MANIFEST_PATH)
          .parent_path();
  std::unordered_set<std::string> resource_ids;
  const auto resource_count =
      plainroot_toolkit_lua_application_manifest_resource_count_v1(manifest);
  if (resource_count != 7)
    passed = fail("declares all seven application views") && passed;
  for (uint32_t index = 0; index < resource_count; ++index) {
    plainroot_toolkit_lua_manifest_resource_v1 resource{};
    resource.struct_size = sizeof(resource);
    if (plainroot_toolkit_lua_application_manifest_get_resource_v1(
            manifest, index, &resource) != PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
        resource.resource_type != PLAINROOT_TOOLKIT_LUA_MANIFEST_RESOURCE_VIEW ||
        resource.id_utf8 == nullptr || resource.path_utf8 == nullptr) {
      passed = fail("reads every declared view resource") && passed;
      continue;
    }
    const std::string id(resource.id_utf8, resource.id_length);
    const std::filesystem::path relative(
        std::string(resource.path_utf8, resource.path_length));
    std::error_code filesystem_error;
    const auto resolved =
        std::filesystem::canonical(root / relative, filesystem_error);
    const auto relative_to_root = resolved.lexically_relative(root);
    if (!resource_ids.emplace(id).second || relative.is_absolute() ||
        filesystem_error || !std::filesystem::is_regular_file(resolved) ||
        relative_to_root.empty() || *relative_to_root.begin() == "..")
      passed = fail("resolves unique view resources inside the UI bundle") &&
               passed;
  }

  if (plainroot_toolkit_lua_application_manifest_window_count_v1(manifest) != 1 ||
      plainroot_toolkit_lua_application_manifest_route_count_v1(manifest) != 4 ||
      plainroot_toolkit_lua_application_manifest_model_count_v1(manifest) != 8 ||
      plainroot_toolkit_lua_application_manifest_form_count_v1(manifest) != 3 ||
      plainroot_toolkit_lua_application_manifest_capability_count_v1(manifest) !=
          std::size(capability_ids))
    passed = fail("declares the expected windows, routes, models, forms, and capabilities") &&
             passed;

  plainroot_toolkit_lua_application_manifest_release_v1(manifest);
  if (passed) std::cout << "PASS: Billiards application manifest\n";
  return passed ? 0 : 1;
}
