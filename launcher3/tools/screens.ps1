# Renders every TRG Launcher 3.0 screen to build\launcher3\screens\*.png, walking the test build through setup
# with the stand-in game (trg_fake_game) and sample packages (trg_addons_test --make-samples). Run after build.bat.
#   .\launcher3\tools\screens.ps1            all screens (downloads the art the first time)
#   .\launcher3\tools\screens.ps1 -Offline   no network: uses the art cached by an earlier run
param([switch]$Offline)
$ErrorActionPreference = "Stop"
$build = Resolve-Path (Join-Path $PSScriptRoot "..\..\build")
$single = Join-Path $build "launcher3\examples\single"
$run = Join-Path $build "launcher3\screens-run"
$out = Join-Path $build "launcher3\screens"
$samples = Join-Path $build "launcher3\samples"
New-Item -ItemType Directory -Force $run, $out | Out-Null

# A fresh launcher folder (the art cache stays between runs).
Get-ChildItem $run -Exclude cache | Remove-Item -Recurse -Force
Copy-Item (Join-Path $single "trg_launcher3_test.exe") $run
$exe = Join-Path $run "trg_launcher3_test.exe"
$settings = Join-Path $run "sneak_king_recompiled.txt"
Set-Content -Encoding utf8 $settings "auto_update = false`nupdate_check = false`nfullscreen = false`nreturn_note_seen = true`n"
& (Join-Path $build "launcher3\trg_addons_test.exe") --make-samples $samples | Out-Null

function Shot([string]$name, [string[]]$launcherArgs, [int]$frames = 90, [switch]$Online) {
  $a = @("--screenshot", (Join-Path $out "$name.bmp"), "--frames", "$frames") + $launcherArgs
  if ($Offline -or -not $Online) { $a += "--offline" }
  $a = $a | ForEach-Object { if ($_ -match ' ') { '"' + $_ + '"' } else { $_ } }  # paths with spaces
  Start-Process -FilePath $exe -ArgumentList $a -WorkingDirectory $run -Wait
  Write-Output $name
}

# 1. Nothing downloaded yet (fetches the art and the other projects' art once).
Shot "01-home-new" @("--view", "home") 1500 -Online
Shot "02-projects" @("--view", "projects") 900 -Online

# 2. The port downloaded (the stand-in game), no copy yet.
$game = Join-Path $run "games\sneak_king"
New-Item -ItemType Directory -Force $game | Out-Null
Copy-Item (Join-Path $build "launcher3\trg_fake_game.exe") (Join-Path $game "sneak_king.exe")
Set-Content -Encoding ascii (Join-Path $game "update-files.txt") "version 1.2.0`n"
Shot "03-home-downloaded" @("--view", "home")
Shot "04-setup-copy" @("--view", "setup:0")

# 3. The game's own files in (as after the disc install): the title update is next.
Copy-Item -Recurse (Join-Path $samples "game") (Join-Path $game "game")
Shot "05-home-needs-update" @("--view", "home")
Shot "06-setup-title-update" @("--view", "setup:0:tu")
Shot "07-setup-wrong-game" @("--view", "setup:0:tu", "--drop", (Join-Path $samples "other-game-tu\TU_OTHER")) 120
Shot "08-setup-after-update" @("--view", "setup:0:tu", "--drop", (Join-Path $samples "title-update\TU_SAMPLE_00000001")) 240
Shot "09-setup-dlc-installed" @("--view", "setup:0:dlc", "--drop", (Join-Path $samples "dlc")) 240

# 4. Shaders: part way, and a failure.
$env:TRG_FAKE_SHADER_SECONDS = "2"
$env:TRG_FAKE_SHADER_HOLD_AT = "69"
Shot "10-shaders" @("--view", "shaders:0") 400
Remove-Item Env:TRG_FAKE_SHADER_HOLD_AT
$env:TRG_FAKE_SHADER_FAIL = "1"
Shot "11-shaders-failed" @("--view", "shaders:0") 500
Remove-Item Env:TRG_FAKE_SHADER_FAIL, Env:TRG_FAKE_SHADER_SECONDS

# 5. Ready: the shaders marked built for this version and title update.
Add-Content -Encoding utf8 $settings "shaders_ready_sneak_king = 1.2.0|0.0.0.71`nshaders_count_sneak_king = 4210`n"
Shot "12-home-ready" @("--view", "home")
Shot "13-home-cards" @("--view", "home", "--press", "down,right,right")
Shot "14-settings-addons" @("--view", "game:0:Add-ons")
Shot "15-settings-shaders" @("--view", "game:0:Shaders")
Shot "16-settings-launcher" @("--view", "game:0:Launcher")
Shot "17-settings-about" @("--view", "game:0:About")

# PNGs for viewing.
python -c "import sys,glob,os; from PIL import Image; [ (Image.open(p).save(p[:-4]+'.png'), os.remove(p)) for p in glob.glob(os.path.join(sys.argv[1],'*.bmp')) ]" $out
Write-Output "Screens in $out"
