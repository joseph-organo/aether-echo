# AETHER release notes

## [1.0.1] - Unreleased

### Changed
- The main firmware is built with link-time optimisation, which makes its code about 8 KB smaller. Features are unchanged. Configure with `-DECHO_LTO=OFF` to build without it.

### Fixed
- The main menu and Cover Flow now follow a change of screen orientation without a restart.

## [1.0.0] - 2026-12-22

### New
- **Version 1.0.0.** Settings → Others → Firmware shows v1.0.0 on the release image, and the short git commit on the developer image.
- **New look:** a modern, rounded design with one typeface (Roboto) throughout. List text is 20 px everywhere. Only the main menu keeps the rounded highlight; other lists use a flat bar. Chevrons stay.
- **Main menu:** Music, Podcast, Audiobook and Settings (Now Playing at the top once something is playing), with a large rounded cover on the right. It shows the playing cover, or slowly cycles through your album covers.
- **Cover Flow:** rounded covers in perspective, a large title and a dimmer artist line. A new setting, Display & Power → Cover Flow source, lists All Songs (the default), Playlists, Artists, Albums, Genres or Favorites. Every source starts with a Random tile that plays something at random from it.
- **Lyrics view:** three centred lyric lines, then the song name, artist and album, then the file type, sample rate, bitrate and place in the list. Lyrics are the main view whenever a song has them, and the details view is used when it does not, so the Now Playing view setting is gone.
- **Favorite star:** a real star icon now marks favorites in Cover Flow titles and lists. It used to show as a question mark.
- **Translations:** the new section titles and settings names are translated into all 13 languages. Debug & Tuning, which exists only in the developer build, stays in English.
- **Rounded covers everywhere:** Now Playing, the main menu and Cover Flow share one cover renderer and one 6 px corner radius.
- **Settings reorganised** into Playback, Audio, Bluetooth, Display & Power and Others. Most settings are switches that cycle when you press Play. Brightness, Filter and Balance are edited in place with the volume keys.
- **New Bluetooth icon** in the status bar, drawn to match the other icons.
- **Faster drawing:** cover scaling and rectangle fills use fewer instructions, and the screen-slide animation between screens is gone.

### Changed
- Removed: Sleep Timer, Folders, Album Artists, the flat All Songs list (All Songs is now a Cover Flow source), Stopwatch and the font sample screen. The Random album tile became a Random tile for every Cover Flow source.
- Portrait mode works but its layouts are basic. Better portrait support is planned as an update.

### Planned releases
- **Second release:** better portrait mode support.
- **Third release, a quality of life update:** switching USB mode while plugged in, audiobook playback speed, lyrics file-name matching and offset tags, ReplayGain, a parametric equalizer, HE-AAC and APE support, faster cover decoding, browsing while covers are still being built, SD card access in USB DAC mode, a MASKROM.REQ shortcut, merging upstream 0.10.x changes, and more drawing speed work. It may be split into a third and a fourth release.
- After that: bug fixes and smaller improvements based on user reports.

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
