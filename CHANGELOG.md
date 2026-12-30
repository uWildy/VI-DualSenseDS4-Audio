# Changelog

## 0.8.2 — tequila-win64 compatibility
- The mixer chain accepts a jump into any tequila module (`\tequila*`) as well as VODKA's `vodka.exe`. Before, the check was VODKA-only, so on tequila 0.8.2 the chain failed silently and the log ended with "Stock mixer hook not safely chainable".
- The mixer chain also accepts an existing rel32 (`E9`) jump whose target is committed executable memory, when bytes 5 to 13 of the site are `CC` padding. Tequila's build had such a jump at the mixer site, which blocked the Bluetooth probe.
- The first mixer-hook failure is logged once with the reason and the 14 bytes found at the mixer site (`Mixer entry bytes 0..7=`, `6..13=`), so the next in-game log shows what tequila has there.
- When Bluetooth writes fail, the log now records the last write error (`Last Bluetooth write error=`).
- Signatures for tequila `native\tequila.exe` (timestamp 0x6AF783D4, build 1.0.2.1) were checked and match all route, scanner and mixer sites.

## 0.8.1 — VODKA 0.9.x mixer hook
- Audio engine 0.0.17. VODKA 0.9.x no longer hooks the game's mixer output, so 0.0.16 stopped with "Stock mixer hook not safely chainable" and the overlay showed the controller as disconnected. If the VODKA 0.7.x hook has not appeared after 5 seconds, the engine now hooks the stock function directly. It moves the function's first 17 bytes to a trampoline. The VODKA 0.7.x chain path is unchanged.
- The log line `Hooked stock mixer output directly; trampoline=` shows that the direct hook was used.

## 0.8.0 — DualShock 4 Bluetooth (unofficial)
- Audio engine 0.0.16 streams the routed speaker feed to a Bluetooth DualShock 4 with no extra app. It arms the audio with report 0x11 and sends report 0x17 (4 SBC frames, 32 kHz) every 16 ms on a high-resolution timer. It disarms when the stream stops.
- The SBC encoder, CRC and report framing are a C port of DS4 Sound Link. `tests/ds4bt_test.c` checks that the output is byte-identical to the C# original. ffmpeg decodes it at 63.7 dB SNR.
- The playback loop is now a shared render core used by both the WASAPI endpoint and the Bluetooth sink. The DualSense and USB paths behave as before.
- New INI keys: `Bluetooth` (0/1/2), `DS4BluetoothVolume` (0..127), `DS4BluetoothHeadset`.
- New `ds4bt-tone.exe` plays a chime on a Bluetooth DS4 and reports write and input statistics.
- Added `THIRD_PARTY_NOTICES.md` (DS4 Sound Link, MIT; SbcSharp, Apache-2.0).

## 0.7.0 — DualShock 4 adaptation (unofficial)
- Audio engine 0.0.15 drives a USB DualShock 4 v2 (CUH-ZCT2) speaker. It accepts the 2-channel *Wireless Controller* / *DUALSHOCK 4* endpoint, sets the speaker volume with output report 0x05 and routes the right channel to the speaker with feature report E0 00 03. It sends E0 00 00 when the stream stops.
- Resamples the 48 kHz feed to the endpoint rate (32 kHz on a DS4) through the existing interpolator, with the phase kept across WASAPI packets and a 3-tap anti-alias filter. The DualSense path is unchanged at 48 kHz.
- New INI keys: `DS4SpeakerVolume` (0..79) and `EndpointName` (a named bridge device, for Bluetooth through an external streamer).
- Overlay 0.7.0: the output and title labels say *Controller* instead of *DualSense*.
- `tools/windows/ds4-speaker-route.ps1` routes a USB DS4 to its speaker or headset jack by hand.
- `build.ps1` falls back to `ld.lld -flavor link` when `lld-link` is missing (LLVM-MinGW).
- New `tests/resample_test.c`. Not yet tested on hardware or in the game.

## 0.6.4 — pre-release
- Prepare a clean public source repository and installable distribution.
- Return to keyboard-only navigation. Remove experimental controller reads, GameInput hooks and gameplay input masking from the shipped overlay.
- Plain F11 opens/saves/closes; Backspace returns from submenus; Esc is ignored.
- Keep the English audio settings and hidden developer tools.
- Audio engine retained byte-for-byte from 0.6.3 (internal version 0.0.14).
- Linux mock UI and audio-math tests pass. Runtime testing of this overlay is pending.

## 0.6.3 — development
- Ignore Escape; F11 closes all pages.
- Experimental controller navigation and input isolation were not reliable in the target environment.

## 0.6.0–0.6.2 — development
- English UI, compact main settings, diagnostics opt-in.
- Experimental controller support and input masking.

## 0.0.1–0.0.15 — prototypes
- Endpoint diagnostics, native audio routing, buffered playback, gain, output selection, device controls and audio survey tools.
