UMVC3 Training Tools is a Windows mod for the PC version of Ultimate Marvel vs. Capcom 3. It adds team editing, reusable practice setups, dummy reactions, and tools for inspecting and adjusting Training mode.

[Installation](#windows-installation) · [Report a bug](#report-a-bug)

This fork builds on the mod by EternalYoshi. Thanks to EternalYoshi, HKHaan, Sheep, Techs, anotak, Ermaccer, and the other contributors. [Original repository](https://github.com/EternalYoshi/UMVC3TrainingToolsInt)

## Windows installation

1. Close the game, download `UMVC3TrainingToolsInt-Setup.exe`, and run it. [GitHub Releases](https://github.com/AzeDev955/UMVC3TrainingToolsInt/releases)
2. The installer searches your Steam libraries. Use **Browse** and select `umvc3.exe` if needed.
3. Choose your language, click **Install**, then click **Play**. You can change the mod's interface language later from the **Language** menu.

The installer adds the x64 ASI Loader if `dinput8.dll` is missing and backs up replaced files in `UMVC3TrainingToolsInt-Backups`. At startup the mod checks GitHub Releases. If you accept an update, it downloads and verifies the installer, closes the game, installs the update, and relaunches the game. Windows may request administrator permission for protected folders.

If the game is set to fullscreen on first launch, the mod opens it in borderless fullscreen so the F4 and F5 windows can use Direct3D. To switch between windowed and borderless fullscreen, use **File → Borderless fullscreen** and restart the game.

### Quick Training and presets

- In the main menu, press **F4** to open **Quick Training**. Choose the stage and three different fighters per team. Expand each fighter's row to choose their assist, one of the six base colors, or an installed **Alternate costume**. Use the arrows to change team order.
- Choose **Start Training** to enter the match. Where both launch methods are supported, the **Direct launch (experimental)** checkbox lets you switch between them. When direct launch is the only compatible route, the panel indicates that it will use it.
- Give the setup a name and choose **Save preset**. To include the starting and reset position and the dummy's reactions, enable **Include exercise settings** and open **Configure exercise**. Choose center or either corner, then configure each reaction's move and delay. Saved exercises support grid moves and custom commands. You can save recording slots separately in the **Recording** tab.
- Choose **Load preset**, then start Training. Use **Update preset** to replace or rename the selected preset, **Save as new** to make a copy, or **Delete preset** to remove it. Older team presets are supported. Files are stored in `%LOCALAPPDATA%\UMVC3TrainingToolsInt\QuickTraining`.
- During a match, press **F5** and open **Preset** to save the current setup or apply a saved preset. When saving an exercise here, choose its reset position and the mod captures the dummy reactions currently configured in **Recording**. You can apply a preset on the current stage. To play on the preset's saved stage, use **F4** from the main menu.
- In **F5 → Teams**, expand the fighter rows to edit the current teams and choose **Apply and reload**. Use **Reset draft** to discard unsubmitted edits. Stop recording or playback before applying team changes.

### Recording and dummy reactions

1. Open **F5 → Recording** and choose one of the five slots. You can record and play back P1, P2, or both. Use the save and load buttons to keep a recording file for either player.
2. To record P2 with P1's controller, choose **Record dummy with my controller**. Reopen **Recording** and choose **Stop recording** to give the controller back to P1.
3. Under **Dummy reactions**, configure what P2 does after hitstun, blockstun, wakeup, or when coming in after a KO. Each reaction can be disabled or use a P2 recording, a grid move, or a custom input. Set its delay from 0 to 120 frames. The incoming reaction can start before P2 lands.
4. For custom inputs, use numpad directions `1–9` and buttons `L M H S A1 A2`. Use `+` for simultaneous buttons, as in `623L+M`, and press **Apply** or **Enter**.

### In-match tools

| Tab | Controls |
| --- | --- |
| **Extra** | Restart at the intro, at **Ready**, or directly into Training. Set horizontal positions for both players, use center and corner presets, enable unlimited X-Factor per player, or move the input display to the left. Adjust game speed or either team's character speed, including the Viewtiful Joe and Vale of Mist slowdown presets. |
| **Status** | Set each fighter's starting health on restart and optionally apply it to red health. Set or lock each team's Hyper Meter and toggle Jamming Bomb's reversed controls per fighter. Turn off **Life Recovery** in the game's pause menu when setting individual health. |
| **Character** | Set Frank West's level, choose and lock Phoenix Wright's evidence and toggle Turnabout, toggle Dark Phoenix, set and lock MODOK's Understanding, Dormammu's spell charges, or Deadpool's teleport count, and break Wesker's glasses now or at restart. Enable unlimited timed transformations for base-game fighters. |
| **Data** | Inspect remaining hitstun and blockstun for each fighter and ground and air hitstun counters. |
| **Incoming** | Practice entries after a KO. Set the KO delay and its X/Y position, use a player's start position or a center/corner shortcut, KO either active fighter on restart, or toggle KO per fighter. Turn off **Life Recovery** in the game's pause menu for these experimental controls. |

Some effects keep their original visual or audio state when set by the mod, including Jamming Bomb, Turnabout, Dark Phoenix, Frank West's level aura, and MODOK's flame. Use **File → Reset Settings To Default** to restore the mod's settings.

Use **Extra → P1 input delay** to add 0–10 battle frames of delay to P1's combat controls during the current session. The default is 0.

### Controller shortcuts

- By default, **View / Select** opens Quick Training from the main menu, **R3** opens the tools window, and **L3** resets Training. Change or disable these shortcuts in **Controller shortcuts**. Bindings are saved in `UMVC3TrainingToolsInt.ini`.
- Hold **left/right** on the D-pad or left stick while resetting to put P2 in that corner. **Down** returns both players to center, and **up** swaps their reset positions. A reset with no direction uses the exercise position if active, or repeats the last directional reset. Before the first directional reset, it uses the positions in **Extra → Positioning**.
- Use the D-pad or left stick to navigate, **A / Cross** to confirm, and **B / Circle** to close a dropdown or the tools window. The mod supports XInput and controllers exposed as XInput through Steam Input. Release the controls after closing a tools window before resuming play.

### Report a bug

1. Reproduce the issue and note the steps, what you expected, and what happened. Include the mod version and any other enabled mods. For input issues, specify whether you used a keyboard or a controller.
2. Open **File → Open logs folder** from the F4 or F5 window. If the window is unavailable, look in `logs` next to `umvc3.exe`, then in `%TEMP%\UMVC3TrainingToolsInt\logs`.
3. Collect the relevant logs.

   - `UMVC3TrainingToolsInt-Teams.log` covers startup, Quick Training, presets, team changes, and restarts.
   - `UMVC3TrainingToolsInt-Recording.log` covers controller input, recording, playback, and dummy reactions. If **File → Open recording logs folder** appears, use it to find this file.
   - If the current log starts after the incident, check the corresponding `.previous.log`. The logs use UTC.

4. Open an issue with your notes and attach the relevant files. If GitHub rejects the `.log` attachments, put them in a ZIP. [GitHub Issues](https://github.com/AzeDev955/UMVC3TrainingToolsInt/issues)

## Build and release

Run `.\installer\Build-Release.ps1` from PowerShell to build Release x64 and verify that the installer contains the compiled ASI. It writes `installer/UMVC3TrainingToolsInt-Setup-vX.Y.Z.exe` using the source version. To package an existing mod ZIP, use `.\installer\Build-Installer.ps1 -ModZip path-to-zip -Tag vX.Y.Z`.

The [release workflow](.github/workflows/release.yml) builds an artifact for PRs to `main` and for manual runs. To publish, update `VersionTag` in `UMVC3TrainingToolsInt/code/ReleaseUpdate.h`, add `changelog/vX.Y.Z.md`, and merge `dev` into `main` via a PR. The workflow tags the release commit and publishes `UMVC3TrainingToolsInt-Setup.exe` for the updater.
