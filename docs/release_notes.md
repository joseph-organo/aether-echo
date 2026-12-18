# AETHER release notes

## Unreleased (first full release)

### New
- **New look:** a modern, rounded design with one typeface (Roboto) throughout. List text is 20 px everywhere. Only the main menu keeps the rounded highlight; other lists use a flat bar. Chevrons stay.
- **Main menu:** Music, Podcast, Audiobook and Settings (Now Playing at the top once something is playing), with a large rounded cover on the right. It shows the playing cover, or slowly cycles through your album covers.
- **Cover Flow:** rounded covers in perspective, a large title and a dimmer artist line. A new setting, Display & Power → Cover Flow source, lists All Songs (the default), Playlists, Artists, Albums, Genres or Favorites.
- **Rounded covers everywhere:** Now Playing, the main menu and Cover Flow share one cover renderer and one 6 px corner radius.
- **Settings reorganised** into Playback, Audio, Bluetooth, Display & Power and Others. Most settings are switches that cycle when you press Play. Brightness, Filter and Balance are edited in place with the volume keys.
- **New Bluetooth icon** in the status bar, drawn to match the other icons.
- **Faster drawing:** cover scaling and rectangle fills use fewer instructions, and the screen-slide animation between screens is gone.

### Changed
- Removed: Sleep Timer, Folders, Album Artists, the flat All Songs list (All Songs is now a Cover Flow source), Stopwatch and the font sample screen.
- Portrait mode works but its layouts are basic. Better portrait support is planned as an update.

### Credits
- UI design reference by Ilya Shambulin (Reddit: u/naughty-duck-). Built with the help of Claude by Anthropic. See `CREDITS.md`.

## [ECHOV410] - 2026-11-11

AETHER is the new name for this fork of EchoPod for the FiiO Snowsky Echo.

### New
- **Rebrand:** the splash, home menu, USB device name and image are now called AETHER.
- **Audiobooks and podcasts at low sample rates** (22.05 kHz and others) now play. Files at 8, 11.025, 12, 16, 22.05, 24 and 32 kHz are played at a whole multiple of their rate.
- **New menu order:** Music, Audiobooks, Podcasts, Now Playing, Folders, Settings. Folders moved out of Music, and Diagnostics moved into Settings.
- **Flat look:** no gradients, dividers or reflections, and Cover Flow shows five covers.
- **Status bar:** shows repeat (`1` or `ALL`) and shuffle (`S` for songs, `A` for albums) on every screen while they are on.
- **USB DAC mode** turns the backlight off after your Screen timeout and wakes on any key.

### Fixed
- **Left and right swapped** in USB DAC mode (the audio clock could restart one word out of step).
- Late starts of sounds in USB DAC mode.

### Known issues
- A short crackle can still be heard when a new sound starts in USB DAC mode after a pause (mostly noticed with Windows' sound test).
- Bluetooth sound quality on the Echo is poor. It has not been investigated.

## [0.1.0-alpha] - 2026-11-06

First build for the Echo: board pins, display, image updater and USB DAC bring-up, flashed and checked on a player.
