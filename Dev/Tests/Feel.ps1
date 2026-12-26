# Headless input and HUD integration test. Run from any current directory.
# Only the two checked-in test sources persist. Generated glue, object files
# and the executable share an isolated directory, removed even on failure.
param(
    [ValidateRange(1, 500)][int]$Cases = 24,
    [ValidateRange(1, 200000000)][int]$Seed = 451931,
    [switch]$VerboseHits
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$Source = Join-Path $Root 'Source\Foldrunner'
$Build = Join-Path $PSScriptRoot ('.feel-' + [guid]::NewGuid().ToString('N'))
$OldEnvironment = @{}
foreach ($Name in 'TMP','TEMP','INCLUDE','LIB','PATH') {
    $OldEnvironment[$Name] = [Environment]::GetEnvironmentVariable($Name)
}

function Get-FeelSourceSection([string]$SourceText, [string]$Start, [string]$End) {
    $Left = $SourceText.IndexOf($Start, [StringComparison]::Ordinal)
    if ($Left -lt 0) { throw "Live source no longer contains '$Start'. Update Feel.ps1 before relying on this test." }
    $Right = $SourceText.IndexOf($End, $Left, [StringComparison]::Ordinal)
    if ($Right -lt 0) { throw "Live source no longer contains '$End'. Update Feel.ps1 before relying on this test." }
    return $SourceText.Substring($Left, $Right - $Left).Trim()
}

# Read the real presentation code, rather than keeping a second timing table.
# The only inserted statement copies local values just before Key is drawn.
# The same input latching, hold repeat, fixed stepping and GuideScale code as
# the running game is compiled against lightweight display and key shims.
$HudText = [IO.File]::ReadAllText("$Source\FoldHUD.cpp")
$PlayText = [IO.File]::ReadAllText("$Source\FoldPlay.cpp")
$Hud = Get-FeelSourceSection $HudText 'void Sheet::Hints()' 'void Sheet::Run()'
if ([regex]::Matches($Hud, 'Key\(Code,').Count -ne 1) { throw 'Live HUD key hook has changed.' }
$Hud = $Hud.Replace('Key(Code,', 'Capture(*M,Eta,Early,Late,Good,Done,Code,Name,Alternative); Key(Code,')
$Energy = Get-FeelSourceSection $HudText 'float Power=R.Flight' 'float Ready='
$Keys = Get-FeelSourceSection $PlayText 'int32 Stick=Axis' 'const bool Esc='
$Controls = Get-FeelSourceSection $PlayText 'const int Now=(Down' 'break;'
$Fixed = Get-FeelSourceSection $PlayText 'float Scale=(Demo||Proof)' 'FrameGhost(FoldSim::Step)'
$Glue = @"
$Hud

void Sheet::PowerKey()
{
    const auto& R=L.Sim.R;
    const float T=L.Age;
    $Energy
}

void Device::Frame(Buttons Raw)
{
    Signals.clear();
    const float Dt=1.f/Hz, D=Dt;
    constexpr float Axis=0.f;
    auto Tap=[&](K key){ return (Raw & ~Held & Button(key))!=0; };
    auto Down=[&](K key){ return (Raw & Button(key))!=0; };
    $Keys
    $Controls
    Held=Raw;
    $Fixed
    }
    ++Frames;
}
"@
$Result = 2
New-Item -ItemType Directory -Path $Build | Out-Null
Push-Location -LiteralPath $Build
try {
    . "$Root\Dev\Native.ps1"
    $env:TMP = $env:TEMP = $Build
    [IO.File]::WriteAllText("$Build\FeelLive.inl", $Glue, [Text.UTF8Encoding]::new($false))
    & $NativeCompiler /nologo /EHsc /utf-8 /std:c++20 /permissive- /W4 /O2 "/I$Build" "/I$Source" "$PSScriptRoot\Feel.cpp" "$Source\FoldCourse.cpp" "$Source\FoldRun.cpp" "$Source\FoldDuet.cpp" /Fe:Feel.exe
    if ($LASTEXITCODE -ne 0) { throw "MSVC failed ($LASTEXITCODE)." }
    & "$Build\Feel.exe" $Cases $Seed ([int]$VerboseHits.IsPresent)
    $Result = $LASTEXITCODE
}
finally {
    Pop-Location
    foreach ($Name in $OldEnvironment.Keys) {
        [Environment]::SetEnvironmentVariable($Name, $OldEnvironment[$Name])
    }
    $FullBuild = (Resolve-Path -LiteralPath $Build).Path
    if ((Split-Path -Parent $FullBuild) -ne (Resolve-Path -LiteralPath $PSScriptRoot).Path -or
        (Split-Path -Leaf $FullBuild) -notmatch '^\.feel-[0-9a-f]{32}$') { throw 'Unexpected build path.' }
    Get-ChildItem -LiteralPath $FullBuild -File -Force | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Force }
    Remove-Item -LiteralPath $FullBuild
}
exit $Result
