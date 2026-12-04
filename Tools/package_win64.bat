@echo off
setlocal EnableDelayedExpansion
rem Packages a Win64 Shipping build of the Graybox map. Does not launch the editor by itself;
rem RunUAT starts UnrealEditor-Cmd for the cook. Run this only when that is acceptable.

set "UE=D:\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat"
set "PROJECT=D:\DriftSignal\DriftSignal.uproject"
rem Optional first argument: Shipping (default) or Development. Development keeps logs and the console and goes to its own folder.
set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Shipping"
set "OUT=D:\DriftSignal_Build"
if /I "%CONFIG%"=="Development" set "OUT=D:\DriftSignal_Build_Dev"
set "CONTENT=D:\DriftSignal\Content\DriftSignal"
set "MAP=/Game/DriftSignal/Graybox"

if exist "%CONTENT%\Graybox.umap" (
	set "MAP=/Game/DriftSignal/Graybox"
) else if exist "%CONTENT%\Maps\Graybox.umap" (
	set "MAP=/Game/DriftSignal/Maps/Graybox"
) else (
	echo Graybox.umap was not found at %CONTENT%\Graybox.umap or %CONTENT%\Maps\Graybox.umap
	echo Save the level as Content/DriftSignal/Graybox, or as Content/DriftSignal/Maps/Graybox.
	exit /b 1
)

if not exist "%UE%" (
	echo RunUAT.bat was not found at %UE%
	exit /b 1
)
if not exist "%PROJECT%" (
	echo Project was not found at %PROJECT%
	exit /b 1
)

echo Cooking %MAP%
call "%UE%" BuildCookRun ^
	-project="%PROJECT%" ^
	-noP4 ^
	-platform=Win64 ^
	-clientconfig=%CONFIG% ^
	-build -cook -stage -pak -archive -prereqs ^
	-archivedirectory="%OUT%" ^
	-map=%MAP% ^
	-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameDefaultMap=%MAP% ^
	-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:EditorStartupMap=%MAP% ^
	-unattended ^
	-utf8output
set "RESULT=%ERRORLEVEL%"
if not "%RESULT%"=="0" exit /b %RESULT%

rem Font licenses (SIL OFL) must travel with the fonts. Copy them next to the exe, in Licenses\.
rem The archive goes to %OUT%\Windows in UE5; fall back to %OUT% if that folder is not there.
set "SHIP=%OUT%\Windows"
if not exist "%SHIP%" set "SHIP=%OUT%"
if not exist "%SHIP%\Licenses" mkdir "%SHIP%\Licenses"
copy /Y "D:\DriftSignal\RawAssets\Fonts\OFL-*.txt" "%SHIP%\Licenses\" >nul
if errorlevel 1 (
	echo Could not copy the font licenses from D:\DriftSignal\RawAssets\Fonts.
	exit /b 1
)
echo Font licenses copied to %SHIP%\Licenses
exit /b 0
