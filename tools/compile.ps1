param([switch]$Clean,[switch]$ShadersOnly,[switch]$Quick,[switch]$Pack)
$ErrorActionPreference='Stop'
$base = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $base
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$toolsRoot = Join-Path $pf 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $toolsRoot -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) {throw 'Visual Studio C++ x64 tools missing'}
$vc = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$kit = Get-ChildItem -Path "$pf\Windows Kits\10\bin\*\x64\fxc.exe" | Sort-Object -Property FullName -Descending | Select-Object -First 1
$fxc=$kit.FullName
if (!$kit) { throw 'Windows SDK missing' }
foreach($dir in 'build','release','checks'){ if(!(Test-Path -LiteralPath $dir)){New-Item -ItemType Directory -Path $dir | Out-Null} }
$jobs=@{ 'form'=@('vsForm','psForm');'speck'=@('vsSpeck','psSpeck');'optics'=@('vsScreen','psSea','psLight','psDown','psUp','psFinal','psAdd') }
$rc=@('#pragma code_page(65001)')
$common=(Get-Item 'shaders\water.hlsli').LastWriteTime
$ids=@('vsForm','psForm','vsSpeck','psSpeck','vsScreen','psSea','psLight','psDown','psUp','psFinal','psAdd')
foreach($name in @('form','speck','optics')){
 $inputFile="shaders\$name.hlsl"
 $time=(Get-Item $inputFile).LastWriteTime
 foreach ($entry in $jobs[$name]){
   $binary = "build\$entry.bin"
   $profile=$entry.Substring(0,2)+'_5_0'
   if($Clean -or !(Test-Path $binary) -or (Get-Item $binary).LastWriteTime -lt $time -or (Get-Item $binary).LastWriteTime -lt $common){
     & $fxc /nologo /O3 /Ges /E $entry /T $profile /Fo $binary $inputFile
     if($LASTEXITCODE){throw $entry}
   }
   $id=100+$ids.IndexOf($entry)
   $rc+=('{0} RCDATA "{1}.bin"' -f $id,$entry)
 }
}
if($ShadersOnly){return}
if(Test-Path -LiteralPath 'build\blindsea.ico'){$rc+='1 ICON "blindsea.ico"'}
if(Test-Path -LiteralPath 'build\sound.pack'){$rc+='200 RCDATA "sound.pack"'}
if(Test-Path -LiteralPath 'art\version.rc'){$rc+=(Get-Content -LiteralPath 'art\version.rc' -Raw -Encoding utf8)}
[IO.File]::WriteAllLines("$base\build\app.rc",[string[]]$rc,[Text.UTF8Encoding]::new($false))
$flags=if($Quick){'/Od'}else{'/O2 /fp:fast /Ob2 /Oi'}
if($Pack){$flags+=' /DSEASHIP=1'}
$cmd=@"
@echo off
call "$vc" >nul
if errorlevel 1 exit /b 1
rc /nologo /fo app.res app.rc
if errorlevel 1 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /MT /permissive- /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /W3 /wd4244 /wd4267 /wd4305 $flags ..\src\main.cpp app.res /Fe:BlindSea.exe /link /opt:ref /opt:icf /incremental:no /subsystem:windows d3d11.lib dxgi.lib d2d1.lib dwrite.lib ole32.lib windowscodecs.lib user32.lib gdi32.lib winmm.lib shell32.lib advapi32.lib
"@
[IO.File]::WriteAllText("$base\build\compile.cmd",$cmd,[Text.Encoding]::ASCII)
Push-Location -LiteralPath build
try{& .\compile.cmd; if($LASTEXITCODE){throw 'Native build failed'}}finally{Pop-Location}
if($Pack){Copy-Item -LiteralPath 'build\BlindSea.exe' -Destination 'release\BlindSea.exe' -Force}
