# Tabbed Achievements

A Geode mod prototype for Geometry Dash 2.2091 / Geode SDK 6.1.0.

## Tabs

- All
- Levels
- Stars
- Coins
- General
- Other

The mod reuses the game's original achievement cells and pagination. It does not write to save data or change unlock state.

## Build

The included GitHub Actions workflow builds:
- Windows x64
- Android ARM64

Push this project to a GitHub repository, then open **Actions** and download the corresponding artifact.

## Important implementation note

The category filter classifies achievements by their internal achievement ID. Unknown IDs are placed in **Other**. This is a first implementation and the exact grouping should be tested in-game against the 2.2091 achievement database.

The source package is provided, but it has not been compiled in this environment because the Geode SDK, game bindings and platform toolchains are not installed here. Therefore this ZIP is not a ready-to-install `.geode` binary.
