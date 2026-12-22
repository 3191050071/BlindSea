"""Score and sounds for Soundings. All instruments derive from oscillators,
filtered noise and generated, decorrelated impulse responses. Field recording by Spyrogumas, Humpbackwhale2.ogg, CC0 1.0.
https://commons.wikimedia.org/wiki/File:Humpbackwhale2.ogg
Run from any directory with numpy and scipy available.
"""
import sys, os, struct, wave, time
from pathlib import Path
root = Path(__file__).resolve().parents[1]
build=root/'build'
sys.path.insert(0,str(build/'py'))
import numpy as np
from scipy import signal as sig
from scipy.ndimage import gaussian_filter1d
import math
rng=np.random.default_rng(243526)
sr=48000
twopi=math.tau
def clock(sec):
    return np.arange(round(sec*sr),dtype=np.float32)/np.float32(sr)
def hz(note):
    return 440.*2**((note-69)/12)
def db(x):
    return 20*np.log10(np.maximum(1e-9,x))
def rise(t,a,b):
    x=np.clip((t-a)/(b-a),0.,1.)
    return x*x*(3-2*x)
def env(t,a,r,s=None):
    return rise(t,0,max(a,1/sr))*rise(t,s if s else t[-1],(s if s else t[-1])-max(1/sr,r))
def curve(t,p):
    return np.interp(t,[q[0] for q in p],[q[1] for q in p]).astype(np.float32)
def walk(t,rate):
    k=2+int(t[-1]*rate)
    return np.interp(t,np.linspace(0,t[-1],k),rng.standard_normal(k)).astype(np.float32)
def band(x,low=25,high=14000,order=2):
    sos=sig.butter(order,[low,high],btype='bandpass',fs=sr,output='sos')
    return sig.sosfilt(sos,x,axis=0).astype('f')
def wind(t,low=80,high=500):
    x=band(rng.standard_normal(t.shape,dtype='f'),low,high,3)
    return x/max(.0001,x.std())
def unit(x):
    return x/(np.max(np.abs(x))+.000001)
def rms(x):
    return np.sqrt(np.mean(x*x))
def rmsn(x,l=1):
    return x*(l/(rms(x)+.000001))
def osc(f,t,phase=0):
    if np.ndim(f)==0:
        return np.sin((twopi*f)*t+phase)
    return np.sin(np.cumsum(f,dtype='d')*(twopi/sr)+phase).astype('f')
def stereo(x,p=0):
    if x.ndim==2:
        return x
    return np.stack((x*np.sqrt(1-p),x*np.sqrt(1+p)),axis=1).astype('f')
def blank(d):
    return np.zeros((round(sr*d),2),dtype='f')
def put(m,a,x,gain=1,pan=0):
    j=round(a*sr)
    l,r=max(0,j),min(len(m),j+len(x))
    if l>=r:return
    y=stereo(x[l-j:r-j],pan)
    m[l:r]+=gain*y
def impulse(decay,shade=1):
    t=clock(decay)
    ir=blank(decay)
    for k in range(2):
        a=(wind(t,121,5849*shade)*np.exp(-7*t/decay)*.51+
           wind(t,71,1284*shade)*np.exp(-5.4*t/decay)*.71+
           wind(t,481,9105*shade)*np.exp(-11*t/decay)*.47)
        a*=rise(t,.041,.12)*rise(t,decay,decay-.1)
        ir[:,k]=a/np.linalg.norm(a)
    for j in range(14):
        for k in range(2):
            ir[round(sr*(.023+.013*j+rng.random()*.021)),k]+=rng.uniform(-.17,.17)*np.exp(-.1*j)
    return ir
hall=impulse(5.7,.71)
near=impulse(2.28,1.47)
def verb(a,r=hall,wet=.45,high=6800):
    x=stereo(a)
    rev=np.empty_like(x)
    for k in range(2):
        y=sig.oaconvolve(x[:,k]*.74+x[:,1-k]*.26,r[:,k])
        rev[:,k]=y[:len(x)]
    return x+rmsn(band(rev,78,high),rms(x)*wet)
def pong(freq,kind=0):
    t=clock(4.76)
    v=np.zeros_like(t)
    for i,(mul,g,d) in enumerate([(1,.85,.52),(2.001,.42,.25),(2.983,.235,.19),(4.239,.131,.125),(5.713,.085,.26),(7.114,.069,.117),(9.21,.041,.062)]):
        ph=.39*i
        f=freq*mul
        v+=g*osc(f*(1+.093*np.exp(-t*97)+.0022*np.sin(t*14)),t,ph)*np.exp(-t/d)
        v+=g*.213*osc(f*1.0033,t,ph)*np.exp(-t/d*1.27)
    v+=.39*osc(freq*.5,t,0)*np.exp(-t/.264)
    v+=(wind(t,1950,7041)*.097+wind(t,540,820)*.18)*np.exp(-t*49)
    v*=rise(t,0,.0034)
    v=np.tanh(v*1.11)
    out=stereo(v)
    for l,amp,p in [(.16,.23,-.55),(.321,.146,.72),(.638,.113,-.28),(1.181,.057,.55),(1.776,.043,-.85)]:
        put(out,l,band(v,240,2400),amp,p)
    out=verb(out,near,.44)
    out=verb(out,hall,.31)
    return unit(out)*env(t,.001,.53)[:,None]*.596
def click_pitch(note):
    # Leading edge in the high register, followed by a soft, sliding answer one octave down.
    t=clock(6)
    f=hz(note-12)
    frequency=1-.356*np.exp(-t*35)+.019*np.sin(16.7*t)*np.exp(-1.91*t)+.038*np.exp(-((t-.216)*6)**2)-.143*rise(t,.34,1.26)
    frequency+=.012*np.sin(25.41*t+.46*np.sin(t*6))+.003*walk(t,18)
    a=np.zeros_like(t)
    for k,s in enumerate([.749,.417,.079,.038,.023,.007,.012]):
        a+=osc(f*frequency*(k+1),t,k*.32)*s*np.exp(-t*(1.98+.07*k))
    a+=(.126*osc(f*.5*frequency,t)+.036*wind(t,170,624)+.042*wind(t,713,2100))*np.exp(-t*2.91)
    a+=osc(2*f*(1.002+.081*np.exp(-t*71)),t)*.147*np.exp(-t*7.4)
    a+=osc(3*f,t,.32)*.21*np.exp(-t*17.13)
    a=band(a,53,3300)
    a=a*env(t,.021,.81)*(.79+.197*np.sin(t*6.89))
    out=stereo(a)
    # Harmonics and reverberation from a real, distant humpback phrase.
    s=field(18.97,20.86,.91+.41*(f-144)/180,99,2185)
    put(out,.004,s,.171,.42)
    w=field(27.94,29.28,.693+.46*(f-146)/227)
    put(out,0,w,.117,-.32)
    put(out,.203,a*env(t,.14,.6),.22,-.61)
    put(out,.397,a*env(t,.22,.71),.142,.38)
    put(out,.081,wind(t,410,900)*rise(t,0,.071)*np.exp(-t*6),.026,-.41)
    return unit(verb(out,hall,.71))*env(t,.003,1.18)[:,None]*.62

# Blend transposed phrases from a CC0 field recording into the synthetic voice.
import imageio_ffmpeg, subprocess
pcm=subprocess.check_output([imageio_ffmpeg.get_ffmpeg_exe(),'-v','error','-i',str(root/'art'/'Humpbackwhale2.ogg'),'-f','f32le','-ac','1','-ar',str(sr),'-'])
real=np.frombuffer(pcm,'<f4')
def field(start,stop,speed,low=77,hi=2830):
    n1,n2=int(sr*start),min(len(real),int(sr*stop))
    x=real[n1:n2]
    x=sig.resample_poly(x,1000,round(1000*speed))
    n=clock(len(x)/sr)
    x=band(x,low,hi,4)
    x=unit(x)*env(n,.243,.617)
    return x
def voice(d,base,shape,which):
    fragments=[(4.5,8.62,.51),(18.72,21.12,.56),(.17,4.47,.493),(27.21,31.09,.649),(32.85,36.13,.569)]
    a,b,speed=fragments[which%len(fragments)]
    length=d+5.7
    aa=field(a,b,np.clip((b-a)/(d*1.1),speed*.81,speed*1.17))
    out=blank(length)
    put(out,0,aa,.81,.17)
    put(out,.137,aa,.24,-.79)
    put(out,.024,call(d,base,shape),.54)
    return unit(verb(out,hall,.53))*env(clock(length),.132,1.71)[:,None]*.575
def call(d,base,shape,force=.1,brightness=1):
    t=clock(d)
    f=base*curve(t,[(a*d,b) for a,b in shape])
    f*=1+.0085*np.sin(21.71*t+np.sin(t*6))+walk(t,7)*.0038+.0021*walk(t,37)
    res=540+275*np.sin(.87*t+.41)+.62*f
    harmonic=np.zeros_like(t)
    for i in range(1,16):
        mag=(.97 if i==1 else .263/(i**.97))
        formant=np.exp(-((f*i-res)/154)**2)*.157*brightness
        harmonic+=osc(f*i,t,rng.random())*(mag+formant)
    tone=harmonic*(.84+.12*np.sin(5.4*t)+.047*walk(t,11))
    tone+=osc(f*.5,t,.1)*.42+.041*wind(t,74,430)*(.24+rise(t,d*.63,d*.91))
    tone+=osc(f*1.0046,t)*.23+.023*wind(t,540,1742)
    breath=(.24+.76*rise(t,.07,d*.31))*rise(t,d,d*.66)
    tone=band(np.tanh(.81*tone),38,2440*brightness)
    out=blank(d+5.7)
    tone*=breath*env(t,min(.24,d*.13),d*.17)
    put(out,.041,tone,1,.15)
    put(out,.129,tone,.32,-.46)
    put(out,.413,tone,.21,.63)
    return .518*unit(verb(out,hall,.56))*env(clock(d+5.7),.041,1.6)[:,None]
def subdrop(freq=57,d=4.1):
    t=clock(d)
    a=osc(freq*(.76+.73*np.exp(-t*7.6)),t)+.27*osc(freq*1.5,t)
    a+=.28*wind(t,52,127)+.106*wind(t,132,395)*np.exp(-4.7*t)
    a*=env(t,.024,.68)*np.exp(-1.78*t)
    return unit(verb(a,hall,.293))*.71
def wood():
    t=clock(3.25)
    x=np.zeros_like(t)
    for s,f in [(.012,84),(.163,162),(.27,130),(.327,106),(.361,187)]:
        u=np.maximum(t-s,0)
        a=np.zeros_like(t)
        for k,w in [(1,.88),(1.717,.44),(3.32,.29),(6.32,.25),(9.17,.15)]:
            a+=w*osc(f*k,u)*np.exp(-u*(11+7*k))
        a+=wind(t,250,2900)*.133*np.exp(-u*50)
        x+=a*rise(t,s,s+.0032)*np.exp(-s*2.68)
    return unit(verb(x,near,.54))*.41
def rush(d=5.2):
    t=clock(d)
    a=wind(t,24,212)*.61+wind(t,151,744)*.28+wind(t,728,2381)*.112
    a*=env(t,d*.77,d*.23)*(.8+.17*walk(t,2))
    return unit(verb(stereo(a),near,.76))*.49
def bubbles(sec,rate,large=1):
    m=blank(sec)
    for j in range(int(sec*rate)):
        f=rng.uniform(420,2800)*large
        t=clock(.13)
        dur=rng.uniform(.003,.013)
        k=rng.uniform(3,13)
        pa=rng.uniform(-1,1)
        x=osc(f*(1+t*k),t)*np.exp(-t/dur)*env(t,.0017,.041)
        put(m,rng.uniform(0,sec-.13),x,(rng.random()**3)*.037,pa)
    return m
def ocean(sec):
    t=clock(sec)
    out=blank(sec)
    for k in range(2):
        swell=.81+.18*walk(t,.25)
        out[:,k]+=wind(t,27,123)*.021*swell
        out[:,k]+=wind(t,86,254)*.009*(.89+.18*walk(t,.68))
        out[:,k]+=wind(t,193,761)*.0036*(.81+.18*walk(t,.39))
        out[:,k]+=wind(t,625,4829)*.00131
    out+=stereo(osc(48*(1+.004*np.sin(.38*t)),t)*.012+osc(73.586,t)*.0073)
    out+=verb(bubbles(sec,7,.75),near,.66)*.154
    for i in range(int(sec/5)):
        put(out,rng.uniform(0,sec-3.5),wood(),rng.uniform(.043,.149),rng.uniform(-.72,.72))
    return out
def seamless(a,n=2):
    l=round(n*sr)
    w=rise(clock(n),0,n)[:,None]
    a[:l]=a[:l]*np.sqrt(w)+a[-l:]*np.sqrt(1-w)
    return a[:-l]
def piano(note,vel=.67,felt=1):
    f=hz(note)
    sec=7.8 if note<64 else 5.8
    t=clock(sec)
    x=np.zeros_like(t)
    length=2.1*2**((59-note)/43)
    inj=f*rng.uniform(-.00034,.00034)
    bright=.72+.42*vel
    for k in range(1,15):
        g=1/(k**(1.31+.41*(1-vel)))
        g*=abs(np.sin(.328*k))+.13
        ff=f*k*math.sqrt(1+.000134*k*k)
        if ff>15500:break
        p=rng.uniform(.02,.25)
        unison=osc(ff,t,p)+.46*osc(ff+.094*k+inj*k+ff*.0007,t,p*2)
        if k<5:unison+=.39*osc(ff-ff*.00097,t,p*1.7)
        decay=np.exp(-t*(.67+.14*k*k**.36)/length)
        tone=unison*decay*(.58+.42*np.exp(-t*(4.7+.27*k)))
        x+=tone*(g*min(1.,(bright*2.1/k)**.49))
    x+=.08*wind(t,91,2100)*np.exp(-t*132)
    x+=.118*wind(t,47,266)*np.exp(-t*28)
    x=band(x,34,2120+vel*2400)*env(t,.0045+.012*(1-vel),1.14)
    return unit(x)
def glass(note):
    t=clock(4.7)
    f=hz(note)
    x=np.zeros_like(t)
    for k,v,l in [(1,.72,1.21),(2.003,.313,.94),(3.142,.082,.664),(5.202,.085,.51),(6.32,.041,.42)]:
        x+=(osc(f*k,t)+.61*osc(f*k+.37,t))*v*np.exp(-t/l)
    return unit(x*env(t,.038,1.2))
def bow(note,d=11,high=0,bass=False):
    freq=hz(note)
    t=clock(d)
    out=blank(d)
    for i,detune in enumerate([-.0039,.001,.0047,-.0001,-.0015,.0021]):
        u=rng.random()
        drift=walk(t,1.8)*.0009+walk(t,8)*.00045
        vib=.0027*np.sin((27+5*u)*t+u*twopi+.41*np.sin(t*2.61))*rise(t,.18,.96)
        f=freq*(1+detune+vib+drift)
        angle=(np.cumsum(f,dtype='d')*(twopi/sr)+rng.random()*twopi).astype('f')
        y=np.zeros_like(t)
        for k in range(1,min(17,int(6400/freq))):
            w=(1/k**1.39)*(.71+.29*np.cos(k*1.71))*(1+.85*np.exp(-((freq*k-761)/418)**2))
            if k==1:w=.931
            if k>3:w*=.64+.55*high
            y+=np.sin(angle*k+u*.81*k)*w
        pan=[-.91,.52,.931,-.37,-.68,.18][i]
        put(out,0,y*(.83+.13*walk(t,3.2)),1,pan*(.28 if bass else 1))
    out+=stereo(.023*wind(t,621,1694)+.016*wind(t,1200,4441))
    out=band(out,28,411+freq*(1.9+2.17*high))
    out=rmsn(out,.8)
    out=out*env(t,d*.29,d*.42)[:,None]*(.68+ .32*rise(t,.3,d*.68))[:,None]
    return out
def softbed(note,d):
    t=clock(d)
    f=hz(note)
    a=osc(f*(1+.00061*walk(t,.57)),t)
    a+=osc(2*f,t)*.329+osc(3.001*f,t)*.082
    return env(t,d*.29,d*.52)*a
def flows(sec=126):
    t=clock(sec)
    out=ocean(sec)
    out*=env(t,.68,9)[:,None]
    for start,d,a in [(1.1,7,.21),(9,7.6,.25),(16,6.2,.24),(29,6.2,.27),(39,6,.14),(45.6,5.9,.34),(61.1,9.1,.33),(69,7,.51),(86,5,.21),(97,6.2,.39),(101,10.6,.5),(110,8.4,.21)]:
        put(out,start,rush(d),a)
    for start,g in [(4.38,.36),(11.47,.27),(18.821,.23),(23.1,.37),(46.1,.17),(51.2,.29),(64.1,.46),(72.86,.21),(81,.27),(92.6,.19),(102.13,.37)]:
        put(out,start,wood(),g)
    for start,g in [(4.4,.46),(10.2,.34),(22,.29),(33,.62),(42,.61),(53,.26),(68,.61),(79,.52),(100,.67),(106,.79)]:
        x=bubbles(4.4,47,.614)
        put(out,start,x*env(clock(4.4),1.36,2.93)[:,None],g)
    for start,g in [(7.43,.34),(12,.17),(18.45,.3),(27.43,.33),(32.84,.23),(50.39,.21),(58.32,.36),(64.93,.37),(74,.55),(83.83,.2),(92.5,.36),(99.93,.43),(104,.51),(112,.29)]:
        put(out,start,subdrop(61.7 if start<40 else 53.6),g)
    for start,amp,spd in [(7,.085,.63),(21.16,.078,.97),(32.1,.091,.85),(50.39,.054,.73),(61.83,.186,.51),(78.31,.161,.82),(91.71,.038,.94),(100.72,.221,.58)]:
        s=field(9.61,14.15,spd)
        put(out,start,verb(s,near,.43),amp)
    return out
def score():
    sec=126
    t=clock(sec)
    out=flows(sec)
    print('currents',flush=True)
    ensemble=blank(sec)
    # bass line for the descent, the reply, and the final ascent
    for start,n,d,g in [(-2,38,14,.061),(7.1,35,12,.063),(14.5,31,12,.054),(20.1,33,9,.041),(26.4,38,11,.058),
                         (32,35,12,.053),(38.3,31,9,.04),(43.6,33,8,.049),(48.1,26,7,.053),
                         (56.9,35,11,.059),(62.3,31,13,.067),(69.8,38,12,.063),(75.7,33,11,.06),
                         (81.1,35,10,.047),(85.2,31,11,.048),(91,33,7,.045),(97.6,38,11,.071),
                         (101.2,31,12,.061),(106.1,35,11,.053),(111.5,33,9,.057),(115.7,38,9,.039)]:
        put(ensemble,start,softbed(n,d),g)
    strings={}
    def string(n,bright):
        key=(n,bright)
        if key not in strings:strings[key]=bow(n,10,bright)
        return strings[key]
    def chord(start,dur,g,notes,bright=False):
        for j,n in enumerate(notes):
            source=string(n,bright)
            length=min(round(dur*sr),len(source))
            x=source[:length]
            g1=g*(.936**j)
            if dur<9.6:x=x*env(clock(dur),.72,2.38)[:,None]
            put(ensemble,start+.131*j,x,g1)
    for a,d,g,notes in [
        (-1,10,.018,[50,57,64]),(4.92,9,.018,[47,54,62,64]),(10.86,10,.025,[43,50,57,62]),
        (16.6,10,.026,[45,52,57,64]),(23.2,10,.013,[50,57,64,66]),
        (28.3,10,.028,[50,54,59,66]),(33.91,10,.029,[43,50,59,62,69]),
        (39.31,10,.026,[47,54,62,66,71]),(44.41,7,.021,[45,52,59]),
        (55.82,10,.019,[47,54,62,64]),(60.7,10,.026,[43,50,57,62]),
        (65.6,10,.036,[47,54,59,62,66]),(70.61,10,.037,[50,57,64,66,69,76]),
        (75.87,10,.034,[45,52,57,64,69,71]),(80,10,.026,[47,54,62,66,71]),
        (85.41,10,.018,[43,50,57,62,69]),(90.15,7,.012,[45,52,57,64]),
        (96.63,10,.035,[50,57,64,66,69]),(101.2,10,.042,[43,50,59,62,69,74]),
        (106.1,10,.039,[47,54,62,66,73]),(111.3,9.9,.032,[45,52,59,62,64,69]),
        (115.9,9.62,.022,[50,57,62,64,66])]:
        chord(a,d,g,notes,65<a<81 or 95<a<116)
    del strings
    out+=verb(ensemble,hall,.479)
    del ensemble
    print('ensemble',flush=True)
    keys=blank(sec)
    kit={}
    def felt(start,n,g,p=None):
        if n not in kit:kit[n]=piano(n,.68 if n<71 else .5)
        pan=np.clip((n-64)*.024,-.45,.45) if p is None else p
        put(keys,start,kit[n],g,pan)
    # One incomplete four-note motif passes through every section.
    for a,n,g in [
        (1.86,62,.17),(3.15,69,.123),(6.29,64,.13),(9.95,59,.115),(12.18,54,.162),(12.376,62,.164),
        (15.65,69,.102),(17.52,71,.073),(18.6,62,.18),(19.36,57,.119),(21.65,52,.137),
        (29.12,50,.22),(29.33,57,.114),(30.21,66,.143),(31.53,69,.151),(33.72,71,.137),
        (35.11,55,.224),(35.26,62,.126),(36.72,69,.123),(37.94,76,.143),(39.6,74,.131),(41,69,.1),
        (42.17,59,.148),(42.24,66,.134),(43.56,62,.132),(45.2,64,.178),(47.65,57,.169),(50.12,50,.112),
        (59.97,59,.161),(61.63,66,.119),(63.25,69,.16),
        (65.05,55,.234),(65.18,62,.137),(66.38,69,.118),(67.97,74,.127),(69.721,71,.154),
        (72.08,57,.155),(73.84,50,.341),(73.99,62,.192),(74.27,74,.142),(75.03,69,.189),
        (76.63,76,.126),(78.38,78,.145),(79.41,76,.125),(80.69,69,.14),(82.5,64,.155),
        (84.36,59,.146),(84.63,66,.107),(86.571,62,.157),(87.37,57,.154),(89.12,64,.147),
        (91.71,62,.138),(93.2,69,.096),
        (99.96,50,.227),(100.13,57,.197),(100.31,62,.161),(101.54,69,.162),(103.11,71,.167),
        (103.98,55,.24),(104.21,62,.172),(104.63,74,.131),(105.9,78,.154),
        (107.64,76,.167),(108.81,71,.148),(109.41,66,.149),(110.65,74,.163),(111.43,69,.131),
        (112.28,59,.149),(112.41,66,.137),(113.23,62,.118),(114.66,64,.143),
        (117.06,50,.204),(117.227,57,.156),(117.515,62,.154),(119.86,74,.136),(120.49,69,.131),
        (121.83,76,.115),(123.08,78,.093)]:
        felt(a,n,g)
    for k,start in enumerate([31.37,36.17,40.97,67.91,72.71,77.51,100.93,105.73,110.53]):
        high=[81,78,74,76,83,81,86,88] if k%2==0 else [78,81,86,83,76,78,81,76]
        for j,n in enumerate(high):
            put(keys,start+j*.6+rng.uniform(-.04,.04),glass(n),.029+.014*np.sin(j*.72),(-1)**j*.71)
    out+=verb(keys,hall,.81)
    del keys,kit
    print('keys',flush=True)
    for start,d,f,amp,shape in [
      (38.93,3.19,247,.087,[(0,.76),(.31,1.33),(.66,1.06),(1,.67)]),
      (57.93,5.3,147,.34,[(0,.88),(.27,1.04),(.6,.76),(1,.39)]),
      (66.7,4.4,117,.207,[(0,.65),(.37,.91),(.78,1.19),(1,.68)]),
      (73.47,6.56,147,.354,[(0,.37),(.25,.75),(.41,1.02),(.57,1.04),(.82,.78),(1,.62)]),
      (82.42,4.47,186,.268,[(0,1.21),(.25,1.162),(.47,.723),(.75,.78),(1,.58)]),
      (90.87,3.5,189,.208,[(0,.39),(.46,.72),(.7,.81),(1,.58)]),
      (99.68,5.62,220,.319,[(0,.37),(.33,.73),(.48,1.02),(.72,1),(1,1.32)]),
      (104.63,4.31,293,.281,[(0,.827),(.33,1),(.63,1.27),(1,.97)]),
      (108.17,6.39,165,.277,[(0,1.33),(.18,1.11),(.68,.93),(1,.46)]),
      (114.81,4.32,219,.17,[(0,.73),(.31,1.03),(.47,.93),(1,.62)])]:
        put(out,start,call(d,f,shape),amp*.49)
    for st,a,b,speed,g,p in [
       (36.94,18.18,21.13,.56,.041,-.51),(51.24,6.19,8.69,.61,.056,.63),
       (57.88,18.33,21.01,.59,.213,.39),(62.2,25.15,26.91,.45,.122,.68),
       (68.63,4.31,8.63,.564,.132,-.16),(73.63,.12,4.51,.471,.265,.21),
       (81.52,27.29,31.3,.532,.171,-.21),(89.89,18.64,21.41,.51,.24,-.18),
       (99.69,4.3,8.71,.552,.261,.28),(105.51,31.26,33.91,.63,.194,-.38),
       (109.7,33.52,36.21,.728,.116,-.52),(114.31,18.41,21.26,.73,.138,.41)]:
        sample=field(a,b,speed)
        sound=blank(len(sample)/sr+4.4)
        put(sound,0,sample,g,p)
        put(sound,.19,sample,g*.27,-p)
        put(out,st,verb(sound,hall,.694))
    out*=env(t,.38,2.1)[:,None]
    return out
def loop():
    sec=62
    out=ocean(sec)
    ensemble=blank(sec)
    for i,group in enumerate([[38,50,57,64],[35,47,54,62],[31,43,50,57],[33,45,52,59],[35,47,54,62],[31,43,50,59],[33,45,52,59],[38,50,57,64]]):
        start=i*7.5-1.5
        put(ensemble,start,softbed(group[0],12),.043)
        for k,n in enumerate(group[1:]):
            put(ensemble,start+.19*k,bow(n,11),.022)
        notes=[62,69,64,66] if i%2==0 else [59,66,69,71]
        for k,n in enumerate(notes):
            if k==3 and i<6:continue
            put(ensemble,start+1.78+1.66*k,piano(n,.4),.083,(-1)**k*.41)
    out+=verb(ensemble,hall,.72)
    for a in (10,43):
        put(out,a,voice(5.8,164,[(0,.49),(.34,.91),(.63,1.11),(1,.75)],int(a>14)+1),.164)
    return seamless(out)
def postlude():
    global rng
    rng=np.random.default_rng(871534)
    sec=18
    t=clock(sec)
    out=ocean(sec)*.74
    ensemble=blank(sec)
    for at,dur,bass,notes,g in [
         (-.91,7.3,35,(54,59,62,69),.022),(3.17,5.83,31,(50,55,59,66),.034),
         (6.65,5.63,33,(52,57,62,64),.021),(9.81,6.31,31,(50,55,59,69),.031),
         (12.51,5.34,38,(50,57,62,66,76),.038)]:
        put(ensemble,at,softbed(bass,dur),.062)
        for i,n in enumerate(notes):
            put(ensemble,at+i*.16,bow(n,dur,.51 if at>9 else .2),g*(.76 if i>1 else 1))
    out+=verb(ensemble,hall,.6)
    keys=blank(sec)
    for n,a,v in [
       (47,.34,.121),(54,.59,.097),(62,1.34,.06),(69,2.14,.069),(71,2.76,.097),
       (67,3.5,.116),(50,4.21,.144),(57,4.31,.071),(74,4.55,.103),(79,5.29,.093),
       (78,6.49,.092),(74,7.08,.13),(69,7.86,.086),(64,8.33,.089),
       (45,9.73,.123),(52,10.11,.091),(62,10.23,.113),(67,10.97,.109),(69,11.38,.128),
       (71,11.78,.127),(78,12.17,.122),(74,12.89,.181),(50,13.47,.174),
       (57,13.61,.127),(66,14.33,.114),(64,15.11,.114),(62,15.91,.139)]:
        put(keys,a,piano(n,.51),v,rng.uniform(-.41,.49))
    for j,(a,n) in enumerate([(4.43,86),(5.24,91),(6.46,90),(10.43,79),(11.34,83),(12.11,88),(12.91,86),(16.02,74)]):
        put(keys,a,glass(n),.036,(-1)**j*.65)
    out+=verb(keys,hall,.72)
    put(out,.34,rush(4.52),.197)
    put(out,7.97,rush(5.19),.304)
    put(out,12.16,subdrop(59),.183)
    put(out,10.67,bubbles(4.8,38,.79),.4)
    return finish(out*env(t,.43,1.51)[:,None])
def finish(x,peak=.93):
    x=band(x,25,17200)
    return (np.tanh(x*1.31)*peak).astype('f')
def export(name,x,f):
    x=stereo(x)
    p=float(abs(x).max())
    print('%-14s %7.2fs peak %6.2f dB RMS %6.2f dB'%(name,len(x)/sr,db(p),db(rms(x))),flush=True)
    data=(np.clip(x,-.9999,.9999)*32767).round().astype('<i2').tobytes()
    f.write(struct.pack('16sI',name.encode(),len(x)))
    f.write(data)
    with wave.open(str(build/(name+'.wav')),'wb') as w:
        w.setparams((2,2,sr,len(x),'NONE',''))
        w.writeframes(data)
if __name__=='__main__':
    stamp=time.time()
    if '--postlude' in sys.argv:
        data=(build/'sound.pack').read_bytes()
        i=0
        for _ in range(22):
            i+=20+4*struct.unpack_from('<I',data,i+16)[0]
        with (build/'sound.tmp').open('wb') as f:
            f.write(data[:i])
            export('letter',postlude(),f)
        (build/'sound.tmp').replace(build/'sound.pack')
        raise SystemExit(0)
    with (build/'sound.tmp').open('wb') as f:
        for i,note in enumerate([62,64,66,69,71,74,76]):
            export('tap'+str(i),pong(hz(note)),f)
            export('back'+str(i),click_pitch(note),f)
        export('whale',voice(4.37,156,[(0,.46),(.29,.88),(.52,1.08),(.83,.92),(1,.58)],0),f)
        export('young',voice(2.71,272,[(0,.87),(.19,1.23),(.56,1.12),(.79,1.34),(1,1)],3),f)
        export('press',wood(),f)
        export('dive',subdrop(),f)
        export('wave',rush(),f)
        export('sea',seamless(ocean(18)),f)
        export('loop',finish(loop()),f)
        export('score',finish(score()),f)
        export('letter',postlude(),f)
    (build/'sound.tmp').replace(build/'sound.pack')
    print('Complete in %.1f s'%(time.time()-stamp))
