param([int]$Cases=12,[switch]$Mechanics)
$ErrorActionPreference='Stop'
$original=(Get-Location).Path
$vars=@{}
foreach($key in 'INCLUDE','LIB','PATH'){ $vars[$key]=[Environment]::GetEnvironmentVariable($key) }
try{
    . "$PSScriptRoot\Env.ps1"
    . "$PSScriptRoot\Native.ps1"
    $buildDir=Join-Path $Root 'Dev\Build'
    New-Item -ItemType Directory -Path $buildDir -Force|Out-Null
    Set-Location -LiteralPath $buildDir
    $Source=if($Mechanics){'Tests\Mechanics.cpp'}else{'SimTest.cpp'}
    $Name=if($Mechanics){'Mechanics'}else{'CheckRun'}
    $Log=if($Mechanics){'mechanics'}else{'sim'}
    & $NativeCompiler /nologo /EHsc /utf-8 /std:c++20 /permissive- /W4 /O2 "/I$Root\Source\Foldrunner" "$Root\Dev\$Source" "$Root\Source\Foldrunner\FoldCourse.cpp" "$Root\Source\Foldrunner\FoldRun.cpp" "$Root\Source\Foldrunner\FoldDuet.cpp" "/Fe:$Name.exe"
    if ($LASTEXITCODE) {exit $LASTEXITCODE}
    & "$buildDir\$Name.exe" $Cases | Tee-Object "$Root\Dev\Logs\$Log.txt"
    $Status=$LASTEXITCODE
    if($Mechanics -and (Test-Path .\timeline.csv)){Copy-Item -LiteralPath .\timeline.csv -Destination "$Root\Dev\Logs\timeline.csv" -Force}
    if($Mechanics -and (Test-Path .\dragon.csv)){Copy-Item -LiteralPath .\dragon.csv -Destination "$Root\Dev\Logs\dragon.csv" -Force}
}finally{
    Set-Location -LiteralPath $original
    foreach($key in $vars.Keys){[Environment]::SetEnvironmentVariable($key,$vars[$key])}
}
exit $Status