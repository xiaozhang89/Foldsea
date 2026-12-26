# Capture the packaged game's actual viewport and stereo mixer. PowerShell 7.
param(
    [ValidateSet('Run','Dragon','Duet')][string]$Name='Run',
    [string]$Stage='Release\Windows',[string]$Take='',
    [switch]$CleanFrames,[switch]$UseZlib,[int]$Threads=3
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Env.ps1"
if(!$Take){$Take=$Name+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')}
if($Take -notmatch '^[A-Za-z0-9_-]+$'){throw 'Use letters, digits, hyphen and underscore for a take.'}
$Source=(Resolve-Path -LiteralPath (Join-Path $Root $Stage)).Path
$Dev=(Resolve-Path -LiteralPath "$Root\Dev").Path
$Target=Join-Path $Dev $Take
if(!$Source.StartsWith($Root+'\',[StringComparison]::OrdinalIgnoreCase) -or !(Test-Path -LiteralPath "$Source\Foldrunner.exe")){throw 'Expected the Windows game under this project.'}
if(Test-Path -LiteralPath $Target){throw 'Choose a new take. No existing files will be overwritten.'}
$Python=(Get-Command python -CommandType Application | Select-Object -First 1).Source
Get-Command ffmpeg,ffprobe -CommandType Application -ErrorAction Stop | Out-Null
if(!$UseZlib){
    & $Python -c "import sys;sys.path.insert(0,'Dev/MediaTools');import numpy,lz4.block"
    if($LASTEXITCODE){throw 'Install numpy and lz4, or use -UseZlib with numpy.'}
}
$Space=[IO.DriveInfo]::new([IO.Path]::GetPathRoot($Root)).AvailableFreeSpace
if($Space -lt 18GB){throw 'Allow 18 GiB of scratch space for a 1080p capture.'}
$Id=@{Run=0;Dragon=4;Duet=5}[$Name]
$Marks=@{
    Run=@(89,136,175,348,371,381,513,674,688,820,828,846,1281,1318,1369,1383,1433,1500,1878,1978,2126,2187,2203,2248,3371,3485,3586,3630,3661,4873,5011,5074,5531,5647,5884,6025,6076,6101,6152)
    Dragon=@(92,143,301,340,381,393,404,414,422,432,454,729,744,972,1042,1266,1495,1803,1916,1954,1968,2245,2658,2879,3037,3071,3107,3151,3197,3238,3275,3302,3372,3395,3422,3452,3601,3873,3944,4000,4071,4498,4573,4706,4744,4770,4803)
    Duet=@(90,192,351,369,453,551,633,739,767,824,841,849,860,873,891,913,1087,1338,1438,1822,1921,2010,2079,2589,2848,3147,3425,3729,4030,4301,4515,4782,4968,5069,5103,5137,5198)
}[$Name]
$Log="$Dev\Logs\Capture-$Take"
$Shots="$Target\Foldrunner\Dev\Shots"
# Transcribe only distributed files. Saved progress and locally generated
# experiments in a player's installation cannot enter the take.
New-Item -ItemType Directory -Path $Target | Out-Null
foreach($entry in 'Foldrunner.exe','Engine','Foldrunner\Binaries','Foldrunner\Content','Foldrunner\Plugins'){
    $src=Join-Path $Source $entry
    if(Test-Path -LiteralPath $src){
        $place=Join-Path $Target $entry
        New-Item -ItemType Directory -Force -Path (Split-Path -Path $place -Parent) | Out-Null
        Copy-Item -LiteralPath $src -Destination $place -Recurse
    }
}
$ModeFlags=@("-FoldMode=$Id",'-FoldTapeRate=60','-nosound')
$Stream=@('--name',$Name,'--shots',$Shots,'--threads',$Threads)
if($UseZlib){$ModeFlags+='-FoldRaw';$Ext='zbgra'} else {$ModeFlags+='-FoldFast';$Stream+='--lz4';$Ext='lbgra'}
# Film waits for Resolution.txt, then decodes each completed frame while
# the game writes subsequent frames. The old finished movie stays playable.
$Cmd=@("$Dev\Film.py",'--part','run','--wait')+$Stream
$CommandLine=($Cmd|ForEach-Object{'"'+$_+'"'}) -join ' '
$Encoder=Start-Process -FilePath $Python -WorkingDirectory $Root -ArgumentList $CommandLine -WindowStyle Hidden -PassThru -RedirectStandardOutput "$Log.out" -RedirectStandardError "$Log.err"
& "$Dev\CheckGame.ps1" -Dir "Dev\$Take" -Name "Take-$Take" -Proof 2 -Width 1920 -Height 1080 -MaxSeconds 1800 -Flags $ModeFlags
$Status=$LASTEXITCODE
if($Status -ne 0 -or !(Test-Path -LiteralPath "$Shots\Film.txt")){
    if(Test-Path -LiteralPath $Shots){'Game stopped early.'|Set-Content -LiteralPath "$Shots\CaptureError.txt"}
    $Encoder.WaitForExit(260000)|Out-Null
    throw "Capture failed. See Dev\Logs\Take-$Take.* and $Shots."
}
$Encoder.WaitForExit()
Get-Content -LiteralPath "$Log.out","$Log.err"
if($Encoder.ExitCode -ne 0){throw "Encoder failed. Saved raw files in $Shots."}
$Summary=(Get-Content -LiteralPath "$Shots\Film.txt" -Raw).Trim().Split(' ')
if($Summary.Count -ne 9 -or $Summary[3] -ne '1' -or $Summary[4] -ne '0' -or [int]$Summary[8] -le 0){throw 'Unexpected run result.'}
$Movie="$Root\Release\Foldsea-$Name.mp4"
& ffmpeg -v error -nostdin -xerror -threads 3 -i $Movie -f null -
if($LASTEXITCODE){throw 'Movie did not decode cleanly.'}
& $Python "$Dev\Film.py" --part stills @Stream --frames @Marks
if($LASTEXITCODE){throw 'Stills extraction failed.'}
if($CleanFrames){
    $Actual=(Resolve-Path -LiteralPath $Shots).Path
    if($Actual -cne "$Dev\$Take\Foldrunner\Dev\Shots"){throw 'Unexpected capture path.'}
    foreach($i in 0..([int]$Summary[0]-1)){
        $file=Get-Item -LiteralPath (Join-Path $Actual ('film_{0:D5}.{1}' -f $i,$Ext))
        if($file.DirectoryName -cne $Actual -or $file.LinkType -or $file.Name -notmatch '^film_[0-9]{5}\.(lbgra|zbgra)$'){throw 'Unexpected frame path.'}
        Remove-Item -LiteralPath $file.FullName
    }
}
Write-Output "Verified $Movie from $($Summary[0]) frames, $($Summary[7]) seconds in game, score $($Summary[8])."