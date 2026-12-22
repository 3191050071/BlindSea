$ErrorActionPreference='Stop'
$base=Split-Path -Parent $PSScriptRoot
Push-Location -LiteralPath (Join-Path $base 'build')
try {
  $pf=[Environment]::GetFolderPath('ProgramFilesX86')
  $vs=& (Join-Path $pf 'Microsoft Visual Studio\Installer\vswhere.exe') -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  $vc=Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
  $cmd=@"
@echo off
call "$vc" >nul
cl /nologo /std:c++20 /O2 /fp:fast /utf-8 /EHsc /DUNICODE /D_UNICODE ..\tools\clearance.cpp /Fe:clearance.exe
"@
  [IO.File]::WriteAllText("$base\build\probe.cmd",$cmd,[Text.Encoding]::ASCII)
  & .\probe.cmd
  if($LASTEXITCODE){throw 'Build failure'}
  & .\clearance.exe | Set-Content -LiteralPath '..\checks\camera.txt'
} finally {Pop-Location}
Get-Content -LiteralPath "$base\checks\camera.txt"
