#!/bin/bash
# Join test: dedicated server + one client for a mission, optional deploy click, then watches for replication kicks.
# Usage: join_test.sh <world path> <{GUID}header path> [deploy] [seconds in game, default 90]
WORLD="$1"; HEADER="$2"; DEPLOY="$3"; STAY="${4:-90}"
# Paths: set REFORGER_GAME / REFORGER_SERVER if the game or the dedicated server is not in the default Steam folder.
HERE="$(cd "$(dirname "$0")" && pwd)"
GAME_DIR="${REFORGER_GAME:-/c/Program Files (x86)/Steam/steamapps/common/Arma Reforger}"
SERVER_DIR="${REFORGER_SERVER:-/c/Program Files (x86)/Steam/steamapps/common/Arma Reforger Server}"
GPROJ="$(cygpath -w "$HERE/../OmegaCoop/OmegaCoop.gproj")"
LOGS="$(cygpath -u "$USERPROFILE")/Documents/My Games/OmegaCoopTest"
PROF="$(cygpath -w "$LOGS")"
TOOLS="$(cygpath -w "$HERE")"
taskkill //F //IM ArmaReforgerServerDiag.exe >/dev/null 2>&1; taskkill //F //IM ArmaReforgerSteamDiag.exe >/dev/null 2>&1; sleep 2
(cd "$SERVER_DIR" && ./ArmaReforgerServerDiag.exe -gproj "$GPROJ" -server "$WORLD" -MissionHeader "$HEADER" -profile "$PROF\server" -maxFPS 60 >/dev/null 2>&1 &)
sleep 6; S=$(ls -td "$LOGS/server/logs"/*/ | head -1); t0=$(date +%s)
until grep -qE "Entered online game state|Unable to |crashed" "$S/console.log" 2>/dev/null; do sleep 3; [ $(( $(date +%s)-t0 )) -gt 300 ] && { echo "server TIMEOUT"; exit 1; }; done
echo "server: $(grep -oE "Entered online game state|Unable to .*" "$S/console.log" | head -1); header errors: $(grep -cE "Wrong GUID/name for resource .*(World|OMC)" "$S/console.log")"
(cd "$GAME_DIR" && ./ArmaReforgerSteamDiag.exe -gproj "$GPROJ" -client 127.0.0.1:2001 -window -screenWidth 1280 -screenHeight 720 -posX 100 -posY 100 -profile "$PROF\client" -nothrow -maxFPS 60 >/dev/null 2>&1 &)
sleep 8; C=$(ls -td "$LOGS/client/logs"/*/ | head -1); t0=$(date +%s)
until grep -qE "Entered online game state|Inconsistent item|Unable to |Kicked" "$C/console.log" 2>/dev/null; do sleep 3; [ $(( $(date +%s)-t0 )) -gt 240 ] && { echo "client TIMEOUT"; break; }; done
echo "client: $(grep -oE "Entered online game state|Inconsistent item.*|Kicked.*" "$C/console.log" | head -1)"
if [ -n "$DEPLOY" ]; then sleep 12; powershell -NoProfile -ExecutionPolicy Bypass -File "$TOOLS\game.ps1" -click "1120,667" >/dev/null; echo "deploy clicked"; fi
sleep "$STAY"
powershell -NoProfile -ExecutionPolicy Bypass -File "$TOOLS\game.ps1" >/dev/null
echo "after ${STAY}s: replication errors on client: $(grep -cE "RPL +\(E\)|JIPError" "$C/console.log"), kicked: $(grep -cE "Kicked" "$C/console.log"), client running: $(tasklist | grep -c ArmaReforgerSteamDiag)"
grep -E "RplCreationError|JIPError|Kicked" "$C/console.log" | head -3
echo "server script errors (excluding known noise):"
grep -E "SCRIPT +\(E\)" "$S/console.log" | grep -vE "TopParentEntity|AICommsHandler|AISoundHandling|PlayCommunicationSoundOnEntity|Issue with Getter detected for Action SCR_ScenarioFrameworkActionVoiceOver" | cut -c1-200 | sort | uniq -c | sort -rn | head -8
