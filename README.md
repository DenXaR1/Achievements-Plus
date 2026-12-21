# Tabbed Achievements

Finding one achievement in Geometry Dash's long list can take a while. **Tabbed
Achievements** adds a small row of category tabs to the game's achievements
screen, so you can browse the full list or narrow it down.

## Categories

- **All** — every achievement
- **Levels** — level, demon, gauntlet, and map-pack achievements
- **Stars** — stars, moons, shards, orbs, and diamonds
- **Coins** — coin-related achievements
- **General** — play, creator, and social milestones
- **Other** — achievements that do not fit the categories above

The mod keeps the game's original achievement entries and paging. It only filters
the list shown on screen; it does not change saves, progress, or unlock status.
Categories are inferred from achievement IDs, so a future game update may place
some achievements in **Other** until the matching rules are updated.

## Compatibility

Configured for Geometry Dash 2.2091 and Geode 6.1.0 on Windows x64, Android
32-bit, and Android 64-bit.

## Install

Download the combined `.geode` file from the latest successful workflow run's
**Artifacts** section, then open it with Geode to install.

## Build

The GitHub Actions workflow builds each supported platform and combines their
binaries into one installable `.geode` package. To build locally, install Geode
SDK 6.1.0, set `GEODE_SDK` to the SDK directory, and build this CMake project.
