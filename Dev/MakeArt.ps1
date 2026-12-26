. "$PSScriptRoot\Env.ps1"
& $EditorCmd $Project -run=pythonscript "-script=$Root\Dev\MakeArt.py" -nullrhi -nosound -nop4 -unattended -NoSplash -NoCrashDialog -NoLogTimes -NoZenAutoLaunch -ddc=FoldLocal -stdout -FullStdOutLogOutput "-abslog=$Root\Dev\Logs\Art.log" *> "$Root\Dev\Logs\art-console.txt"
exit $LASTEXITCODE
