# Plainroot Billiards League

A standalone Plainroot Toolkit application for organizing a billiards
round-robin league with any roster size.

## Current features

- Set up and save a roster with one player name per line, and choose a
  best-of rack count from 1 to 99. Saving the league setup resets its schedule
  and results.
- Generate a single round-robin schedule. Odd-sized leagues include one bye
  per round.
- Switch between the League, Matches, and Standings views.
- Review ranked results in a scrollable table with points, wins, draws, losses,
  and rack difference.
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

Every pair of players meets once. A league with `N` players therefore has
`N × (N−1) / 2` matches. Schedule generation and score entry are kept local;
this initial version has no accounts, networking, or tournament formats.

## Build and run

This consumer project lives beside `plainroot-desktop`. Build and run it from
that workspace so Meson resolves the in-tree, uninstalled Plainroot libraries:

```sh
cd ../plainroot-desktop
just build-billiards
just run-billiards locale=system
```

Select a shipped language with `locale=en`, `de`, `ru`, `ar`, or `he`. The app
uses the existing shared locale selector in the desktop workspace's Justfile.
The first build also builds the desktop workspace libraries if their build
tree is incomplete. It does not install them to the host.

The default database is
`$XDG_DATA_HOME/plainroot/billiards/league.sqlite3`, or
`~/.local/share/plainroot/billiards/league.sqlite3` when `XDG_DATA_HOME` is not
set. Pass `--data-dir PATH` to choose another directory and `--font PATH` to
select a font explicitly.

The toolkit receives the active language tag and RTL direction for Arabic and
Hebrew. Its text renderer currently has a single-font, single-script run
contract; mixed-script text layout and wrapping remain toolkit limitations.

## Dependencies

- `plainroot-toolkit`, `plainroot-ui`, `plainroot-core`, and `plainroot-i18n`
- SQLite 3
- Meson, Ninja, gettext tools, and a Wayland compositor

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
