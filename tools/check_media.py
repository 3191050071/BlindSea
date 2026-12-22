"""Read back the entire movie with ffmpeg. Track cuts, dark frames and stereo levels."""
import sys,os,re,subprocess,json,argparse
from pathlib import Path
base=Path(__file__).resolve().parents[1]
os.chdir(base)
sys.path.insert(0,str(base/'build'/'py'))
import imageio_ffmpeg
import numpy as np
from scipy.signal import correlate
ff=imageio_ffmpeg.get_ffmpeg_exe()
a=argparse.ArgumentParser()
a.add_argument('file')
a.add_argument('--fps',type=int,default=60)
a.add_argument('--size',type=str,default='3840x2160')
a.add_argument('--ref',type=str)
a.add_argument('--duration',default=126.,type=float)
opt=a.parse_args()
file=Path(opt.file)
diagnostics=base/'checks'
width,height=192,108
args=[ff,'-hide_banner','-nostdin','-xerror','-i',str(file),'-map','0:v:0','-vf',f'scale={width}:{height}:flags=area,format=rgb24','-fps_mode','passthrough','-f','rawvideo','-']
log=diagnostics/(file.stem+'_video.txt')
with log.open('wb') as errs:
    p=subprocess.Popen(args,stdout=subprocess.PIPE,stderr=errs,bufsize=width*height*3*8,creationflags=subprocess.CREATE_NO_WINDOW)
    last=None
    stats=[]
    while True:
        f=p.stdout.read(width*height*3)
        if not f:break
        im=np.frombuffer(f,np.uint8).reshape(height,width,3).astype('f')[7:-7]
        y=im[:,:,0]*.26+im[:,:,1]*.67+im[:,:,2]*.07
        mv=float(np.mean(np.abs(y-last))) if last is not None else 0
        stats.append((y.mean(),y.max(),mv,np.count_nonzero((im[:,:,0]>121)&(im[:,:,0]>im[:,:,2]*1.35)&(im[:,:,1]>45)),(y>219).mean()))
        last=y
    if p.wait():raise RuntimeError(log.read_text(errors='replace')[-1200:])
ls=log.read_text(errors='replace')
lines=[l.strip() for l in ls.splitlines() if 'Stream #0:' in l and ('Video:' in l or 'Audio:' in l)]
print(*lines[:2],sep='\n')
print('Frames',len(stats),'time',len(stats)/opt.fps)
assert opt.size in lines[0],lines[0]
assert '48000 Hz' in lines[1] and 'stereo' in lines[1]
assert abs(len(stats)-opt.duration*opt.fps)<.6
s=np.array(stats)
t=(np.arange(len(s))+.001)/opt.fps
def ranges(ids):
    if not ids.size:return []
    groups=np.split(ids,1+np.flatnonzero(np.diff(ids)>1))
    return [(round(t[g[0]],3),round(t[g[-1]],3)) for g in groups]
print('Max Y < 64 excluding fades',ranges(np.flatnonzero((s[:,1]<64)&(t>1)&(t<min(118,opt.duration-.81)))))
print('Dark cuts',ranges(np.flatnonzero((s[:,0]<1.3)&(t>1.4)&(t<min(120,opt.duration-.81)))))
print('Frozen runs over 4 frames',[a for a in ranges(np.flatnonzero((s[:,2]<.068)&(t>1)&(t<min(117,opt.duration-.83)))) if a[1]-a[0]>.14])
cuts=sorted(np.argpartition(-s[:,2],16)[:16])
print('Strongest cuts (sec, delta)',[(round(float(t[j]),2),round(float(s[j,2]),2)) for j in cuts])
print('Max above 219',round(float(s[:,4].max()),4),'at',float(t[np.argmax(s[:,4])]))
print('Potential occlusion',ranges(np.flatnonzero((s[:,3]<2)&(t>1.3)&(t<min(113,opt.duration-.81)))))
np.savetxt(diagnostics/(file.stem+'_video.csv'),np.column_stack([t,s]),fmt='%.5f',delimiter=',',header='Time,Yavg,Ymax,diff,amber,hi')
pcm=subprocess.check_output([ff,'-hide_banner','-loglevel','error','-xerror','-i',str(file),'-map','0:a:0','-ac','2','-ar','48000','-f','f32le','-'])
y=np.frombuffer(pcm,'<f4').reshape(-1,2)
def db(v):return float(20*np.log10(max(1.e-10,v)))
rms=lambda a:np.sqrt(np.mean(a*a))
print('Sound seconds',len(y)/48000,'dBfs peak %.3f RMS %.3f stereo diff %.3f'%(db(abs(y).max()),db(rms(y)),db(rms(y[:,0]-y[:,1]))))
assert np.isfinite(y).all()
assert abs(len(y)/48000-opt.duration)<.12
if opt.ref:
    import wave
    with wave.open(opt.ref,'rb') as w:
        src=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2).astype('f')/32768
    points=[7.43,25.19,53.36,57.37,74,94.43,99.84,121.83] if opt.duration>122 else [1.02,2.88,5.24,8.42,12.35,16.21]
    for ts in points:
        if ts+1>opt.duration:continue
        j=round(ts*48000)
        v=y[j-4800:j+43200].mean(axis=1)
        a=src[j:j+38400].mean(axis=1)
        corr=correlate(v,a,mode='valid',method='fft')
        offset=int(np.argmax(corr))-4800
        print('audio shift at %6.2fs %5d samples (%5.2f ms)'%(ts,offset,offset/48))
        assert abs(offset)<=1536
print('PASS full decode and timing',flush=True)
