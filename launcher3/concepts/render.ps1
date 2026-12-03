# Renders each concept screen to a 1920x1080 PNG in images/ with headless Edge.
# Usage: .\render.ps1            (all)    .\render.ps1 a-spotlight   (one design)
param([string]$Only = "")
$ErrorActionPreference = "Continue"   # Edge writes harmless noise to stderr
$edge = "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
$here = $PSScriptRoot
$out = Join-Path $here "images"
New-Item -ItemType Directory -Force $out | Out-Null
$profile = Join-Path $here ".edge-profile"

$designs = @{
  "a-spotlight" = @("home", "settings", "install", "shaders")
  "b-rail"      = @("home", "settings", "install", "shaders")
  "c-cinema"    = @("home", "settings", "install", "shaders", "projects")
}
foreach ($d in $designs.Keys) {
  if ($Only -and $d -ne $Only) { continue }
  if (-not (Test-Path (Join-Path $here "$d.html"))) { continue }
  foreach ($s in $designs[$d]) {
    $png = Join-Path $out "$d-$s.png"
    $url = "file:///" + ((Join-Path $here "$d.html") -replace '\\', '/' -replace ' ', '%20') + "#$s"
    & $edge --headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=1 --user-data-dir="$profile" `
      --window-size=1920,1080 --virtual-time-budget=3000 --screenshot="$png" $url 2>$null | Out-Null
    Write-Output "$d-$s.png"
  }
}
