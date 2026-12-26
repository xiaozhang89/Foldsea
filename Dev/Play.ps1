param([string]$Name='Game',[int]$Width=1536,[int]$Height=864,[string[]]$Flags=@(),[switch]$Live)
. "$PSScriptRoot\Env.ps1"
$Params=@($Project, '-game','-NoSplash','-d3d11','-NoWarnOfBadDrivers','-NoZenAutoLaunch','-ddc=FoldLocal','-NoLiveCoding','-NoP4','-NoCrashDialog','-Unattended','-windowed','-ForceRes',"-ResX=$Width","-ResY=$Height","-abslog=$Root\Dev\Logs\$Name.log")
if(!$Live){$Params+=@('-RenderOffScreen','-NoVSync')}
$Params+=$Flags
$Job=Start-Process -FilePath $EditorCmd -ArgumentList $Params -WorkingDirectory $Root -PassThru -WindowStyle Hidden -RedirectStandardOutput "$Root\Dev\Logs\$Name.stdout" -RedirectStandardError "$Root\Dev\Logs\$Name.stderr"
$Job.Id|Set-Content "$Root\Dev\Logs\$Name.pid"
$Job.WaitForExit()
Write-Output ("Exited " + $Job.ExitCode)
exit $Job.ExitCode