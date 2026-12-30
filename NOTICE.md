# Credits and notices

VI DualSense Audio is an independent experimental mod.

## Upstream projects and references

- **DualSense PS5 Parity** by Chris346logo and contributors (GPL-3.0): the route-6 design that the audio engine adapts. See the attribution comment in `src/dualsense_probe.c`. https://github.com/Chris346logo/dualsense-ps5-parity
- **VISE** by letilav0 (plugin SDK): the HUD and key callback ABI used by `src/overlay.c`. https://github.com/letilav0/VISE
- **DS4 Sound Link** (MIT) by abh1shekbana: the Bluetooth DualShock 4 audio protocol, SBC encoder and HID report code, ported to C. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). https://github.com/abh1shekbana/DS4-Sound-Link
- **SbcSharp / DS4AudioStreamer** (Apache-2.0) by Simon M. (asimonf) and Benjamin Höglinger-Stelzer (Nefarius), credited through DS4 Sound Link. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **NFSU2-SplitScreen** (MIT) by mihaits: the DualShock 4 USB speaker report values (output report `0x05` volume bytes and feature report `E0`). https://github.com/mihaits/NFSU2-SplitScreen
- **DS4-Sound-Link issue #1** by abh1shekbana: a second reference for the USB speaker report values. https://github.com/abh1shekbana/DS4-Sound-Link/issues/1
- **Tequila** by recompdev and Xmarc: the native runtime for build 1.0.2.1 that version 0.8.2 supports. Tequila's upstream credits are in its `ATTRIBUTION.md`. No code from Tequila is included in this repository; the 0.8.2 changes are written against the game executable.
- **VODKA**: the runtime the mod was first developed for and tested on.
- **Original VI DualSense Audio project**: the base this fork starts from (version 0.6.4 in the repository history). Original author: `[add name and link here]`.

## Modifications

- **2026-12-23, 0.8.0 (audio engine 0.0.15 to 0.0.16):** added DualShock 4 support. The USB speaker route follows NFSU2-SplitScreen and DS4-Sound-Link. The Bluetooth transport and SBC encoder were ported from DS4 Sound Link.
- **2026-12-23, 0.8.1 (audio engine 0.0.17):** added a direct hook of the stock mixer output for the VODKA 0.9.x build, which no longer leaves the mixer hook in place.
- **2026-12-29, 0.8.2:** added Tequila (native build 1.0.2.1) support. The mixer hook accepts the hook Tequila installs at the mixer site, either a `jmp [rip]` into a Tequila module or a rel32 jump into executable memory. The mixer site and the Bluetooth write path log the reason for a failure. Bluetooth writes record the last Windows error.

GTA VI, DualSense, DualShock, PlayStation, Rockstar Games, Sony, VODKA, Tequila and VISE are used for identification only. No affiliation or endorsement is implied. Their binaries, sound recordings and artwork are not included.

The previously supplied GPL v3 license is retained. The source archive includes source for the distributed audio and overlay binaries and compilation scripts. The original VI/audio logo is made for this project; it does not reproduce an official game or hardware logo.
