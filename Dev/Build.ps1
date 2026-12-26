param([string]$Kind='Editor',[string]$Config='Development',[int]$Jobs=3)
. "$PSScriptRoot\Env.ps1"
$Target = if($Kind -eq 'Editor'){ 'FoldrunnerEditor' }else{ 'Foldrunner' }
$Log = "$Root\Dev\Logs\Build-$Kind-$Config"
& $Builder $Target Win64 $Config "-Project=$Project" -WaitMutex -NoHotReloadFromIDE -NoUBA -NoXGE "-MaxParallelActions=$Jobs" "-log=$Log.log" 2>&1 | Tee-Object -FilePath "$Log.out"
exit $LASTEXITCODE