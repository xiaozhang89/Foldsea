$Root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $Root
$EngineRoot = if($env:FOLD_ENGINE){ $env:FOLD_ENGINE } else { Join-Path $env:ProgramFiles 'Epic Games\UE_5.9' }
$EditorCmd = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$UE = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"
$Builder = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
$UAT = Join-Path $EngineRoot "Engine\Build\BatchFiles\RunUAT.bat"
$Project = Join-Path $Root 'Foldrunner.uproject'
$env:TEMP = $env:TMP = "$Root\Dev\Temp"
$env:DOTNET_CLI_HOME = "$Root\Dev\Cache\Dotnet"
$env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
$env:NUGET_PACKAGES="$Root\Dev\Cache\Nuget"
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$Root\Dev\Cache\Derived")
[Environment]::SetEnvironmentVariable('UE-SharedDataCachePath',"None")
[Environment]::SetEnvironmentVariable('UE-ZenDataPath',"$Root\Dev\Cache\Zen")
$env:PYTHONDONTWRITEBYTECODE='1'
$env:UE_LOG_DIR="$Root\Dev\Logs"
$env:UE_TELEMETRY_DISABLED='1'
New-Item -ItemType Directory -Path "$Root\Dev\Logs","$Root\Dev\Temp","$Root\Dev\Cache" -Force | Out-Null
$env:PYTHONUTF8='1'
$PrivateSdk=if($env:FOLD_SDK){ $env:FOLD_SDK } else { Join-Path $Root 'Dev\Tools\SDK' }
if(Test-Path -LiteralPath "$PrivateSdk\HostWin64\Win64\VS2026\14.50.35717\bin\Hostx64\x64\cl.exe"){
    $env:UE_SDKS_ROOT=$PrivateSdk
    $env:NETFXSDKDir="$PrivateSdk\HostWin64\Win64\Windows Kits\NETFXSDK\4.8\"
}
