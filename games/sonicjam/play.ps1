# Launch Sonic Jam with the CPU compositor (the path the menu/sky fixes were verified on).
# Usage:  .\games\sonicjam\play.ps1      (run from the repo root, after .\build.ps1)
$env:SATURN_RENDERER = 'software'
& "$PSScriptRoot\..\..\runner\saturnwin.exe" "$PSScriptRoot\game.toml" @args
