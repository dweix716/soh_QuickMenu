param([string]$WorkDir = "$PSScriptRoot\work-en-9.3.2", [switch]$ReuseCache)
$ErrorActionPreference = 'Stop'
$version = 'v0.8.5.7'
$commit = '682e2695c1e6d52cec35a6ff558f5361957fdaec'
function Run-Native { param([string]$Command,[string[]]$Arguments) & $Command @Arguments; if ($LASTEXITCODE -ne 0) { throw "${Command} failed: $LASTEXITCODE" } }
$WorkDir = [IO.Path]::GetFullPath($WorkDir)
Write-Host "QuickMenu $version (native controls, fixed settings and dungeon map cache repair) | upstream $commit | source $env:GITHUB_SHA"
if (-not (Select-String -LiteralPath "$PSScriptRoot\quickmenu.inc" -Pattern ('QuickMenu ' + [regex]::Escape($version) + ':') -Quiet)) { throw 'Incorrect QuickMenu source version' }
if (Test-Path $WorkDir) {
    if (-not $ReuseCache -or -not (Test-Path "$WorkDir\.git")) { throw 'Existing work directory: use a new directory or explicitly enable cache reuse.' }
    $head = & git -C $WorkDir rev-parse HEAD
    if ($LASTEXITCODE -ne 0 -or $head -ne $commit) { throw 'Cached source revision mismatch; rerun with clean build enabled.' }
    Write-Host 'Reusing cached source and Ninja intermediates.'
} else {
    Run-Native git @('clone','https://github.com/HarbourMasters/Shipwright.git',$WorkDir)
    Run-Native git @('-C',$WorkDir,'checkout','--detach',$commit)
}
Run-Native git @('-C',$WorkDir,'submodule','update','--init','--recursive')
Run-Native python @("$PSScriptRoot\apply.py",$WorkDir)
# Ninja build, matching the official 9.3.2 CI. Run from an x64 MSVC developer shell.
$build = Join-Path $WorkDir 'build-windows'
Run-Native cmake @('-S',$WorkDir,'-B',$build,'-G','Ninja','-DCMAKE_MAKE_PROGRAM=ninja','-DCMAKE_BUILD_TYPE:STRING=Release','-DBUILD_REMOTE_CONTROL=1')
Run-Native cmake @('--build',$build,'--config','Release','--target','GenerateSohOtr')
Run-Native cmake @('--build',$build,'--config','Release','--parallel','10')
$exeCandidates = @((Join-Path $build 'soh\Release\soh.exe'), (Join-Path $WorkDir 'x64\Release\soh.exe'), (Join-Path $build 'soh\soh.exe')) | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf }
if (@($exeCandidates).Count -ne 1) { throw "Expected exactly one compiled soh.exe, found: $exeCandidates" }
$exe = @($exeCandidates)[0]
if (-not (Test-Path $exe -PathType Leaf)) { throw "Compiled EXE not found: $exe" }
$out = Join-Path $PSScriptRoot 'output-en'; New-Item -ItemType Directory -Path $out -Force | Out-Null
$dest = Join-Path $out "soh_QuickMenu_${version}_EN_9.3.2.exe"
Copy-Item $exe $dest -Force
$otr = Join-Path $build 'soh\soh.o2r'
if (-not (Test-Path -LiteralPath $otr -PathType Leaf)) { throw "Missing English soh.o2r: $otr" }
Copy-Item -LiteralPath $otr -Destination (Join-Path $out 'soh.o2r') -Force
$sha = (Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash
@("GameVersion=9.3.2", "ResourceSHA256=$((Get-FileHash -LiteralPath (Join-Path $out 'soh.o2r') -Algorithm SHA256).Hash)", "QuickMenu=$version", "Revision=compact-floor-column", "Edition=EN", "Upstream=$commit", "Source=$env:GITHUB_SHA", "SHA256=$sha", "File=$(Split-Path $dest -Leaf)") | Set-Content -LiteralPath (Join-Path $out 'BUILD_INFO.txt') -Encoding utf8
Write-Host "BUILD SUCCESS: $dest (SHA256 $sha)"
