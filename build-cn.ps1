param([string]$WorkDir = "$PSScriptRoot\work-cn", [switch]$ReuseCache)
$ErrorActionPreference = 'Stop'
$version = 'V0.9.1'
$commit = '9749ffb8a31b5cd61f754f3aea564192e52565c6'
function Run-Native { param([string]$Command,[string[]]$Arguments) & $Command @Arguments; if ($LASTEXITCODE -ne 0) { throw "${Command} failed: $LASTEXITCODE" } }
$WorkDir = [IO.Path]::GetFullPath($WorkDir)
Write-Host "QuickMenu $version (native controls, fixed settings and dungeon map cache repair) | upstream $commit | source $env:GITHUB_SHA"
if (-not (Select-String -LiteralPath "$PSScriptRoot\quickmenu.inc" -Pattern ('QuickMenu ' + [regex]::Escape($version) + ':') -Quiet)) { throw 'Incorrect QuickMenu source version' }
if (Test-Path $WorkDir) {
    if (-not $ReuseCache -or -not (Test-Path "$WorkDir\.git")) { throw 'Existing work directory: use a new directory or explicitly enable cache reuse.' }
    $head = & git -C $WorkDir rev-parse HEAD
    if ($LASTEXITCODE -ne 0 -or $head -ne $commit) { throw 'Cached source revision mismatch; rerun with clean build enabled.' }
    Write-Host 'Reusing cached source and MSBuild intermediates.'
} else {
    Run-Native git @('clone','https://github.com/wonderfulnx/Shipwright-CN.git',$WorkDir)
    Run-Native git @('-C',$WorkDir,'checkout','--detach',$commit)
}
Run-Native git @('-C',$WorkDir,'submodule','update','--init','--recursive')
Run-Native python @("$PSScriptRoot\apply.py",$WorkDir)
$build = Join-Path $WorkDir 'build\x64'
Run-Native cmake @('-S',$WorkDir,'-B',$build,'-G','Visual Studio 17 2022','-T','v143','-A','x64','-DCMAKE_BUILD_TYPE:STRING=Release')
Run-Native cmake @('--build',$build,'--config','Release','--target','GenerateSohOtr')
Run-Native cmake @('--build',$build,'--config','Release')
$exe = Join-Path $WorkDir 'x64\Release\soh.exe'
if (-not (Test-Path $exe -PathType Leaf)) { throw "Compiled EXE not found: $exe" }
$out = Join-Path $PSScriptRoot 'output-cn'; New-Item -ItemType Directory -Path $out -Force | Out-Null
$dest = Join-Path $out "soh_QuickMenu_$version.exe"
Copy-Item $exe $dest -Force
$sha = (Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash
@("GameVersion=9.2.3", "BaseRelease=9.2.3-cn-rc2", "QuickMenu=$version", "Revision=quickmenu-v0.9.1-pause-hud", "Edition=CN", "Upstream=$commit", "Source=$env:GITHUB_SHA", "SHA256=$sha", "File=$(Split-Path $dest -Leaf)") | Set-Content -LiteralPath (Join-Path $out 'BUILD_INFO.txt') -Encoding utf8
Write-Host "BUILD SUCCESS: $dest (SHA256 $sha)"
