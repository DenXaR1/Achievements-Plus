# Changelog

## v1.4.0
- Simpler look: vanilla GD buttons for categories and filters; removed accent lines, category mini bars, card tags, rims and the extra title row.
- Fixed the missing Map Packs icon and gave Stars, Coins, Shards and Paths matching game icons.
- Fixed buttons being destroyed and rebuilt from inside their own tap.
- Search now accepts punctuation.
- Faster opening, category switching and searching.

## v1.3.0
- Bigger interface that fills the screen, with larger cards, category buttons and text.
- Removed the slider bars; lists still scroll by swipe or mouse wheel.
- Fixed overlapping filter tabs and moved the close button inside the frame.
- Reworked categories: Insanes are separate from Demons, plus clearer groups for packs, currencies, creator and community achievements.
- Author is now DenXaR; mod ID changed to `denxar.achievements_plus`.

## v1.2.0
- Upgraded the UI to a more rounded, authentic vanilla Geometry Dash look matching native Options, Editor, and Pause Menu styles.
- Replaced flat rectangular progress bars, accent strips, and category tags with smooth rounded capsules built from `GJ_progressBar_001.png` with dark outlines, including the header progress bar with text centered inside.
- Replaced flat square scrollbars with vanilla GD `Scrollbar::Style::GDSlider` (`slidergroove.png` + glossy round gold `sliderthumb.png`).
- Switched filter pills (`All` / `Done` / `Left`) to beveled rounded vanilla GD `ButtonSprite` tabs (`GJ_button_02.png` cyan, `GJ_button_01.png` green, `GJ_button_06.png` red, `GJ_button_05.png` grey).
- Increased corner rounding across inset wells, cards, icon wells, sidebar buttons, and the search input, and added subtle dark outer rims matching native GD panels.

## v1.1.0
- Larger, touch-friendly left-sidebar category buttons (`27pt` tall) with smooth vertical scrolling and a golden scrollbar.
- Replaced `< 1 / N >` pagination arrows with a smooth vertically scrollable achievement list using virtualized rendering (only visible rows + 1 buffer row above/below are instantiated for fast Android performance) and rounded `CCClippingNode` stencil clipping.
- Viewport-clipped menus and scroll touch-stealing so dragging directly on buttons or reward icons scrolls smoothly without accidental taps.
- Refreshed UI to a warm vanilla Geometry Dash aesthetic: dark-brown inset wells, brown locked cards, green completed cards with gold accents, classic green `GJ_button_01.png` `Vanilla` button, and warm gold/lime progress bars.

## v1.0.1
- Cached parsed `achievements.json` across popup opens and replaced full-list rendering with on-demand rendering to fix slow open/close times on Android.
- Fixed thin `CCScale9Sprite` cap-inset blowout using pixel-exact `CCLayerColor` bars and scaled-down rounded boxes.

## v1.0.0
- Initial release for Geometry Dash 2.2091 and Geode 6.1.0.
- Two-pane achievements dashboard with category sidebar, real reward icons, live search, status filter pills (`All` / `Done` / `Left`), stat progress bars, and interactive `ItemInfoPopup` previews.
- Bundled full 572-achievement dataset (`resources/achievements.json`) with live fallback merging from `AchievementManager`.
- Added settings for player colors, compact 2-column grid, stat progress, uncompleted-first sorting, optional secret hints, and vanilla menu toggle.
