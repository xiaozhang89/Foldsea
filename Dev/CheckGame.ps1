param(
    [string]$Dir='Dev\Stage-Shipping\Windows',[string]$Name='Package',
    [int]$Proof=1,[int]$Width=1600,[int]$Height=900,
    [int]$MaxSeconds=140,[string[]]$Flags=@(),[switch]$Direct
)
. "$PSScriptRoot\Env.ps1"
$stage=Join-Path $Root $Dir
$Game=Join-Path $stage 'Foldrunner.exe'
if($Direct){
    $Game=Get-ChildItem -LiteralPath "$stage\Foldrunner\Binaries\Win64" -Filter 'Foldrunner*.exe' -File | Select-Object -First 1 -ExpandProperty FullName
}
if(!(Test-Path -LiteralPath $Game)){throw "No game in $stage"}
$Details=Join-Path $Root "Dev\Logs\$Name"
$ArgsGame=@('-NoSplash','-RenderOffScreen','-d3d11','-NoWarnOfBadDrivers','-NoLiveCoding','-NoP4','-NoCrashDialog','-Unattended','-windowed','-ForceRes',"-ResX=$Width","-ResY=$Height","-abslog=$Details.log", "-UserDir=$Root\Dev\Cache\Player-$Name",'-NoVSync',"-FoldProof=$Proof")
$ArgsGame+=$Flags
$Watch=[Diagnostics.Stopwatch]::StartNew()
$Quoted=($ArgsGame | ForEach-Object {if($_ -match '\s'){'"'+$_+'"'}else{$_}}) -join ' '
$Job=Start-Process -FilePath $Game -ArgumentList $Quoted -WorkingDirectory $stage -PassThru -WindowStyle Hidden -RedirectStandardOutput "$Details.stdout" -RedirectStandardError "$Details.stderr"
$Job.Id|Set-Content "$Details.pid"
if(!$Job.WaitForExit($MaxSeconds*1000)){
    if($Job.MainModule.FileName -eq $Game){ $Job.Kill($true) }
    throw "$Name verification did not exit within $MaxSeconds seconds."
}
$Job.WaitForExit()
$Watch.Stop()
$stat=[ordered]@{name=$Name;exe=$Game;proof=$Proof;size=("$Width"+"x"+$Height);seconds=[Math]::Round($Watch.Elapsed.TotalSeconds,2);exit=$Job.ExitCode}
ConvertTo-Json -InputObject $stat | Tee-Object -FilePath "$Details.report.json"
$dest=Join-Path $stage 'Foldrunner\Dev\Shots'
if(Test-Path -LiteralPath $dest){
    Get-ChildItem -LiteralPath $dest -File | Where-Object {$_.Name -notlike "film_*"} | Format-Table Name,Length -AutoSize
}
exit $Job.ExitCode