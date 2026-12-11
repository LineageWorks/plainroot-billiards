# Plainroot Billiards Manager

A standalone Plainroot Toolkit application for organizing billiards leagues
and single-elimination tournaments.

Open the application menu and choose **Minimize to tray** to hide the window
while keeping the current view and match state. Activate the Billiards tray
icon to restore the window. If the tray host goes away while Billiards is
minimized, the window reopens automatically.

Run the live tray probe from the PlainrootDE workspace root with a built
panel, Billiards, and editor virtual pointer client:

    PLAINROOT_DEBUG_EXIT_SESSION_ON_APP_EXIT=1 just debug-session --laptop -- \
      python3 plainroot-billiards/tests/tray_live_test.py en


## Current features

- Add and remove players in a roster, and choose a best-of rack count from 1
  to 99. Saving the league setup resets its schedule and results.
- Generate a randomized round-robin schedule. Each matchup appears once, and
  odd-sized leagues include one randomly assigned bye per round.
- Choose League or Tournament from Home, then use the adaptive navigation for
  setup, matches, standings, and bracket pages.
- Follow Material Design 3 foundations with semantic theme colors, typography
  roles, clear page hierarchy, and consistent player and match rows.
- Reflow the single-column pages as the window changes size. Compact windows use
  modal navigation, medium windows use a navigation rail, and expanded windows
  use a persistent drawer. The toolkit centers content up to 960 logical pixels
  wide and scrolls long pages within the window.
- Review ranked results in a responsive standings list with points, wins, draws,
  losses, and rack difference.
- Award a rack to either player directly from a round row. Scores save as racks
  are awarded, and both plus buttons disappear when the match is complete.
- Record rack scores and revisit results later. A decisive score must reach the
  configured best-of target. Odd rack counts end with a winner; even counts can
  draw only when all configured racks are played. Incomplete scores do not
  affect standings.
- Standings award 3 points for a win, 1 for a draw, and 0 for a loss. Rankings
  then use points, rack difference, racks scored, and player name.
- Store the roster, match format, schedule, and results locally in SQLite.
- English source strings plus German, Russian, Arabic, and Hebrew catalogs.
- Choose League or Tournament from the home page. Each mode keeps its own
  players and saved data.
- Configure a tournament name, roster, and odd best-of rack count. Generate a
  newly randomized, persisted single-elimination bracket; first-round byes are
  randomized and advance automatically, rack wins advance match winners, and
  the final winner is shown as champion.

Every pair of players meets once. A league with `N` players therefore has
`N × (N−1) / 2` matches. League and tournament data are stored locally in
separate SQLite databases. Tournament rosters currently support up to 256
players; tournament matches use an odd best-of rack count to guarantee a
winner. Schedule generation and score entry are kept local, with no accounts
or networking.

## Build and run

This application is a Git submodule in the `plainroot-desktop-consumers-extra`
workspace. It is the workspace's Lua UI consumer and demonstrates using
`plainroot-toolkit-lua` in a large application. Build and run it from the
workspace so Meson resolves uninstalled Plainroot libraries from the sibling
`plainroot-api` root:

```sh
just build
just run-billiards
```

Select a shipped language with `just --set locale ru run-billiards`; supported
values are `system`, `en`, `de`, `ru`, `ar`, and `he`.
The Extra workspace builds and tests Billiards independently. Its `just stage`
command stages Billiards together with its API dependencies without installing
files on the host. The staged executable loads its packaged Lua views and
stylesheet from the same installation prefix.

## Keyboard shortcuts

The application provides F1 for Help, Ctrl+Shift+A for About, Ctrl+Shift+R to
reload shortcuts, and Ctrl+Q to quit. Override them in
`$XDG_CONFIG_HOME/plainroot/billiards/shortcuts.lua` (or
`~/.config/plainroot/billiards/shortcuts.lua`). Pass `--shortcut-config PATH` to
load a different file. The file accepts optional `help`, `about`, `reload`, and
`quit` chords; each chord must be valid and unique. Failed reloads leave the
current shortcuts in place. A sample is installed at
`share/plainroot-billiards/examples/shortcuts.lua`.

After editing the file, press the configured reload shortcut to apply it. F1
lists the active shortcuts.

By default, league data is stored in
`$XDG_DATA_HOME/plainroot/billiards/league.sqlite3` and tournament data in
`$XDG_DATA_HOME/plainroot/billiards/tournament.sqlite3`. When `XDG_DATA_HOME`
is not set, both are stored under `~/.local/share/plainroot/billiards/`. Pass
`--data-dir PATH` to choose another directory. The toolkit automatically
resolves installed system fonts and adds script-specific fallback fonts for the
active locale. Pass `--font PATH` to prefer a particular font while keeping
those fallbacks available.

The toolkit receives the active language tag and RTL direction for Arabic and
Hebrew. Its text renderer currently lays out one script per run; mixed-script
ordering and wrapping remain toolkit limitations.

The adaptive navigation changes with the available window width and continues
to work when the window is resized. Match rows keep both player names at the
outer edges and the score group centered. Forms validate names and match
settings before saving them to the local stores.

## Dependencies

- `plainroot-toolkit`, `plainroot-toolkit-lua`,
  `plainroot-toolkit-shortcut-config` 0.1.0 or later, `plainroot-ui`,
  `plainroot-state`, `plainroot-validation`, `plainroot-core`, and
  `plainroot-i18n`
- SQLite 3
- Meson, Ninja, gettext tools, and a Wayland compositor

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
