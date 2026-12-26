param([int]$Jobs=2,[string]$Folder="Release",[switch]$UpdateLabels)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Env.ps1"
if($UpdateLabels){
    python "$Root\Dev\Typeset.py"
    if($LASTEXITCODE){exit $LASTEXITCODE}
}
& "$PSScriptRoot\Build.ps1" -Kind Editor -Config Development -Jobs $Jobs
if($LASTEXITCODE){exit $LASTEXITCODE}
& "$PSScriptRoot\Build.ps1" -Kind Game -Config Shipping -Jobs $Jobs
if($LASTEXITCODE){exit $LASTEXITCODE}
& "$PSScriptRoot\Ship.ps1" -Config Shipping -Folder $Folder
if($LASTEXITCODE){exit $LASTEXITCODE}
& "$PSScriptRoot\Dress.ps1" -Folder $Folder