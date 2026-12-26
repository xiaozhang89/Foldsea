param([switch]$Build)
. "$PSScriptRoot\Env.ps1"
if($Build -or !(Test-Path -LiteralPath "$Root\Binaries\Win64\UnrealEditor-Foldrunner.dll")){
    & "$PSScriptRoot\Build.ps1" -Kind Editor -Config Development
    if($LASTEXITCODE){exit $LASTEXITCODE}
}
& $UE $Project -ddc=FoldLocal -NoZenAutoLaunch -d3d11 -NoWarnOfBadDrivers -NoLiveCoding "-abslog=$Root\Dev\Logs\InteractiveEditor.log"