# AETHER roadmap

Status: `device` (works on the player) · `sim` (works in the simulator only) · `in progress` · `todo`

## Current Status (v1.0.0)
- **v1.0.0, the first full release:** a modern rounded design, a new main menu, Cover Flow with six sources and a Random tile, a lyrics-first Now Playing screen, reorganised settings and translations in 13 languages.
- **Hardware limits, not planned to be fixed:** a short crackle when USB DAC sound starts after a pause, and poor Bluetooth sound quality. Both come from the Echo's hardware.

## Planned releases

| Release | Contents |
|---|---|
| Second release | Better portrait mode support |
| Third release (quality of life update, may be split into a third and fourth release) | Switching USB mode while plugged in, more drawing speed work, audiobook playback speed, lyrics file-name matching and offset tags, ReplayGain, parametric EQ, HE-AAC, APE, faster cover decoding, browsing while covers build, SD card access in USB DAC mode, a MASKROM.REQ shortcut, merging upstream 0.10.x |
| After that | Bug fixes and small improvements based on user reports |

## Features

| Feature | Status | Notes |
|---|---|---|
| FLAC, MP3 and WAV playback | device | Our own FLAC decoder on the second core with the hardware LPC accelerator; libmad for MP3; 24-bit output at 44.1–192 kHz |
| Gapless playback and fades | device | DAC fades around play, pause, seek, skip and rate changes; MP3s trimmed by their LAME tag's encoder delay and padding |
| Resume after power-off | device | The exact queue and position come back |
| Library built on the player | device | At first start, after music changes over USB, and from Settings → Playback → Rescan Library; handles large cards efficiently |
| Album covers built on the player | device | Embedded art or `cover`/`folder`/`front`/`albumart` JPEG or PNG; optimized for player RAM limits |
| Browse: Artists, Albums, Genres, Playlists, Favorites | device | Fast scroll with letter jumps in A–Z lists |
| Cover Flow | device | Rounded covers in perspective for 480×222 screens. Sources: All Songs, Playlists, Artists, Albums, Genres or Favorites, each with a Random tile first |
| Now Playing & Lyrics | device | Rounded cover, progress, seek, volume, and a lyrics-first view with three synchronized lyric lines above the song details (`.lrc` parser with memory fixes) |
| Queue, shuffle, repeat, Up Next | device | Shuffle Songs or Albums over lists of any size; Play Next and Add to Up Next |
| M3U and M3U8 playlists | device | Full support for external playlists |
| Album favorites | device | Hold Play on an album |
| Audiobooks and podcasts | device | Dedicated folders on Home, kept out of Music; bookmarking and skip controls |
| Library and covers built on a computer | device | echo-sync support for fast pre-indexing |
| Screen-off controls | device | Pause, volume and track skip with the screen off |
| Portrait mode | device | Settings → Display & Power → Orientation: Portrait or Portrait flipped. Layouts are basic; better support is planned for the second release |
| Languages | installed once | Multi-language UI support with full CJK text rendering |
| Settings | device | Playback (shuffle, repeat, rescan, USB mode), Audio (output, gain, equalizer, filter, balance), Bluetooth, Display & Power (start screen, Cover Flow source, brightness, orientation, screen timeout, auto off, language), Others |
| Battery and power | device | Battery level, charging, charge screen, low-battery shutdown, auto off |
| Bluetooth headphones | device | Pair, remember up to six, auto-reconnect, switch and disconnect; headphone controls |
| USB mass storage | device | Internal storage and high-speed SD card read/write |
| USB DAC mode | device | USB Audio Class 1.0 sound card support |
| Updates and the way back | device | AETHER installs its own updates and stock firmware via file copy |
| Configurable start screen | device | Settings → Display & Power → Start Screen |

## Roadmap Features

| Item | Status |
|---|---|
| Refuse to start on an almost empty battery | done (refuses below 3.5 V without USB power; the boot check already existed, the cutoff now sits above the empty point) |
| Better portrait mode support | todo (second release) |
| Switching USB mode while plugged in | todo (quality of life update) |
| More drawing speed work (Frame Time readings on the device) | todo (quality of life update) |
| ReplayGain | todo (quality of life update) |
| Browsing while covers build | todo (quality of life update) |
| Faster cover decoding | todo (quality of life update) |
| Parametric EQ (free frequency and width per band) | todo (quality of life update) |
| Playback speed for audiobooks and podcasts | todo (quality of life update) |
| APE playback | todo (quality of life update) |
| HE-AAC playback | todo (quality of life update) |
| Tolerant filename matching and offset tags for lyrics | todo (quality of life update) |
| SD card access in USB DAC mode | todo (quality of life update) |
| MASKROM.REQ shortcut | todo (quality of life update) |
| Merge upstream 0.10.x | todo (quality of life update) |
| Check the battery curve, volume floors and 4.4 mm balanced output on a real Echo | todo |

## Later / Skipped on Purpose

- Installing from a Mac
- Testing on more players
- pid.codes USB ID assignment (retaining shared test ID for now)
- Bluetooth stays SBC-only due to hardware limits