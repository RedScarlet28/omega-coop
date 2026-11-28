# Operation Omega → COOP: mission conversion procedure

Worked out on mission 1 (Insertion, tested with two players) and missions 2–5 (Steal, Villa, Sabotage, Hill, join-tested), 2026-10-29 / 11-04.
All five are converted; keep this as the reference for fixes and for other SF missions.

## Paths

| What | Where |
|---|---|
| Game | `<Steam library>/steamapps/common/Arma Reforger` (tools read `REFORGER_GAME`) |
| Workbench | `<Steam library>/steamapps/common/Arma Reforger Tools` |
| Dedicated server | `<Steam library>/steamapps/common/Arma Reforger Server` (tools read `REFORGER_SERVER`) |
| Mod | `OmegaCoop/` in this repo (GUID A991EDFD62ED0D2B, prefix OMC) |
| Tools | `tools/`: `pak.mjs`, `rplcheck.mjs`, `join_test.sh`, `game.ps1`, `win.ps1` |
| Launchers | repo root: `Host Omega COOP.bat`, `Join Omega COOP.bat` |

## What is already shared by every mission (do not redo)

All in `OmegaCoop/Scripts/Game/OmegaCoop/`. They switch on only when the world's game mode has
`OMC_CoopGameModeComponent`, so the original SP missions are untouched.

- `OMC_CoopGameModeComponent.c` – the COOP marker. Ends the mission with the death screen when every player is dead (checks 3 s after a death).
- `OMC_DeathGameOverManagerComponent.c` – stops the SP "you died → game over" when the COOP component exists.
- `OMC_CoopSpawnLogic.c` – auto spawn with a forced faction and loadout, 20 s respawn, respawns next to a living teammate (their `SCR_PlayerSpawnPoint`), otherwise on the mission's spawn points.
- `OMC_ScenarioFrameworkArea.c` + `OMC_ScenarioFrameworkSystem.c` – **the join fix**. They defer the Scenario Framework start by 1 s / 2 s.
  Without them, the host spawns triggers while the world is still loading and every client is kicked with "Inconsistent item table".
  BI's own SP worlds have this bug, so every Omega mission needs it, and both scripts are needed.
- `OMC_ScenarioFrameworkGetClosestPlayer.c` – SF getter: the living player closest to another getter's entity (no getter → first living player).
  Swap it in for `SCR_ScenarioFrameworkGetPlayerEntity` wherever an objective check should count any player (see step 3).
- `OMC_ScenarioFrameworkActionOncePerTeam.c` – SF action: runs its actions only the first time any action with the same key fires (see step 3).
- `OMC_DeathScreenUIComponent.c` – hides Restart/Load on the death screen in networked COOP.

## Procedure per mission

Mission data: header `Missions/Scenario0X_*.conf`, world `worlds/SP/Story/Scenario0X_*/Scenario0X_*.ent`.
The worlds are binary (EBIN) sub-scenes of `worlds/SP/Story/SharedMilitaryPresence/SharedMilitaryPresence.ent`.

### 1. Make the world copy
A sub-scene can't store edits to entities of its parent, so the mission world has to be copied whole.

1. Copy `Worlds/OMC_Insertion/OMC_Insertion.ent` (a 6-line text sub-scene of SharedMilitaryPresence) to `Worlds/OMC_<Name>/OMC_<Name>.ent`,
   then `wb_resources register` it with its full disk path. This creates the `.meta` with a new GUID.
2. Extract the original and overwrite our `.ent` with it (the `.meta` and its GUID stay):
   `node pak.mjs dump <tmp> worlds/SP/Story/Scenario0X_Name/Scenario0X_Name.ent`
3. `wb_open_resource` the world, nudge any entity with `wb_entity_modify move` (a save without a change may write nothing), then `wb_save`.
   Workbench writes the mission as text to `OMC_<Name>_default.layer` (150 KB–1 MB). Undo the nudge in the text when you edit it.
   - The next time Workbench loads the world it asks "File data structure of the world is obsolete… change it now?". Answer **Yes**:
     it moves the layer to `OMC_<Name>_Layers/default.layer` and keeps the content. It's a Qt dialog, so click it (`win.ps1` lists it).
   - `wb_open_resource` "times out" after 10 s but the world keeps loading. Check with `wb_state` afterwards.
   - It once crashed Workbench, so save often.
   - If a dialog appears (Register Resource, assertion, Script Authorization), it blocks the MCP bridge. Close it with `win.ps1`, or have the user click it.

### 2. Edit the game mode (`GameModeSF_SinglePlayer1` in default.layer)
- Add the components below. Use new unique `{16 hex}` IDs; the ones from Insertion are `7C3A51E09B2D4F18`, `…27`, `…36`.
  ```
  OMC_CoopGameModeComponent "{…}" {
  }
  SCR_PlayerSpawnPointManagerComponent "{…}" {
   m_SpawnPointPrefab "{F6CAD21EDD2D1964}Prefabs/MP/Spawning/PlayerSpawnPoint.et"
   m_bDeployableSpawnPointsEnabled 0
  }
  ```
- `SCR_GameModeHealthSettings`: `m_bPermitUnconsciousness 1`, so downed players can be revived.
- Respawn: depends on how the SP mission spawns the player.
  - **Fixed start, no menu** (Insertion): in `SCR_RespawnSystemComponent` set `m_SpawnLogic OMC_CoopSpawnLogic` with `m_sForcedFaction "US"` and `m_sForcedLoadout "<loadout name>"`.
  - **Deploy menu** (`SCR_MenuSpawnLogic`, inherited from the GameModeSF_SinglePlayer prefab when the layer has no `SCR_RespawnSystemComponent`; Steal, and per the survey Villa and Hill):
    keep the menu, so players pick role and start point, and add
    `SCR_RespawnTimerComponent "{…}" { m_fRespawnTime 20 }`. The player spawn points from `SCR_PlayerSpawnPointManagerComponent` show up in the menu, so dead players can deploy on a teammate.
- If the world has an `SCR_DeathGameOverManagerComponent`, leave it; the modded class already stops it in COOP.

### 3. Fix the mission start
- **Cutscenes** (`PlayCinematic` actions):
  - A `CinematicEntity` timeline can fire the cinematic component's `m_aDebugActions` by name (Hill: grenade at the first player, player animations, the VICTORY end). Cutting the cutscene cuts those too, so re-add the ones that matter (Hill: `WaitAndExecute 12 s → EndMission VICTORY`).
  - Don't hang mission-critical actions on a `VoiceOverPlay*` `m_aActions`: its actor is usually the first player and the chain stops if that getter fails.
  - The CinematicEntity is not replicated, so cut the cutscenes or let them play only on the host.
  - Move what ran on "cinematic finished" into a `SCR_ScenarioFrameworkActionWaitAndExecute` with a delay of 1 s. Running those actions directly in the same activation crashes with "Recursive call of Invoke".
- **Cutscenes tied to the player's body** (Villa's rescue: player animation aligned to a pivot, `OnAnimationEvent` drives the task):
  drop the `PlayCinematic`, `StartAnimation`/`AttachToSlotManager` on the player and the `OnAnimationEvent` blocks, and put the task change
  in a `WaitAndExecute` of 2 s instead. Then delete props used only by that cutscene (see the next point).
- **Replication kicks (must be zero before a mission ships):** items, characters and vehicles placed in a world become
  runtime-networked (`"Rpl State Override" Runtime` in their prefab chain), and clients build them from the prefab. If the layer
  switches off one of their components (`Enabled 0`) or adds a component the prefab lacks, the client is kicked with
  "RplCreationError: Number of items mismatch" / `REPLICATION SYSTEM_FAILURE` when the object streams in (~500 m),
  every time they rejoin near it. Seen: Villa `radioForCutscene`; Insertion's AN/PRC-77 on the route north (the 2026-10-31 mid-mission kicks).
  - Run `node rplcheck.mjs <layer>`; it resolves each object's prefab chain from the paks and lists offenders. "IN PLAY" ones must go:
    delete the object (they're cutscene leftovers) unless the mission uses it, then drop the override instead.
  - Safe: objects whose own `RplComponent` is switched off (local-only, e.g. Insertion's dead soldiers) and static props
    without the Runtime override (Villa tape recorder). Objects the mission deletes at the start are listed as "(deleted at start)".
  - Edit layers with a parser that ignores braces inside quoted IDs (`"{…}"`), or block deletions go wrong.
- **No in-game restart in COOP:** `OMC_DeathScreenUIComponent.c` hides Restart/Load on the death screen when networked; those reload
  the world on one machine only and every other player gets "Inconsistent item table" (2026-10-31 restart after a team wipe).
  After a mission ends, return to menu and host again.
- **WaitAndExecute**: never set `m_iMaxNumberOfActivations 1` on it. It uses up one activation when it starts and another when it runs, so with 1 it never runs.
- **Actions on the player spawn point** (`PluginSpawnPoint`) run once per player spawn. A one-time action (start a task, change the time, a scripted event) needs `m_iMaxNumberOfActivations 1`, or it repeats for every player and respawn.
  - `SpawnObjects` of an `ON_TRIGGER_ACTIVATION` slot is already once-only: the second call just logs "Can't spawn object … activation type".
  - Per-player effects (fade-in `ShowLayout`): set `m_bPassSpawnedEntity 1` and remove their `GetPlayerEntity` getter, so they act on whoever spawned.
    Actions that need a layer as input (`SetCharacterStance` without getter) can't take the player that way; drop them if cosmetic.
- **Player teleports or random starts** (missions 2 and 4): make sure the SF picks the start once and all players spawn at that spawn point, not one each.
- **One-off setup started from several spawn points** (Sabotage: each start point spawns its own AI squad + `ONSPAWN_SETUP`):
  wrap it in `OMC_ScenarioFrameworkActionOncePerTeam "{…}" { m_sKey "<same key on every spawn point>" m_aActions { … } }`,
  so only the first deploy of the mission runs it (otherwise players picking different start points get one squad each).
- **Starting gear given to `GetPlayerEntity`** (Sabotage's demolition kit): replace it with `OMC_ScenarioFrameworkActionAddItemToSpawnedPlayer` (same fields, no getter; the base action refuses a non-layer input) in each
  spawn point's actions with `m_bPassSpawnedEntity 1`, so every player gets it on every deploy.
- **"Whole team is away from X"** (Sabotage's extraction: player ≥800 m from the marker): `OMC_ScenarioFrameworkGetClosestPlayer` with
  `m_Getter` = X. If the closest living player is far enough, all of them are.
- **"Player" getters**:
  - `SCR_ScenarioFrameworkGetPlayerEntity` returns only the first player.
  - Where it decides something for the team (a trigger "player entered", "notoriety", "AddItemToInventory"), check whether that should apply to all players.
  - Objective checks ("player near / carrying X", `EntityDistanceCondition`, `ParentCondition`): replace the getter with
    `OMC_ScenarioFrameworkGetClosestPlayer "{same id}" { m_Getter SCR_ScenarioFrameworkGetSpawnedEntity "{new id}" { m_sLayerName "<objective slot>" } }`.
  - Leave it on voice-over actors, QRF targets, and the like; first player is fine there.
  - A looped check that uses a player getter logs "Issue with Getter detected" every second until someone spawns. The SP mission does the same; harmless.

### 4. Mission header `Missions/OMC_<Name>.conf`
- Copy the original header. Change the class to `SCR_MissionHeaderCombatOps`, and set:
  - `World` to our `{GUID}Worlds/OMC_<Name>/OMC_<Name>.ent`
  - `m_sGameMode "COOP"`, `m_iPlayerCount 4`, `m_eSaveTypes 0`
  - `m_sName "Operation Omega 0X: <Name> (COOP)"`
- Drop `m_sNextScenario` (the SP campaign chain).
- Register the file in Workbench so it gets a `.meta`/GUID.
- **Then close Workbench** (WM_CLOSE on its main window). It writes `resourceDatabase.rdb` only on exit; until then the server
  logs "Wrong GUID/name for resource {…}Worlds/OMC_<Name>… in property World" because the database has the new world without its GUID.
  - Read the GUID from its `.meta`, or from `resourceDatabase.rdb`: 8 bytes, little-endian, after `<name>\0 06 00 00 00 00 00`.

Script changes: `wb_reload scripts` pops an assertion "Resources are leaking!" (an `Enfusion engine` #32770 dialog) that blocks the MCP bridge.
Click its **Ignore** button (find the child button "&Ignore" and send BM_CLICK). Restarting Workbench works too.

### 5. Test
1. **Workbench Play (SP):** `wb_play`, then check that the player spawns, the first task appears, and there are no script errors (`wb_state`, game log).
2. **Join test on one PC** (`join_test.sh <world> <{GUID}header> [deploy] [seconds]` does all of this and reports kicks): dedicated server + one client. Two game clients on one Steam account kick each other (DUPLICATE_PLAYER_IDENTITY).
   - Server (cwd = server folder, first load ~80 s):
     `ArmaReforgerServerDiag.exe -gproj "<OmegaCoop.gproj>" -server "Worlds/OMC_<Name>/OMC_<Name>.ent" -MissionHeader "{GUID}Missions/OMC_<Name>.conf" -profile "<Documents>\My Games\OmegaCoopTest\server"`
   - Client (cwd = game folder): `ArmaReforgerSteamDiag.exe -gproj "<OmegaCoop.gproj>" -client 127.0.0.1:2001`
   - `-server` gets the **plain** world path. With a `{GUID}path`, clients fail with "Broken resource GUID=0".
   - Pass: the client log shows "Entered online game state", no "Inconsistent item table", and the client spawns.
   - `game.ps1` screenshots the client (and can click `-click x,y` / send `-key`; the game ignores SendKeys, so prefer clicks).
3. **Two players:** add the mission to the choice menu in `Host Omega COOP.bat` (plain world path + header GUID) and play it with a friend. Check:
   - respawn next to a teammate after 20 s
   - reviving a downed player
   - the team wipe ending the mission
   - every objective completing for the whole team

### 6. Before publishing
`wb_cleanup` on the mod folder (removes the MCP handler scripts in `Scripts/WorkbenchGame/EnfusionMCP/`).

## Mission notes (from the survey)

| # | Original header / world | Player start | Watch out for |
|---|---|---|---|
| 1 | Scenario01_Intro / Scenario01_Insertion | **done**: starts at the helicopter crash | VO follows the first player |
| 2 | Scenario02_Steal / Scenario02_Steal | **done** (world `{744974F5BA41ED74}`, header `{B8BF9C135D1BD096}`): deploy menu with SPAWNPOINT_ALPHA / _BRAVO, 20 s respawn | radio checks use the closest player; Watkins friendly fire and notoriety VO still follow the first player |
| 3 | Scenario03_Villa / Scenario03_Rescue | **done** (world `{84A24B72C153CA50}`, header `{E04B2D9E3DDB1257}`): deploy menu with Alpha / Bravo / Charlie, 20 s respawn | rescue cutscene cut: any player's rescue action completes the task after 2 s; tape recorder audio and VO still first player / host only |
| 4 | Scenario04_Sabotage / Scenario04_Sabotage | **done** (world `{9626BDEBD78459D3}`, header `{6616CA5A0F6BA44F}`): deploy menu with Alfa / Bravo / Charlie, 20 s respawn | AI squad + setup only on the first deploy (squad joins player id 1); every deploy gets backpack, 5× M112, M34; extraction needs every living player out; VO and the notoriety-15 QRF target still follow the first player |
| 5 | Scenario05_Hill / Scenario05_Hill | **done** (world `{593F1B11F33F5D0E}`, header `{DB28510BAC88D075}`): deploy menu with Alfa (SPAWNPOINT_SLOT), 20 s respawn | start (squad, intro, fail loop) once per team; leaving the hill fails only when every living player is 600 m from the radio; ending cutscene chain (explosion, heli rescue) cut: victory 12 s after the "Mission ending" line; 6 cutscene actors deleted (rplcheck); VO still first player |

## Tools

- `pak.mjs` reads the game's paks (enfusion-mcp's own `game_read`/`game_browse` are broken on 1.8):
  - `node pak.mjs find <regex>`
  - `node pak.mjs read <path>`
  - `node pak.mjs dump <outDir> <path>...`
  - It needs enfusion-mcp in the npx cache (`npx -y enfusion-mcp` once). Paks are found via `REFORGER_PAKS` or `REFORGER_GAME`, default Steam path otherwise.
  - Binary worlds: look for readable strings, or do step 1 to get text.
- `win.ps1` lists, captures or closes Workbench windows and dialogs.
- `game.ps1` screenshots the game client window, optionally clicking or sending keys first.
- `rplcheck.mjs` lists world objects that would kick clients (see step 3).
- `join_test.sh` runs the server + client join test and reports replication errors.
- `pak.mjs grep <regex> [<path regex>]` searches inside the game's scripts/configs.
