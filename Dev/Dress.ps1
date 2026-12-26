param([string]$Folder='Release')
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Env.ps1"
$Base=(Resolve-Path -LiteralPath $Root).Path
$Win=(Resolve-Path -LiteralPath (Join-Path $Root "$Folder\Windows")).Path
if(!$Win.StartsWith($Base+'\',[System.StringComparison]::OrdinalIgnoreCase) -or !(Test-Path -LiteralPath "$Win\Foldrunner.exe")){throw 'Expected an archive under this project.'}
foreach($entry in 'Manifest_NonUFSFiles_Win64.txt','Manifest_UFSFiles_Win64.txt'){
    $generated=Join-Path $Win $entry
    if(Test-Path -LiteralPath $generated -PathType Leaf){Remove-Item -LiteralPath $generated -Force}
}
New-Item -ItemType Directory -Path "$Win\Licenses" -Force |Out-Null
Get-ChildItem -LiteralPath "$Root\Content\Folio\Fonts" -Filter '*-OFL.txt' -File | ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination "$Win\Licenses" -Force
}
$Manual=[System.IO.File]::ReadAllText("$Root\Dev\Manual.txt",[Text.Encoding]::UTF8)
[System.IO.File]::WriteAllText("$Win\折海 · 游玩说明.txt",($Manual -replace '\r?\n', [Environment]::NewLine),[System.Text.UTF8Encoding]::new($true))
Write-Output "Ready: $Win\Foldrunner.exe"