# Packages the CityWalk Shipping build. Runs detached so it survives the Claude session ending.
$ue = 'C:\Program Files\Epic Games\UE_5.8'
$log = 'C:\CityWalk\_scripts\out\package_build.log'
$done = 'C:\CityWalk\_scripts\out\package_build.done'
Remove-Item $done -ErrorAction SilentlyContinue
& "$ue\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=C:\CityWalk\GameAnimationSample\GameAnimationSample.uproject" `
  -noP4 -platform=Win64 -clientconfig=Shipping -target=CityWalk -build -cook -stage -pak -iostore -compressed -prereqs `
  -archive "-archivedirectory=C:\CityWalk\Build" -utf8output -unattended -nocompileeditor `
  "-map=/Game/Levels/DefaultLevel" *> $log
"exit=$LASTEXITCODE $(Get-Date)" | Out-File $done -Encoding utf8
