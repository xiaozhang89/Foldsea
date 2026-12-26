param([ValidateSet('Shipping','Development')][string]$Config='Shipping',[string]$Folder="Release",[switch]$NoCook)
. "$PSScriptRoot\Env.ps1"
$dest=Join-Path $Root $Folder
$stage=Join-Path $Root ("Dev\Stage-"+$Config)
if(!(Test-Path -LiteralPath $dest)){New-Item -ItemType Directory -Path $dest -Force|Out-Null}
$zen="$Root\Dev\Cache\Zen".Replace('\','/')
$cooker="-ddc=FoldLocal -NoZenStore -ZenDataPath=$zen -NoSplash -NoCrashDialog -NoWarnOfBadDrivers -d3d11 -NoLiveCoding -NoSound -Unattended"
$Params=@(
    "BuildCookRun","-project=$Project",'-noP4','-WaitForUATMutex','-installed',
    '-NoCompile','-NoCompileUAT','-UTF8Output','-skipbuildeditor','-SkipBuild','-target=Foldrunner',
    '-platform=Win64',"-clientconfig=$Config",'-unattended','-SkipCookingEditorContent',
    '-stage',"-stagingdirectory=$stage",'-archive',"-archivedirectory=$dest",
    '-pak','-iostore','-compressed','-map=/Game/Maps/Sea','-nodebuginfo','-prereqs','-NoZenStore',
    '-ddc=FoldLocal',('-AdditionalCookerOptions="'+$cooker+'"')
)
if($NoCook){$Params+='-skipcook'}else{$Params+='-cook'}
& $UAT @Params 2>&1 | Tee-Object -FilePath "$Root\Dev\Logs\Package-$Config.out"
if($LASTEXITCODE){exit $LASTEXITCODE}
Write-Output "FOLDSEA packaged in $dest"