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

toolkit_dep = dependency('plainroot-toolkit', version: '>= 0.14.0')
ui_dep = dependency('plainroot-ui', version: '>= 0.21.0')
core_dep = dependency('plainroot-core', version: '>= 0.1.0')
i18n_dep = dependency('plainroot-i18n', version: '>= 0.1.0')
sqlite_dep = dependency('sqlite3')

subdir('po')

executable(
  'plainroot-billiards',
  [
    'src/main.cpp',
    'src/league_ui.cpp',
    'src/league_ui_pages.cpp',
    'src/league_ui_actions.cpp',
    'src/league_ui_views.cpp',
    'src/player_roster.cpp',
    'src/match_data_source.cpp',
    'src/store.cpp',
    'src/schedule.cpp',
    'src/standings.cpp',
    'src/tournament_store.cpp',
    'src/tournament_ui.cpp',
    'src/tournament_ui_pages.cpp',
    'src/tournament_ui_views.cpp',
  ],
  include_directories: include_directories('src'),
  dependencies: [toolkit_dep, ui_dep, core_dep, i18n_dep, sqlite_dep],
  install: true,
)
