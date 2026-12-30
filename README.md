<div align="center">
  <img src="assets/logo.png" width="144" alt="VI DualSense Audio logo">

  # VI DualSense & Dualshock Audio

  **Selected in-game audio, through your controller speaker.**

  DualSense and DualShock 4 (Bluetooth and USB) speaker support for GTA VI running on VODKA or Tequila. Tested on VODKA 0.7.1–0.7.6 with a DualSense; 0.8.1 adds support for the VODKA 0.9.x mixer; 0.8.2 adds support for Tequila (native build 1.0.2.1).

  ![Version](https://img.shields.io/badge/version-0.8.2-ea6f92)
  ![Platform](https://img.shields.io/badge/platform-Windows%20x64-303040)
  ![License](https://img.shields.io/badge/license-GPL--3.0-blue)

  [Changelog](CHANGELOG.md) · [Build guide](docs/BUILD.md) · [Credits](NOTICE.md)
</div>

## About

**100% vibe-coded.** The mod was developed entirely through AI-assisted vibe coding, with hands-on testing and feedback from the project author.

VI DualSense Audio is an experimental, independent offline mod that routes supported game audio to the DualSense speaker through a Windows audio endpoint. The in-game menu lets you change the output, gain, effects and device without restarting the game.

<img src="assets/menu-preview.png" width="400" alt="English settings overlay preview">

*Preview rendered from the overlay's drawing commands, not an in-game screenshot.*

### Features

- Supported controller audio, including observed phone UI sounds and police scanner audio.
- Three output modes: **DualSense**, **Both**, or **Speakers**. Other game audio remains on your normal output.
- Adjustable speaker gain, Voice Clarity and Dynamic Compression.
- Audio endpoint selection, reconnect and automatic reconnection.
- English settings menu with F11 and optional, hidden developer diagnostics.

Phone conversation voices, navigation prompts and individual sound-category routing are not guaranteed. The current version does not implement full PlayStation audio parity.

## DualShock 4

This build plays the routed game audio through a **DualShock 4** speaker over **Bluetooth** or a **USB cable**. Only the sounds the game sends to the controller go there. Everything else stays on your normal PC output.

| Controller | Connection | Status |
| --- | --- | --- |
| DualShock 4 v2 (CUH-ZCT2) | Bluetooth | Supported, built-in speaker |
| DualShock 4 v1 (CUH-ZCT1) | Bluetooth | Same protocol, untested |
| DualShock 4 v2 (CUH-ZCT2) | USB | Supported, built-in speaker |
| DualShock 4 v1 (CUH-ZCT1) | USB | Not supported: Windows gets no USB audio device from it |
| Sony DUALSHOCK 4 USB Wireless Adaptor | USB dongle | Detected and routed like USB, untested |

### Bluetooth

Windows creates no audio device for a Bluetooth DS4, so the mod streams to it directly. It arms the controller's audio with HID report `0x11`, then sends report `0x17` every 16 ms with four SBC frames of 32 kHz audio. This is the protocol DS4 Sound Link uses. Its encoder and report code were ported to C and checked byte for byte against the original. Silence is sent between sounds so the speaker amplifier stays awake.

1. Pair the controller over Bluetooth as usual (hold Share + PS, then add *Wireless Controller* in Windows Bluetooth settings).
2. Close **DS4 Sound Link** and any other app that streams audio to the controller. Two streams at once garble each other.
3. Optional hardware check, from the folder that `build.ps1` writes to:
   ```powershell
   .\ds4bt-tone.exe
   ```
   You should hear a rising three-note chime, played twice, from the controller. The tool also confirms that every report was accepted and that controller input kept flowing.
4. Install the mod as described in [Installation](#installation), launch the game, press **F11**, and set **Audio output** to **Controller**. The Device page shows *DualShock 4 (Bluetooth)*.

| INI key | Function |
| --- | --- |
| `Bluetooth` | `1` (default) uses a Bluetooth DS4 when no USB controller endpoint is found. `2` always uses Bluetooth. `0` turns it off. |
| `DS4BluetoothVolume` | Speaker volume in the arm report, 0 to 127. The default 110 matches DS4 Sound Link. |
| `DS4BluetoothHeadset` | `1` sends the audio to the 3.5 mm jack instead of the built-in speaker. |
| `GainPercent` | Software gain, as for the DualSense. Output is capped at DS4 Sound Link's 0.85 peak level to avoid crackle. |

### USB

A wired DS4 v2 appears in Windows as a 2-channel 32 kHz playback device named *Wireless Controller*. When the stream starts, the mod sets the speaker volume with output report `0x05` and sends feature report `E0 00 03`, which sends that device's right channel to the built-in speaker. When the stream stops while the game is running, it sends `E0 00 00` to give the audio back to the headset jack.

1. Connect the USB cable. Keep your normal speakers or headset as the Windows **default** output, or the whole game mix plays on the controller.
2. Set `DS4SpeakerVolume` (0 to 79) if needed. `HardwareVolume` applies to the DualSense only.

If both a USB controller endpoint and a Bluetooth DS4 are present, the USB endpoint wins unless `Bluetooth=2`.

### DualShock 4 limitations

- The Bluetooth arm report switches the lightbar off and stops rumble once, exactly as DS4 Sound Link does. Any app that sets the lightbar turns it back on.
- Audio streaming uses more controller battery.
- If you quit the game while a USB DS4 is in speaker mode, send feature report `E0 00 00` to return audio to the jack, or reconnect the controller.
- DS4Windows in exclusive mode, or another app holding the controller exclusively, blocks the mod. The log then shows `HID open error`.
- Another tool that sends its own controller reports could overwrite the speaker volume. If sound stops when rumble starts, close that tool to test.
- The Bluetooth transport was tested on a DS4 v2 with `ds4bt-tone.exe`. In-game behaviour on the latest build is not yet confirmed.

Advanced: `EndpointName=` sends the audio to any other named playback device instead, on every channel and with no controller commands.

## Requirements

- Windows x64, and one of:
  - **VODKA** (**tested versions: 0.7.1–0.7.6**, as reported by the project author; 0.8.1 also hooks the VODKA 0.9.x mixer, first tried on 0.9.2), or
  - **Tequila** native build, game build **1.0.2.1** (`native\tequila.exe`, COFF timestamp `0x6AF783D4`). Support was added in 0.8.2.
- Matching Xbox title build **1.0.2.1** for either runtime.
- A compatible VISE installation with HUD/key plugin support (ABI 1.4).
- A DualSense with an active Windows playback endpoint, or a DualShock 4 on Bluetooth, or a DualShock 4 v2 (CUH-ZCT2) on USB.
- For a Bluetooth DualSense, a separately configured audio bridge exposing a working controller speaker endpoint is required. Bluetooth is built in for the DualShock 4 only.

Compatibility outside the tested versions, with other game builds, launchers, controllers or mod combinations has not been established. Offline play only.

### Tequila notes

- The 0.8.2 mixer hook accepts the mixer hook that Tequila installs at the same site: either a `jmp [rip]` into a Tequila module, or a rel32 jump into executable memory. Without this, the mod stopped before it probed for a DualShock 4.
- The mod log (`mods\VI-DualSenseAudio.log`) shows the chained hook, for example `Chained existing rel32 mixer jump; region type=0x20000`. If it shows `not chainable`, the log also records the bytes found at the mixer site.
- Tequila's own DualSense speaker (`LARP_DS_SPEAKER`) is separate. It drives DualSense controllers only.

## Installation

1. Close the game completely. Back up the existing mod files, if any, outside the game's mod directories.
2. Make sure [VISE](https://github.com/letilav0/VISE) is already installed in your game folder (the folder that contains `vodka.exe` or `tequila.exe`). If it is missing, install VISE before installing this mod.
3. Download the matching installation ZIP from the repository's **Releases** section.
4. Extract the `mods` and `plugins` folders into the game folder:
   ```text
   <game folder>/                  (contains vodka.exe or tequila.exe)
   ├── mods/
   │   ├── VI-DualSenseAudio.dll
   │   └── VI-DualSenseAudio.ini
   └── plugins/
       └── VI-DualSenseOverlay.asi
   ```
5. Check that `vise.ini` includes `enable_overlay = true` under `[vise]`.
6. Connect your controller, check that its audio device works in Windows, then launch the game.
7. Press **F11**, select **Controller** as the audio output, and adjust the gain if necessary.

**Updating from 0.6.0–0.6.3:** replace only `plugins/VI-DualSenseOverlay.asi`. Keep your working audio DLL and INI. Old gamepad-navigation and input-blocking settings are ignored by this release. Do not leave duplicate copies of the plugin.

### Menu controls

| Key | Action |
| --- | --- |
| F11 | Open / save and close |
| Up / Down | Select a setting |
| Left / Right | Change its value |
| Enter | Confirm or open a submenu |
| Backspace | Return to the main menu |

Esc is deliberately ignored by the mod. **Gameplay is not paused or blocked when the menu is open.** Use the keyboard in a safe in-game location; controller navigation has been deferred.

### Audio settings

| Setting | Function |
| --- | --- |
| Audio output | Controller speaker, both outputs, or normal speakers for supported routed audio |
| Volume | Software gain (100% is unity; increase gradually to avoid distortion) |
| Voice clarity | Optional speech-oriented sound processing |
| Dynamic compression | Reduces differences between quiet and loud parts |
| Device | Select the compatible playback endpoint and configure reconnect |

## Troubleshooting

- **No sound:** check the DualSense playback endpoint in Windows, use USB, try Device → Reconnect / rescan, and check the audio output mode.
- **Bluetooth interruptions:** try USB; simultaneous Bluetooth audio devices may affect playback.
- **Bluetooth DualShock 4 silent:** run `ds4bt-tone.exe` with the game closed. In `mods/VI-DualSenseAudio.log`, look for `Endpoint kind (4 = DualShock 4 Bluetooth)=4`, `Bluetooth audio armed` and a `Bluetooth failed ticks` count near 0. If you see `No Bluetooth DualShock 4 found`, check that the controller is paired and connected, and that DS4 Sound Link is closed. If you see `Last Bluetooth write error=`, that line gives the Windows error code for the failed write.
- **USB DualShock 4 silent:** check `mods/VI-DualSenseAudio.log` for `Endpoint kind (1 DualSense, 2 DualShock 4, 3 bridge)=2` and `DS4 speaker route E0 00 03=0x0000000000000001`. If the route line is missing or ends in `0000`, close DS4Windows or other controller tools and use Device → Reconnect. If no *Wireless Controller* endpoint is found, the pad is on Bluetooth or is a first-model DS4.
- **Tequila: DualShock 4 not detected:** check the log for `Chained existing rel32 mixer jump` or `Chained existing mixer`. If it reads `not chainable`, the log shows the bytes at the mixer site, and the game build should be checked against `profiles\1.0.2.1.json` in the Tequila folder.
- **Menu missing:** check the ASI installation path, VISE overlay setting and `vise.log`.
- **Crash or incompatible build:** remove this mod's DLL and ASI while the game is closed and restore backups. The audio module uses build-specific in-process patches.

For a bug report, include the mod and game versions, game build, USB/Bluetooth connection, audio endpoint, steps to reproduce, and relevant excerpts from `mods/VI-DualSenseAudio.log` and `vise.log`. Review logs for personal information before posting.

## Development

This repository contains the audio and overlay source, the default configuration template, and the Windows build script. See the [build guide](docs/BUILD.md).

The audio core is version **0.0.17**. The overlay is version **0.7.0**. The package version is **0.8.2**.

### Roadmap

- [ ] Native controller navigation and safe game-input isolation.
- [ ] Independently selectable audio categories.
- [ ] More reliable routing for phone conversation and navigation voices.
- [ ] Wider build and Bluetooth compatibility testing.

## Community feedback

Feature ideas, suggestions and reports of missing sounds are welcome! Open an issue in the repository to share your feedback.

If you have played GTA VI on PS5, please tell us which sounds are actually played through the DualSense speaker in the original game. Describe the sound and the specific gameplay event that triggers it, and whether it is also audible on the main speakers. Your observations will help us bring the mod closer to the original PS5 experience.

## Credits and license

GPL-3.0; see [LICENSE](LICENSE). Full credits are in [NOTICE.md](NOTICE.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Short version:

- **Route-6 design:** [DualSense PS5 Parity](https://github.com/Chris346logo/dualsense-ps5-parity) by Chris346logo and contributors (GPL-3.0).
- **HUD and key ABI:** [VISE](https://github.com/letilav0/VISE) by letilav0.
- **DualShock 4 Bluetooth protocol and SBC encoder:** [DS4 Sound Link](https://github.com/abh1shekbana/DS4-Sound-Link) (MIT), with the SBC code from SbcSharp (Apache-2.0).
- **DualShock 4 USB speaker route bytes:** [NFSU2-SplitScreen](https://github.com/mihaits/NFSU2-SplitScreen) by mihaits (MIT).
- **Runtimes:** VODKA, and Tequila by recompdev and Xmarc. Tequila's upstream credits are in its `ATTRIBUTION.md`.

Independent fan project, not affiliated with Rockstar Games, Sony or the VODKA, Tequila or VISE developers. No game files, game artwork, audio assets, launcher binaries or third-party bridge are included.
