# Changelog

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
