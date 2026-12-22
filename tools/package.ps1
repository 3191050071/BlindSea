param([switch]$Playthrough)
$ErrorActionPreference='Stop'
$base=Split-Path -Parent $PSScriptRoot
$release=Join-Path $base 'release'
$build=Join-Path $base 'build\BlindSea.exe'
$exe=Join-Path $release 'BlindSea.exe'
if(!(Test-Path -LiteralPath $build)){throw 'Compile the program first.'}
$expected=(Get-FileHash -LiteralPath $build).Hash
if(!(Test-Path -LiteralPath $exe) -or (Get-FileHash -LiteralPath $exe).Hash -ne $expected) {
    if (@(Get-Process -Name BlindSea -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq $exe}).Count) {
        throw 'The previous version in release is open.'
    }
    Copy-Item -LiteralPath $build -Destination $exe -Force
}
$guide=Join-Path $release '开始之前.txt'
$body=[IO.File]::ReadAllText((Join-Path $PSScriptRoot '开始之前.txt'))
$body=$body.Replace([string][char]13,'').Replace([string][char]10,([string][char]13+[string][char]10))
[IO.File]::WriteAllText($guide,$body,[Text.UTF8Encoding]::new($true))
$zip=Join-Path $release 'BlindSea-Windows-x64.zip'
$tmp=Join-Path $base ('checks\异地 解压 '+[guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $tmp | Out-Null
Compress-Archive -LiteralPath $exe,$guide -DestinationPath $zip -Force -CompressionLevel Optimal
Expand-Archive -LiteralPath $zip -DestinationPath $tmp
$copy=Join-Path $tmp 'BlindSea.exe'
if((Get-FileHash -LiteralPath $copy).Hash -ne $expected){throw 'Different executable in archive.'}
if((Get-FileHash -LiteralPath (Join-Path $tmp '开始之前.txt')).Hash -ne (Get-FileHash -LiteralPath $guide).Hash){throw 'Guide did not round-trip.'}
Write-Output "Extracted to $tmp"
Write-Output "SHA256 $expected"
Get-Item -LiteralPath $exe,$zip | Format-Table Name,Length
Push-Location -LiteralPath $tmp
try{
    New-Item -ItemType Directory -Path 'checks' | Out-Null
    $tests=@('--selftest')
    if ($Playthrough){$tests+='--playtest'}
    foreach ($mode in $tests) {
        & $copy $mode | Out-Null
        $rc=$LASTEXITCODE
        $result=Get-Content -LiteralPath (Join-Path $tmp "checks\BlindSea$mode.log") -Raw
        Write-Output $result
        if($rc -ne 0 -or !$result.Contains('PASS')){throw "Failed $mode"}
    }
}finally{
    Pop-Location
}
Write-Output 'PASS archive and extracted executable'
