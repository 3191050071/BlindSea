"""Pipe the Direct3D render into ffmpeg. No preview window and no temporary image sequence."""
from pathlib import Path
import sys,subprocess,argparse,time,os
base=Path(__file__).resolve().parents[1]
os.chdir(base)
sys.path.insert(0,str(base/'build'/'py'))
import imageio_ffmpeg
ff=imageio_ffmpeg.get_ffmpeg_exe()
a=argparse.ArgumentParser()
a.add_argument('output')
a.add_argument('--width',type=int,default=3840)
a.add_argument('--height',type=int,default=2160)
a.add_argument('--fps',type=int,default=60)
a.add_argument('--start',type=float,default=0.)
a.add_argument('--duration',type=float,default=126.)
a.add_argument('--cpu',action='store_true')
a.add_argument('--letter',action='store_true',help='Render the homecoming letter, 18 seconds')
a.add_argument('--exe',default='build/BlindSea.exe')
a.add_argument('--quality',type=int,default=16)
a.add_argument('--oversample',type=int,default=1)
p=a.parse_args()
if p.letter:p.duration=min(p.duration,18.-p.start)
movie=Path(p.output)
tmp=movie.with_name(movie.stem+'.writing'+movie.suffix)
track=Path('build')/(movie.stem+'_stereo.wav')
exe=Path(p.exe).resolve()
subprocess.run([exe,'--greeting-score' if p.letter else '--score',track],check=True,creationflags=subprocess.CREATE_NO_WINDOW)
first=int(round(p.start*p.fps))
frames=int(round(p.fps*p.duration))
flags=subprocess.CREATE_NO_WINDOW
begin=time.monotonic()
cmd=[exe,'--greeting' if p.letter else '--stream',str(p.width),str(p.height),str(p.fps),str(first),str(frames),str(p.oversample)]
source=subprocess.Popen(cmd,stdout=subprocess.PIPE,stdin=subprocess.DEVNULL,bufsize=1048576,creationflags=flags)
spec='{}x{}'.format(p.width,p.height)
rate='62M' if p.width>=3200 else '21M'
maxrate='103M' if p.width>=3200 else '42M'
enc=['-c:v','h264_nvenc','-preset','p6','-tune','hq','-rc','vbr','-cq',str(p.quality),'-b:v',rate,'-maxrate',maxrate,'-bufsize','124M','-multipass','fullres','-bf','3','-rc-lookahead','26','-spatial-aq','1','-aq-strength','7','-g',str(2*p.fps)]
if p.cpu:enc=['-c:v','libx264','-preset','medium','-crf',str(p.quality),'-g',str(p.fps*2),'-threads','12']
vf='scale=iw:ih:flags=accurate_rnd+full_chroma_int:out_color_matrix=bt709:out_range=tv,format=yuv420p'
title='盲海 · 欢迎回家 / Welcome Home' if p.letter else '盲海 · 第四声 / The Fourth Note'
params=[ff,'-nostdin','-hide_banner','-loglevel','warning','-y','-f','rawvideo','-pixel_format','bgra','-video_size',spec,'-framerate',str(p.fps),'-i','pipe:0','-ss',str(p.start),'-t',str(p.duration),'-i',str(track),'-map','0:v:0','-map','1:a:0','-vf',vf,'-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',*enc,'-c:a','aac','-ar','48000','-b:a','320k','-movflags','+faststart','-metadata','title='+title,'-metadata','comment=Soundings | rendered in the native 3D engine. Humpback whale field recording by Spyrogumas (CC0 1.0).','-progress','build/encode.txt',str(tmp)]
if p.letter:params[-1:-1]=['-af','afade=t=in:st=0:d=0.51,afade=t=out:st=16.69:d=1.31']
params[-1:-1]=['-bsf:v','h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1']
print('render start',first,frames,p.fps,spec,flush=True)
try:
    target=subprocess.Popen(params,stdin=source.stdout,creationflags=flags)
    source.stdout.close()
    code=target.wait()
    rc=source.wait()
    if rc or code:
        raise RuntimeError(f'Direct3D {rc}, ffmpeg {code}')
    if tmp.stat().st_size<10000:raise RuntimeError('empty output')
    tmp.replace(movie)
    print(f'completed {frames} frames, {time.monotonic()-begin:.2f}s, {movie.stat().st_size:,} bytes',flush=True)
finally:
    if source.poll() is None:source.kill()
