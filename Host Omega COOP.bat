@echo off
setlocal
rem Hosts an Operation Omega COOP mission on this PC. You play in the same window; friends join on port 2001.
rem Keep the OmegaCoop mod folder next to this file (or in Documents\My Games\ArmaReforgerWorkbench\addons).

rem --- Find the game ---
set "GAME="
for /f "tokens=2,*" %%a in ('reg query "HKCU\Software\Valve\Steam" /v SteamPath 2^>nul ^| findstr SteamPath') do set "STEAM=%%b"
for %%g in (
	"%STEAM%\steamapps\common\Arma Reforger"
	"C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger"
	"D:\SteamLibrary\steamapps\common\Arma Reforger"
	"E:\SteamLibrary\steamapps\common\Arma Reforger"
	"F:\SteamLibrary\steamapps\common\Arma Reforger"
	"N:\SteamLibrary\steamapps\common\Arma Reforger"
) do if not defined GAME if exist "%%~g\ArmaReforgerSteamDiag.exe" set "GAME=%%~g"
if not defined GAME (
	echo Could not find Arma Reforger automatically.
	set /p "GAME=Paste the Arma Reforger install folder: "
)
set "GAME=%GAME:"=%"
if not exist "%GAME%\ArmaReforgerSteamDiag.exe" (
	echo ArmaReforgerSteamDiag.exe not found in "%GAME%".
	pause
	exit /b 1
)

rem --- Find the mod ---
set "GPROJ=%~dp0OmegaCoop\OmegaCoop.gproj"
if not exist "%GPROJ%" set "GPROJ=%USERPROFILE%\Documents\My Games\ArmaReforgerWorkbench\addons\OmegaCoop\OmegaCoop.gproj"
if not exist "%GPROJ%" (
	echo OmegaCoop mod not found. Put the OmegaCoop folder next to this file.
	pause
	exit /b 1
)

echo Which mission?
echo   1 - Insertion
echo   2 - Steal
echo   3 - Villa
echo   4 - Sabotage
echo   5 - Hill
choice /c 12345 /n /m "Press 1-5: "
rem Each mission: plain world path (a {GUID} path breaks joining clients) + mission header
if errorlevel 5 (
	set "WORLD=Worlds/OMC_Hill/OMC_Hill.ent"
	set "HEADER={DB28510BAC88D075}Missions/OMC_Hill.conf"
) else if errorlevel 4 (
	set "WORLD=Worlds/OMC_Sabotage/OMC_Sabotage.ent"
	set "HEADER={6616CA5A0F6BA44F}Missions/OMC_Sabotage.conf"
) else if errorlevel 3 (
	set "WORLD=Worlds/OMC_Villa/OMC_Villa.ent"
	set "HEADER={E04B2D9E3DDB1257}Missions/OMC_Villa.conf"
) else if errorlevel 2 (
	set "WORLD=Worlds/OMC_Steal/OMC_Steal.ent"
	set "HEADER={B8BF9C135D1BD096}Missions/OMC_Steal.conf"
) else (
	set "WORLD=Worlds/OMC_Insertion/OMC_Insertion.ent"
	set "HEADER={A0F82A77611B676E}Missions/OMC_Insertion.conf"
)

echo.
echo Starting the game as host. Tell your friends one of these addresses ^(port 2001^):
ipconfig | findstr /c:"IPv4"
echo.
echo If Windows Firewall asks, allow ArmaReforgerSteamDiag on private networks.

rem The game must run from its own folder, otherwise it cannot find the base game data
pushd "%GAME%"
start "" "%GAME%\ArmaReforgerSteamDiag.exe" -gproj "%GPROJ%" -server "%WORLD%" -MissionHeader "%HEADER%" -nothrow
popd
pause
