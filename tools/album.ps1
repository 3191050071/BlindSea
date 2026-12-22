$ErrorActionPreference='Stop'
$base=Split-Path -Parent $PSScriptRoot
Push-Location -LiteralPath $base
try {
    $ff=(& python -c "import sys; sys.path.insert(0,'build/py'); import imageio_ffmpeg; print(imageio_ffmpeg.get_ffmpeg_exe())")
    if(!$ff){throw 'Install the build dependencies in build\py first.'}
    $dest=Join-Path $base 'release\原声'
    New-Item -ItemType Directory -Path $dest -Force | Out-Null
    & .\build\BlindSea.exe --frames 1440 1440 -14.93 -26.65 | Out-Null
    if($LASTEXITCODE){throw 'Cover capture failed'}
    function Publish-SoundingsTrack([int]$track,[string]$name,[string]$pcm,[string]$art,[string]$mode) {
        $filename=Join-Path $dest ("{0:D2} {1}.flac" -f $track,$name)
        & .\build\BlindSea.exe $mode $pcm | Out-Null
        if($LASTEXITCODE){throw "Mixdown failed"}
        & $ff -nostdin -v error -n -i $pcm -i $art -map 0:a:0 -map 1:v:0 -c:a flac -compression_level 9 -c:v copy -disposition:v:0 attached_pic -metadata:s:v:0 'title=Cover' -metadata:s:v:0 'comment=Cover (front)' -metadata "title=$name" -metadata 'album=盲海 · SOUNDINGS' -metadata 'artist=SOUNDINGS' -metadata "track=$track/2" -metadata 'genre=Soundtrack' -metadata 'comment=鲸歌采样 · Spyrogumas, Humpbackwhale2.ogg, CC0 1.0. https://commons.wikimedia.org/wiki/File:Humpbackwhale2.ogg' $filename
        if($LASTEXITCODE){throw "FLAC encode failed or output already exists"}
        $hashA=(& $ff -hide_banner -v error -i $pcm -map 0:a:0 -c:a pcm_s16le -f hash -)
        $hashB=(& $ff -hide_banner -v error -i $filename -map 0:a:0 -c:a pcm_s16le -f hash -)
        if(!$hashB -or $hashA -ne $hashB){throw "PCM mismatch"}
        Write-Output "$name decoded PCM $hashB"
    }
    Publish-SoundingsTrack 1 '欢迎回家' .\build\album01.wav .\checks\f001.png '--greeting-score'
    Publish-SoundingsTrack 2 '第四声' .\build\album02.wav .\checks\f000.png '--score'
} finally {
    Pop-Location
}
