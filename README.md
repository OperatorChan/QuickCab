# QuickCab for Dirt Town

**[Download QuickCab 1.3 for Windows x64](https://github.com/OperatorChan/QuickCab/raw/refs/heads/main/downloads/QuickCab-1.3-MP.zip)** · [Loader 4.1.4](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.4) · [Plain-text instructions](INSTALL.txt)

Press **Tab** to see the drivable vehicles on your current site, who’s driving each one and who's riding along. Select a free seat and the camera cuts to it as soon as Dirt Town gives you control. The camera change applies to QuickCab switches in chase and cab views.

**Target game** — Dirt Town 0.2.0, Steam public build **27535554** (`8bc760ee0dcf`). QuickCab checks the build before enabling seat switching. Multiplayer is in beta.

## Install or upgrade

1. Close Dirt Town and back up your profiles. In your Steam Library, right-click **Dirt Town → Manage → Browse local files**. Keep the folder containing `dirttown.exe` open.
2. Already using Dirt Town Mod Loader 4.1.4? Skip to step 3. Otherwise, extract the [loader’s player ZIP](https://github.com/veilednet/DirtTownModLoader/releases/download/v4.1.4/DirtTownModLoader_4.1.4.zip). Back up any existing `version.dll`, then copy the loader’s `version.dll` beside `dirttown.exe`.
3. Extract **QuickCab-1.3-MP.zip** outside the game. Copy its **mods** folder into the game folder. Merge folders if prompted. When upgrading, replace only `QuickCab.dll` and `mod.toml` inside `mods\QuickCab`. Keep your settings and move older QuickCab ZIPs out of `mods`.
4. Start the game. Check `mods\modloader.log` for `QuickCab: 1.3.0 ready` and `Camera support: ready`. Load a site and press **Tab**.

The finished layout should include these four files.

```text
Dirt Town\dirttown.exe
Dirt Town\version.dll
Dirt Town\mods\QuickCab\QuickCab.dll
Dirt Town\mods\QuickCab\mod.toml
```

This unofficial mod runs native code. Only install DLLs you trust. QuickCab installs locally through the loader. Steam Workshop subscriptions and the game's MODS screen won't install its DLL. Use the download above for play. GitHub’s **Code → Download ZIP** includes the full source tree.

## Controls

| Input | Action |
| --- | --- |
| **Tab** | Open or close the vehicle list |
| **Click** a free row | Request that driver's seat |
| **↑ / ↓** then **Enter** | Select a vehicle and request its seat |
| **Hover** over a row | Read long names and the full passenger list |
| **Esc** | Close the list |
| **Ctrl + Tab** with the list closed | Request the previous available vehicle |

Park first. QuickCab leaves braking and engine controls to you. The picker lists spawned drivable vehicles, including compatible Workshop machines. Equipment in storage and attachments without a driver's seat are excluded.

## Multiplayer and eight-player lobbies

Each player who wants the shortcut installs QuickCab and the loader on their own PC. Use the same game build throughout the session. If you already use **Dirt Town More Players**, keep that setup separate and follow its version-specific host and guest instructions. QuickCab reads the session roster and leaves the player limit alone. Use only one player-limit mod at a time.

- A guest may see **Waiting for host**. The camera stays put until Dirt Town grants control. If two people choose the same vehicle, the game decides who gets the seat.
- The picker refreshes while open and checks the chosen seat again before entering. **Syncing...** means occupancy data is incomplete. Missing names fall back to a player number or **You**.
- The automated tests simulate a host and seven guests, including the eighth player driving, a last-second seat conflict, seven long passenger names, and the camera after approval. A live eight-player session and the in-game camera transition still need verification.

**Quick check for your group** — Use a backed-up private site. Park two machines far apart. Have the eighth player start on foot, confirm they can see the host’s name on the occupied machine, and choose the free one. Confirm the camera cuts on approval and the host sees the new driver. Try a passenger seat and check the tooltip.

## Settings and troubleshooting

Close the game, edit `mod_configs\QuickCab.ini` and restart. If you upgraded and a line is missing, you can add it.

```ini
instant camera = true
show names = true
shift reverse = false
```

- To restore the usual camera travel, set `instant camera = false`. The `show names` setting controls the switch notification. The driver list still shows names.
- Enable `shift reverse` only after moving Steam’s **Shift + Tab** overlay shortcut.
- If Tab does nothing, check the folder layout, loader version, game build and QuickCab lines in `mods\modloader.log`. If the camera check fails, the picker can still work with the original camera.
- To disable, close the game and rename `mods\QuickCab` to `mods\_QuickCab`. To uninstall, move that folder out of the game. Keep the loader if other mods use it.

## Build and test

From the repository root in an **x64 Native Tools Command Prompt** with Visual Studio C++20 tools and a Windows SDK, run the following command.

```bat
source\build.cmd
```

To check the seat and camera signatures against a local game executable as well, use `source\build.cmd "D:\SteamLibrary\steamapps\common\Dirt Town\dirttown.exe"` with your own path. The build runs the simulated tests and writes `mods\QuickCab\QuickCab.dll` on success. No game files are included.

**Player ZIP SHA-256**

```text
c7b90d3b2dc6dd3875e4d0ac2b5cc75e9011d82c9d108a9a63ad529f6cec8f30
```

QuickCab uses the [Dirt Town Mod Loader SDK](source/SDK-LICENSE.txt) by veilednet and [Dear ImGui](source/imgui/LICENSE.txt) by Omar Cornut and contributors. Their MIT notices are included in the player ZIP.
