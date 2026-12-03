param([string]$WorkDir = "$PSScriptRoot\work-cn")
$ErrorActionPreference = 'Stop'
function Run-Native { param([string]$Command,[string[]]$Arguments) & $Command @Arguments; if ($LASTEXITCODE -ne 0) { throw "$Command failed: $LASTEXITCODE" } }
$WorkDir = [IO.Path]::GetFullPath($WorkDir)
$commit = '9749ffb8a31b5cd61f754f3aea564192e52565c6'
if (Test-Path $WorkDir) { throw 'Choose a new working directory; this script will not overwrite it.' }
Run-Native git @('clone','https://github.com/wonderfulnx/Shipwright-CN.git',$WorkDir)
Run-Native git @('-C',$WorkDir,'checkout','--detach',$commit)
Run-Native git @('-C',$WorkDir,'submodule','update','--init','--recursive')
Run-Native python @("$PSScriptRoot\apply.py",$WorkDir)
$build = Join-Path $WorkDir 'build\x64'
Run-Native cmake @('-S',$WorkDir,'-B',$build,'-G','Visual Studio 17 2022','-T','v143','-A','x64','-DCMAKE_BUILD_TYPE:STRING=Release')
Run-Native cmake @('--build',$build,'--config','Release','--target','GenerateSohOtr')
Run-Native cmake @('--build',$build,'--config','Release')
$exe = Join-Path $WorkDir 'x64\Release\soh.exe'
if (-not (Test-Path $exe -PathType Leaf)) { throw "Compiled EXE not found: $exe" }
$out = Join-Path $PSScriptRoot 'output-cn'; New-Item -ItemType Directory -Path $out -Force | Out-Null
$dest=Join-Path $out 'soh_QuickMenu.exe'
if(Test-Path $dest){throw "Output already exists: $dest"}
Copy-Item $exe $dest
Write-Host "Built: $dest. Test in a copy of your game folder, not the original."
