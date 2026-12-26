# Dev-shell fallback for the independent tests, which do not require Unreal.
$SdkBase=if($env:FOLD_SDK){ $env:FOLD_SDK } else { Join-Path $Root 'Dev\Tools\SDK' }
$VC=Join-Path $SdkBase 'HostWin64\Win64\VS2026\14.50.35717'
$Kit="$([Environment]::GetFolderPath('ProgramFilesX86'))\Windows Kits\10"
$Version='10.0.26100.0'
$K="$Kit\Include\$Version"
if((Test-Path -LiteralPath "$VC\bin\Hostx64\x64\cl.exe") -and (Test-Path -LiteralPath "$K\ucrt")){
    $env:INCLUDE="$VC\include;$K\ucrt;$K\um;$K\shared"
    $env:LIB="$VC\lib\x64;$Kit\Lib\$Version\ucrt\x64;$Kit\Lib\$Version\um\x64"
    $env:PATH="$VC\bin\Hostx64\x64;$env:PATH"
    $NativeCompiler="$VC\bin\Hostx64\x64\cl.exe"
}else{
    $NativeCompiler=(Get-Command cl.exe -CommandType Application -ErrorAction Stop|Select-Object -First 1).Source
}