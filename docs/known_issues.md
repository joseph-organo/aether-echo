# Known issues

## Audio
- A short crackle can still be heard when a new sound starts in USB DAC mode after a pause (mostly noticed with Windows' sound test).
- Bluetooth sound quality on the Echo is poor. It has not been investigated.

## Hardware values not yet checked on an Echo
- The battery percentage uses a voltage curve taken from the Echo Mini and is unverified on the Echo. One player shut off while showing 100 percent and would not turn on again until it was plugged in. FiiO's own firmware behaved the same way afterwards, so a worn battery is the likely cause, but the percentage itself has not been calibrated.
- The volume floors and the 4.4 mm balanced output are tuned for the Echo Mini and have not been checked on an Echo.

## Display and text
- Portrait mode works, but its layouts are basic. Better portrait support is planned as an update.
- A few rare letters (for example some extended Cyrillic ones) are too large for the 20 px list font and show as a question mark.
- Menu text in Chinese, Japanese and Korean is drawn at 16 px, so it looks smaller than the Latin text beside it.
- Only the section titles added in this release are English-only. The other 13 languages fall back to English for them.
- Switching USB mode while the cable is plugged in does not take effect until you plug in again.

## Not yet supported
- HE-AAC and APE files, ReplayGain, a parametric equalizer, audiobook playback speed and SD card access while in USB DAC mode.
