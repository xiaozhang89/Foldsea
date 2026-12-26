# Windows release acceptance. Run from PowerShell 7 after Deliver.py player.
# The player install and progress are never used as a QA target.
param(
    [string]$Directory='',
    [switch]$InspectOnly,[switch]$Benchmark,[switch]$BenchmarkOnly
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\..\Env.ps1"
if(!$Directory){
    if($InspectOnly){throw 'Pass the project-relative path of a previous test copy to -Directory.'}
    $TestFolder=Join-Path $Root ('Dev\Inspect-'+[guid]::NewGuid().ToString('N'))
    [IO.Compression.ZipFile]::ExtractToDirectory("$Root\Release\Foldsea-Win64.zip",$TestFolder)
    $Directory=[IO.Path]::GetRelativePath($Root,"$TestFolder\Foldsea")
}
$Installation=(Resolve-Path -LiteralPath (Join-Path $Root $Directory)).Path
if(!$Installation.StartsWith("$Root\Dev\",[StringComparison]::OrdinalIgnoreCase)){throw 'Use a test copy inside Dev.'}
$Shots=Join-Path $Installation 'Foldrunner\Dev\Shots'
Write-Output "Checking $Directory"
function Confirm-FoldReport([string]$Report,[string[]]$Required){
    $File=Join-Path $Shots ($Report+'.txt')
    $Data=[IO.File]::ReadAllText($File)
    if($Data -match 'FAIL'){throw "Failed report $Report"}
    foreach($Pattern in $Required){
        if($Data -notmatch $Pattern){throw "Missing $Pattern in $Report"}
    }
    Write-Output "PASS $Report"
}
if(!$BenchmarkOnly){
    if(!$InspectOnly){
        foreach($Id in 11,9,7,5,4,10,8,6,1){
            & "$Root\Dev\CheckGame.ps1" -Dir $Directory -Name "Suite$Id" -Proof $Id -MaxSeconds 240 | Out-Null
            if($LASTEXITCODE){throw "Player exit code $LASTEXITCODE on proof $Id."}
        }
    }
    Confirm-FoldReport 'DoubleInput' @('keyboard=PASS gamepad=PASS','parry=PASS phoenix=PASS','pad_parry=PASS pad_phoenix=PASS','status=PASS')
    Confirm-FoldReport 'Legacy' @('v7_migrated=1','v8_migrated=1','v9_load=1','backup=1','torn_recovery=1','future_untouched=1','status=PASS')
    Confirm-FoldReport 'Journeys' (@(0..5 | ForEach-Object { "mode=$_ ok=1 echo=1" })+@('status=PASS records=6 seals=8/8 outfit=5','demo_isolated=1'))
    Confirm-FoldReport 'Persistence' @('records=PASS audio=PASS','saved=([0-9]+) replayed=\1 ','effects=30')
    Confirm-FoldReport 'Tandem' @('duet=PASS beats=48 left=42 right=42 pairs=36 folds=7 hearts=5 time=81.600')
    Confirm-FoldReport 'Input' @(
        '0035\s+D\s+page=0 mode=1','0060\s+Tab\s+page=1','0082\s+O\s+page=5','0104\s+A\s+.*sound=7',
        '0160\s+A\s+.*lane=-1','0173\s+D\s+.*lane=0','0187\s+SpaceBar\s+.* z=[1-9]','0200\s+S\s+.* slide=0\.[1-9]',
        '0217\s+LeftShift\s+.* dash=0\.[1-9]','0230\s+P\s+page=3','0248\s+P\s+page=2',
        '0310\s+M\s+page=0','0325\s+V\s+.*demo=1','0340\s+SpaceBar\s+page=0','0352\s+Escape\s+page=6',
        '0384\s+Gamepad_DPad_Right\s+page=0 mode=1','0408\s+Gamepad_FaceButton_Bottom\s+page=2',
        '0429\s+Gamepad_FaceButton_Left\s+.*dash=0\.[1-9]','0447\s+E\s+.*side=1 fold=0\.[1-9]',
        '0455\s+F\s+.*queued=1','0483\s+D\s+.*flight=[1-9].*queued=0','0506\s+W\s+.*side=1 fold=0\.[1-9]',
        '0540\s+Q\s+.*side=0 fold=0\.[1-9]','0599\s+J\s+page=7','0623\s+Gamepad_Special_Left\s+page=7'
    )
    $Images=@(Get-ChildItem -LiteralPath $Shots -Filter '*.png' -File)
    if($Images.Count -lt 121){throw "Incomplete screenshots, got $($Images.Count)."}
    foreach($Name in '00_Home','01_Guide','02_Settings','19_Victory','MasterAlbum','RaceEcho','Wyrm_Input','Wyrm_Crown','Wyrm_Loss','Pair_Menu','Pair_11','Pair_Loss','Pair_Win'){
        $File=Get-Item -LiteralPath "$Shots\$Name.png"
        if($File.Length -lt 16384){throw "Unexpected image $Name"}
    }
    Write-Output "PASS $($Images.Count) engine screenshots"
}
if($Benchmark -or $BenchmarkOnly){
    foreach($Id in 0..5){
        $Output="$Root\Dev\Logs\Bench$Id.txt"
        if(!$InspectOnly){
            & "$Root\Dev\CheckGame.ps1" -Dir $Directory -Name "Bench$Id" -Proof 3 -Width 1920 -Height 1080 -Flags @("-FoldMode=$Id") -MaxSeconds 240 | Out-Null
            if($LASTEXITCODE){throw "Benchmark error in mode $Id."}
            Copy-Item -LiteralPath "$Shots\Performance.txt" -Destination $Output -Force
        }
        $Info=[IO.File]::ReadAllText($Output).Trim()
        if($Info -notmatch 'frames=1500 .*fps=[0-9]+\.[0-9]+'){throw 'Incomplete timing sample.'}
        Write-Output "mode=$Id $Info"
    }
}
Write-Output 'PASS Windows package'