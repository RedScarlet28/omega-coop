@echo off
setlocal
rem Joins an Omega COOP game. Keep the OmegaCoop mod folder next to this file (or in Documents\My Games\ArmaReforgerWorkbench\addons).

rem --- Find the game ---
set "GAME="
for /f "tokens=2,*" %%a in ('reg query "HKCU\Software\Valve\Steam" /v SteamPath 2^>nul ^| findstr SteamPath') do set "STEAM=%%b"
for %%g in (
	"%STEAM%\steamapps\common\Arma Reforger"
	"C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger"
	"N:\SteamLibrary\steamapps\common\Arma Reforger"
	"D:\SteamLibrary\steamapps\common\Arma Reforger"
	"E:\SteamLibrary\steamapps\common\Arma Reforger"
	"F:\SteamLibrary\steamapps\common\Arma Reforger"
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

rem --- Ask for the host ---
set "HOST="
set /p "HOST=Host IP address (e.g. 192.168.1.216): "
if not defined HOST (
	echo No address given.
	pause
	exit /b 1
)
echo %HOST% | findstr ":" >nul || set "HOST=%HOST%:2001"

echo Joining %HOST% ...
pushd "%GAME%"
start "" "%GAME%\ArmaReforgerSteamDiag.exe" -gproj "%GPROJ%" -client %HOST% -nothrow
popd
