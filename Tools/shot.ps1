param([string]$At = "", [int]$Delay = 12, [switch]$NoBuild, [string]$Extra = "")
# Build the editor target, run the game with -IRLShot, leave the screenshot in Saved/Screenshots/WindowsEditor.
$proj = "C:\Users\Harold\GAME DEVELOPMENT\IRL-HelloWorld\IRLHelloWorld.uproject"
$ue = "C:\Program Files\Epic Games\UE_5.8\Engine"
if (-not $NoBuild) { & "$ue\Build\BatchFiles\Build.bat" IRLHelloWorldEditor Win64 Development "-Project=$proj" -WaitMutex 2>&1 | Select-String -Pattern "error|Result:" | Select-Object -First 15 }
if (-not $NoBuild -and $LASTEXITCODE -ne 0) { exit 1 }
$shots = "C:\Users\Harold\GAME DEVELOPMENT\IRL-HelloWorld\Saved\Screenshots\WindowsEditor"
Remove-Item "$shots\*.png" -ErrorAction SilentlyContinue
$out = "$env:TEMP\irl_run.txt"
$p = Start-Process "$ue\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList "`"$proj`" -game -windowed -ResX=1280 -ResY=720 -IRLShot -IRLShotDelay=$Delay $Extra $(if ($At) { "-IRLShotAt=$At" }) -unattended -nosplash -stdout -FullStdOutLogOutput" -PassThru -NoNewWindow -RedirectStandardOutput $out
$deadline = (Get-Date).AddSeconds(900)
while ((Get-Date) -lt $deadline -and -not (Test-Path "$shots\*.png")) { Start-Sleep 3 }
Start-Sleep 3
Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
Get-ChildItem $shots | Select-Object Name, Length
Select-String -Path $out -Pattern "Error:|Failed to find|CDO Constructor" | Select-Object -First 15 | ForEach-Object { $_.Line }
