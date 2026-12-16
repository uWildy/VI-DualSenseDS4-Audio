<div align="center">
  <img src="assets/logo.png" width="144" alt="VI DualSense Audio logo">

  # VI DualSense Audio

  **Selected in-game audio, through your controller speaker.**

  DualSense speaker support for GTA VI running on VODKA. Tested on VODKA 0.7.1–0.7.6.

  ![Version](https://img.shields.io/badge/version-0.6.4-ea6f92)
  ![Platform](https://img.shields.io/badge/platform-Windows%20x64-303040)
  ![License](https://img.shields.io/badge/license-GPL--3.0-blue)

  [Русский](README.ru.md) · [Changelog](CHANGELOG.md) · [Build guide](docs/BUILD.md)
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

## Requirements

- Windows x64, VODKA (**tested versions: 0.7.1–0.7.6**, as reported by the project author), matching Xbox title build **1.0.2.1**.
- A compatible VISE installation with HUD/key plugin support (ABI 1.4).
- A DualSense with an active Windows playback endpoint. USB is recommended.
- For Bluetooth, a separately configured audio bridge exposing a working controller speaker endpoint is required; Bluetooth audio is not built into this mod.

Compatibility outside the tested VODKA range, with other game builds, launchers, controllers or mod combinations has not been established. Offline play only.

## Installation

1. Close the game completely. Back up the existing mod files, if any, outside the game's mod directories.
2. Make sure [VISE](https://github.com/letilav0/VISE) is already installed in your VODKA directory. If it is missing, install VISE before installing this mod.
3. Download the matching installation ZIP from the repository's **Releases** section.
4. Extract the `mods` and `plugins` folders into your VODKA root:
   ```text
   VODKA/
   ├── mods/
   │   ├── VI-DualSenseAudio.dll
   │   └── VI-DualSenseAudio.ini
   └── plugins/
       └── VI-DualSenseOverlay.asi
   ```
5. Check that `vise.ini` includes `enable_overlay = true` under `[vise]`.
6. Connect your controller, check that its audio device works in Windows, then launch the game.
7. Press **F11**, select **DualSense** as the audio output, and adjust the gain if necessary.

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
- **Menu missing:** check the ASI installation path, VISE overlay setting and `vise.log`.
- **Crash or incompatible build:** remove this mod's DLL and ASI while the game is closed and restore backups. The audio module uses build-specific in-process patches.

For a bug report, include the mod and VODKA versions, game build, USB/Bluetooth connection, audio endpoint, steps to reproduce, and relevant excerpts from `mods/VI-DualSenseAudio.log` and `vise.log`. Review logs for personal information before posting.

## Development

The project includes the full audio and HUD source, configuration template, Windows LLVM build script, Linux overlay build script and simulation tests. The audio core retains its internal version **0.0.14**. The public package/overlay version is **0.6.4**.

See [build instructions](docs/BUILD.md), [test results](docs/TESTS.txt) and [developer diagnostics (Russian)](docs/DEBUG.ru.txt).

### Roadmap

- [ ] Native controller navigation and safe game-input isolation.
- [ ] Independently selectable audio categories.
- [ ] More reliable routing for phone conversation and navigation voices.
- [ ] Wider build and Bluetooth compatibility testing.

## Community feedback

Feature ideas, suggestions and reports of missing sounds are welcome! Open an issue in the repository to share your feedback.

If you have played GTA VI on PS5, please tell us which sounds are actually played through the DualSense speaker in the original game. Describe the sound and the specific gameplay event that triggers it, and whether it is also audible on the main speakers. Your observations will help us bring the mod closer to the original PS5 experience.

## Credits and license

GPL-3.0; see [LICENSE](LICENSE). The route-6 approach was adapted from [DualSense PS5 Parity](https://github.com/Chris346logo/dualsense-ps5-parity) by Chris346logo and contributors. The HUD uses the [VISE plugin SDK](https://github.com/letilav0/VISE). See [NOTICE](NOTICE.md).

Independent fan project, not affiliated with Rockstar Games, Sony or the VODKA/VISE developers. No game files, game artwork, audio assets, launcher binaries or third-party bridge are included.
