# Known issues

## Hardware limits
- A short crackle can still be heard when a new sound starts in USB DAC mode after a pause (mostly noticed with Windows' sound test). This comes from the Echo's hardware and cannot be fixed in firmware.
- Bluetooth sound quality on the Echo is poor, also because of its hardware.

## Values not yet checked on an Echo
- The battery percentage uses a voltage curve taken from the Echo Mini and is unverified on the Echo. One player shut off while showing 100 percent and would not turn on again until it was plugged in. FiiO's own firmware behaved the same way afterwards, so a worn battery is the likely cause, but the percentage itself has not been calibrated.
- The volume floors and the 4.4 mm balanced output are tuned for the Echo Mini and have not been checked on an Echo.

## Display and text
- Portrait mode works, but its layouts are basic. Better portrait support is planned for the second release.
- A few rare letters (for example some extended Cyrillic ones) are too large for the 20 px list font and show as a question mark.
- Menu text in Chinese, Japanese and Korean is drawn at 16 px, so it looks smaller than the Latin text beside it.
- The translations added for this release were written with the help of Claude and have not been checked by native speakers. Debug & Tuning stays in English.

## Planned for the quality of life update
- Switching USB mode while the cable is plugged in does not take effect until you plug in again.
- Not supported yet: HE-AAC and APE files, ReplayGain, a parametric equalizer, audiobook playback speed, lyrics file-name matching and offset tags, and SD card access while in USB DAC mode.
- Browsing while covers are still being built after a scan is not supported yet.
