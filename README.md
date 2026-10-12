# Plainroot Billiards League

A standalone Plainroot Toolkit application for organizing a billiards
round-robin league with any roster size.

## Current features

- Edit and save a roster with one player name per line.
- Generate a single round-robin schedule. Odd-sized leagues include one bye
  per round.
- Record rack scores and revisit results later.
- Record only decisive match scores: every match has one winner and one loser.
  Equal rack scores are rejected. Standings award 3 points for a win and 0 for
  a loss; rankings then use rack difference, racks scored, and player name.
- Store the league locally in SQLite. Changing the roster clears its existing
  schedule and results.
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
