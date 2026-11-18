@echo off
setlocal
rem Packages a Win64 Shipping build of the Graybox map. Does not launch the editor by itself;
rem RunUAT starts UnrealEditor-Cmd for the cook. Run this only when that is acceptable.

set "UE=D:\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat"
set "PROJECT=D:\DriftSignal\DriftSignal.uproject"
set "OUT=D:\DriftSignal_Build"
set "MAP=/Game/DriftSignal/Maps/Graybox"

if not exist "%UE%" (
	echo RunUAT.bat was not found at %UE%
	exit /b 1
)
if not exist "%PROJECT%" (
	echo Project was not found at %PROJECT%
	exit /b 1
)

call "%UE%" BuildCookRun ^
	-project="%PROJECT%" ^
	-noP4 ^
	-platform=Win64 ^
	-clientconfig=Shipping ^
	-build -cook -stage -pak -archive -prereqs ^
	-archivedirectory="%OUT%" ^
	-map=%MAP% ^
	-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameDefaultMap=%MAP% ^
	-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:EditorStartupMap=%MAP% ^
	-unattended ^
	-utf8output

exit /b %ERRORLEVEL%
