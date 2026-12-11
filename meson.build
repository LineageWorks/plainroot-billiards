project(
  'plainroot-billiards',
  'cpp',
  version: '0.1.0',
  license: 'GPL-3.0-or-later',
  license_files: ['LICENSE'],
  meson_version: '>= 1.3.0',
  default_options: [
    'warning_level=3',
    'cpp_std=c++23',
    'default_library=shared',
  ],
)

toolkit_dep = dependency('plainroot-toolkit', version: '>= 0.22.6')
toolkit_lua_dep = dependency('plainroot-toolkit-lua', version: '>= 0.7.0')
ui_dep = dependency('plainroot-ui', version: '>= 0.24.0')
state_dep = dependency('plainroot-state', version: '>= 0.1.0')
validation_dep = dependency('plainroot-validation', version: '>= 0.1.0')
core_dep = dependency('plainroot-core', version: '>= 0.3.0')
i18n_dep = dependency('plainroot-i18n', version: '>= 0.1.0')
shortcut_config_dep = dependency('plainroot-toolkit-shortcut-config', version: '>= 0.1.0')
sqlite_dep = dependency('sqlite3')

subdir('po')

build_config = configuration_data()
build_config.set_quoted(
  'PLAINROOT_BILLIARDS_SOURCE_UI_DIR',
  meson.current_source_dir() / 'ui',
)
build_config.set_quoted(
  'PLAINROOT_BILLIARDS_BUILD_DIR',
  meson.current_build_dir(),
)
build_config.set_quoted(
  'PLAINROOT_BILLIARDS_INSTALL_BIN_DIR',
  get_option('prefix') / get_option('bindir'),
)
build_config.set_quoted(
  'PLAINROOT_BILLIARDS_INSTALL_UI_DIR',
  join_paths(get_option('prefix'), get_option('datadir'),
             'plainroot-billiards', 'views'),
)
build_config_header = configure_file(
  output: 'build_config.hpp',
  configuration: build_config,
)

ui_documents = files(
  'ui/application.lua',
  'ui/home.ui.lua',
  'ui/league_setup.ui.lua',
  'ui/league_matches.ui.lua',
  'ui/league_standings.ui.lua',
  'ui/tournament_setup.ui.lua',
  'ui/tournament_bracket.ui.lua',
  'ui/open_match.ui.lua',
)
install_data(ui_documents,
  install_dir: join_paths(get_option('datadir'), 'plainroot-billiards', 'views'),
)
install_data('ui/application.css',
  install_dir: join_paths(get_option('datadir'), 'plainroot-billiards', 'views'),
)
install_data('examples/shortcuts.lua',
  install_dir: join_paths(get_option('datadir'), 'plainroot-billiards', 'examples'),
)

billiards_manifest_test = executable(
  'plainroot-billiards-manifest-test',
  'tests/application_manifest_test.cpp',
  cpp_args: ['-DPLAINROOT_BILLIARDS_TEST_MANIFEST_PATH="' +
             (meson.current_source_dir() / 'ui/application.lua') + '"'],
  dependencies: [toolkit_lua_dep],
  include_directories: include_directories('src'),
  install: false,
  build_by_default: get_option('build_tests'),
)
test(
  'Billiards application manifest',
  billiards_manifest_test,
  env: {'LD_LIBRARY_PATH': meson.current_build_dir() / '../plainroot-toolkit'},
)

billiards_shortcut_config_test = executable(
  'plainroot-billiards-shortcut-config-test',
  ['tests/shortcut_config_test.cpp', 'src/shortcut_config.cpp'],
  dependencies: [toolkit_dep, core_dep, i18n_dep, shortcut_config_dep],
  include_directories: include_directories('src'),
  install: false,
  build_by_default: get_option('build_tests'),
)
test(
  'Billiards shortcut config transaction',
  billiards_shortcut_config_test,
  env: {'LD_LIBRARY_PATH': meson.current_build_dir() / '../plainroot-toolkit'},
)

executable(
  'plainroot-billiards',
  [
    'src/main.cpp',
    'src/application.cpp',
    'src/application_tray.cpp',
    'src/application_state.cpp',
    'src/application_views.cpp',
    'src/application_models.cpp',
    'src/application_actions.cpp',
    'src/application_validation.cpp',
    'src/application_players.cpp',
    'src/application_league.cpp',
    'src/application_tournament.cpp',
    'src/application_scoring.cpp',
    'src/application_shortcuts.cpp',
    'src/shortcut_config.cpp',
    'src/translation_strings.cpp',
    'src/store.cpp',
    'src/schedule.cpp',
    'src/standings.cpp',
    'src/tournament_store.cpp',
    build_config_header,
  ],
  include_directories: include_directories('src', '.'),
  dependencies: [
    toolkit_dep,
    toolkit_lua_dep,
    ui_dep,
    state_dep,
    validation_dep,
    core_dep,
    i18n_dep,
    shortcut_config_dep,
    sqlite_dep,
  ],
  install: true,
)
