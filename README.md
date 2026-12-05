# Omega COOP

![Arma Reforger co-op gameplay](media/coop-showcase.gif)

Arma Reforger's **Operation Omega** singleplayer campaign, converted so you can play all five missions in **co-op**.

| # | Mission | What changed for COOP |
|---|---|---|
| 1 | Insertion | Starts at the helicopter crash. Every player spawns with the mission loadout. |
| 2 | Steal | Deploy menu (Alpha / Bravo). Radio checks use the closest player. |
| 3 | Villa | Deploy menu (Alpha / Bravo / Charlie). The rescue cutscene is cut: any player's rescue action completes the task. |
| 4 | Sabotage | Deploy menu. The AI squad and the setup run once per team. Every deploy gets a backpack, 5× M112 and an M34. Extraction needs every living player on board. |
| 5 | Hill | The start runs once per team. Leaving the hill only fails the mission when *every* living player is away from the radio. The ending cutscenes are cut: you win 12 s after the "Mission ending" line. |

What applies to all missions:

- Dead players respawn after 20 s, next to a living teammate when one is alive.
- The mission fails only when the **whole team** is down at the same time.
- Mission voice-over plays for everyone, and objectives that end after a voice line (e.g. the Insertion, Steal and Villa endings) also finish on a dedicated server.
- No replication kicks ("RplCreationError"): every mission passes a server + client join test.

## Requirements

- **Arma Reforger** (Steam) for every player.
- The **same version of this repo** on every machine. The game checks that the mod matches.
- To host: port **2001/UDP** open, or a LAN / VPN such as Tailscale, ZeroTier or Radmin.

## Install

1. Download this repo (green **Code** button → *Download ZIP*) or `git clone` it.
2. Keep the `OmegaCoop` folder **next to the two `.bat` files**.

   You can also copy `OmegaCoop` to `Documents\My Games\ArmaReforgerWorkbench\addons\`. The launchers look in both places.

The launchers find Arma Reforger through the Steam registry and the usual library folders. If they can't find it, they ask for the path.

## Play

**Host:** run `Host Omega COOP.bat` and pick a mission (1–5). The game starts as a listen server on port 2001.

**Everyone else:** run `Join Omega COOP.bat` and type the host's IP. Add `:port` only if the host changed it.

### Dedicated server

```powershell
& "<Steam library>\steamapps\common\Arma Reforger Server\ArmaReforgerServer.exe" `
  -gproj "<repo>\OmegaCoop\OmegaCoop.gproj" `
  -server "Worlds/OMC_Insertion/OMC_Insertion.ent" `
  -MissionHeader "{A0F82A77611B676E}Missions/OMC_Insertion.conf" -nothrow
```

Take the world and header for each mission from `Host Omega COOP.bat`.

## Known limitations

- **Cutscenes are cut.** Reforger cutscene actors can't be replicated cleanly yet. Making them local leaves clients without meshes.
- **Voice-over plays for every player.** A few scripted checks (e.g. friendly-fire VO, notoriety targets) still look at the first player who joined.
- There is no in-game restart. To retry, the host starts the mission again.
- Only Insertion has been played start to finish with two players. The other four pass join tests and were played through, but have had less real-team testing. Please open an issue if something breaks.

## For modders

- `OmegaCoop/`: the Workbench project. Open `OmegaCoop.gproj` in Arma Reforger Tools. Scripts are in `Scripts/Game/OmegaCoop/`.
- `docs/CONVERSION_PROCEDURE.md`: the step-by-step procedure used to turn a singleplayer Scenario Framework mission into COOP. It includes the replication pitfalls.
- `tools/`:
  - `pak.mjs` reads the game's paks (find / read / grep / dump).
  - `rplcheck.mjs` lists placed objects that would kick clients.
  - `join_test.sh` runs a dedicated server and a client and reports replication errors.
  - `win.ps1` and `game.ps1` are window and screenshot helpers.
  - Set `REFORGER_GAME` / `REFORGER_SERVER` if your install isn't in the default Steam folder.

## License

The scripts, tools, launchers and docs are under the [MIT License](LICENSE).

The mission and world data is derived from Bohemia Interactive's Operation Omega and is **not** covered by MIT. See [NOTICE](NOTICE).

This project is not affiliated with or endorsed by Bohemia Interactive.
