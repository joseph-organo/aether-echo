# Credits

AETHER is licensed under GPL-3.0-or-later (`LICENSE`). It builds on the work of others:

- **[EchoPod](https://github.com/BasilSkyWalk/echopod)** by BasilSkyWalk (GPL-3.0): the firmware AETHER is forked from. Its player, library, user interface, updater and most of the code come from EchoPod.
- **Podium** (GPL-3.0), the full-size Echo fork of EchoPod: the Echo display setup (LCD controller driver and panel init), the Echo board pin map and the matching tests were taken from it.

- **[ReChord](https://github.com/brnomt/ReChord)** (GPL-3.0): the community research into the Echo Mini's hardware. Its notes, drivers and debrick guide are where most of the hardware knowledge in `docs/hardware.md`, and values such as the panel and DAC set-up, come from.
- **The livetrack.club Echo Mini debrick guide**, on which the maskrom recovery steps build.
- **[libmad](https://codeberg.org/tenacityteam/libmad)** 0.16.4, by Underbit Technologies and the Tenacity team (GPL-2.0-or-later): the MP3 decoder on the player (`third_party/libmad`).
- **[Apple Lossless Audio Codec](https://github.com/macosforge/alac)** by Apple (Apache-2.0): AETHER's own ALAC decoder (`src/codec/alac.c`) follows its reference decoder's algorithm; no Apple code is included.
- **[FAAD2](https://github.com/knik0/faad2)** 2.11.4, by M. Bakker, Nero AG and the FAAD2 contributors (GPL-2.0-or-later): the AAC decoder on the player and in the simulator (`third_party/faad2`, built fixed-point and AAC-LC only).
- **[Opus](https://opus-codec.org)** 1.6.1, by the Xiph.Org Foundation, Skype, Octasic, Jean-Marc Valin, Timothy B. Terriberry, CSIRO, Gregory Maxwell, Mark Borgerding and Erik de Castro Lopo (BSD-3-Clause): the Opus decoder on the player and in the simulator (`third_party/opus`, built fixed-point, decoder only).
- **[dr_libs](https://github.com/mackron/dr_libs)** by David Reid (public domain or MIT-0): FLAC, MP3 and WAV decoding in the simulator (`third_party/dr_libs`).
- **[Heroicons](https://github.com/tailwindlabs/heroicons)** by Tailwind Labs (MIT): the design reference for the media-control icons. The icons in `assets/ui/svg` are drawn for AETHER and no Heroicons files are included.
- **[Roboto](https://github.com/googlefonts/roboto)** by Christian Robertson and Google (Apache License 2.0): the UI typeface (Regular), compiled into the firmware as bitmaps and served from glyph packs in flash. The license is in `assets/fonts/roboto/LICENSE.txt`.
- **[Inter](https://github.com/rsms/inter)** by Rasmus Andersson and the Inter project authors (SIL Open Font License 1.1): no longer used by the firmware; its files stay in `assets/fonts/inter` for the font tool tests (`assets/fonts/inter/OFL.txt`).
- **[rkdeveloptool](https://github.com/rockchip-linux/rkdeveloptool)** by Rockchip (GPL-2.0): used for maskrom recovery. It isn't included; `tools/patch_rkdeveloptool.py` patches a checkout for the Echo Mini.
- **chuqiao ([foxchuqiao](https://github.com/foxchuqiao))**: the first Simplified Chinese translation of the interface (pull request 11), which `assets/lang/zh.txt` starts from. The other language files were written by Claude and no native speaker has reviewed them.
- **velppa ([velppa](https://github.com/velppa))**: the comparison with FiiO's 4.0.0 firmware behind 0.9.1 (issue 12), made with Claude Code.
- The favorite star and the Bluetooth, media and status icons were drawn for AETHER (`assets/fonts/aether-icons`, `assets/ui/svg`).
- **Ilya Shambulin** (Reddit: **u/naughty-duck-**): the UI design that AETHER's look is based on, including the status bar, main menu, Cover Flow and Now Playing layouts. The firmware follows its features and general feel, not its exact pixels.
- **[Claude](https://www.anthropic.com/claude)** by Anthropic: the AI assistant that helped design and write much of AETHER's user interface, tools, tests and documentation, working from the project owner's instructions and reviewed by them.
- **[pid.codes](https://pid.codes)**: the USB vendor ID `1209`.

Snowsky and FiiO are trademarks of their owners. AETHER isn't made, endorsed or supported by FiiO.
