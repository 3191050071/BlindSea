#pragma once
#include "base.h"
#include "director.h"
#include <map>
namespace sound {
constexpr int rate=48000;
struct Clip {
 const int16_t* data=nullptr;int frames=0;
};
struct Pulse{
 string id;float volume=1,pan=0,delay=0;
 int site=-1;
 V source{};
};
class Bank{
 std::map<string,Clip> clips;
 public:
 void init(){
    auto memory=resource(200);
    auto* ptr=(const uint8_t*)memory.data;auto* end=ptr+memory.size;
    while(end-ptr>=20){
      uint size=0;
      memcpy(&size,ptr+16,4);
      if(size>rate*240||ptr+20+size_t(size)*4>end)throw std::runtime_error("Damaged sound bank");
      clips.emplace(string((const char*)ptr,strnlen((const char*)ptr,16)),Clip{(const int16_t*)(ptr+20),(int)size});
      ptr+=20+size_t(size)*4;
    }
    if(clips.size()!=23)throw std::runtime_error("Incomplete sound bank");
 }
 Clip get(const string& id)const{
    auto i=clips.find(id);return i==clips.end()?Clip{}:i->second;
 }
};
inline float soft(float v){
 float t=abs(v);if(t<.72f)return v;
 return copysignf(.72f+.26f*tanhf((t-.72f)/.26f),v);
}
inline int16_t compress(float v){return (int16_t)lrintf(32766*soft(v));}
struct Voice{
 Clip clip;int pos=0;float l=0,r=0;bool loop=false;float amp=1,target=1;float slew=.00042f;
 // The camera is the listener in free navigation. A slight fractional
 // delay and correlated gain change move the onset across the stereo pair.
 int site=-1;
 V source{};
 float amplitude=1,aimL=0,aimR=0,aimLag=0,lag=0;
 bool following=false;
 void place(const Camera& c,int scene){
    if(site<0||site!=scene||ended())return;
    V delta=source-c.eye;
    float side=dot(unit(delta),c.right());
    float turn=tanhf(2.12f*side);
    float pan=.76f*turn;
    float gain=amplitude*clamp(1.19f/sqrtf(1.f+len(delta)/142.f),.57f,1.11f);
    aimL=gain*sqrtf(1-pan);
    aimR=gain*sqrtf(1+pan);
    aimLag=turn*18.8f;
    if(!following||pos<0){l=aimL;r=aimR;lag=aimLag;}
    following=true;
 }
 void step(float* buf,int n){
    if(!clip.frames)return;
    for(int i=0;i<n;i++){
       if(pos>=clip.frames){if(loop)pos=0;else break;}
       amp+=clamp(target-amp,-slew,slew);
       if(amp<=0&&target<=0)break;
       if(pos>=0&&following){
          constexpr float follow=.00112f;
          l+=(aimL-l)*follow;r+=(aimR-r)*follow;lag+=(aimLag-lag)*follow;
          float shift=abs(lag);
          int whole=int(shift);
          float f=shift-whole;
          auto ear=[&](int channel,bool delayed){
             if(!delayed)return float(clip.data[2*pos+channel]);
             int k=pos-whole;
             float a=k>=0?float(clip.data[k*2+channel]):0.f;
             float b=k>0?float(clip.data[k*2+channel-2]):0.f;
             return a+(b-a)*f;
          };
          buf[i*2]+=ear(0,lag>0)*(l/32768.f)*amp;
          buf[i*2+1]+=ear(1,lag<0)*(r/32768.f)*amp;
       }else if(pos>=0){
          buf[i*2]+=clip.data[pos*2]*(l/32768.f)*amp;
          buf[i*2+1]+=clip.data[pos*2+1]*(r/32768.f)*amp;
       }
       ++pos;
    }
 }
 bool ended()const{return !clip.frames||(!loop&&pos>=clip.frames)||(target<=0&&amp<=0);}
};
inline Voice cue(const Bank& b,const Pulse& a){
 float base=a.volume;
 Voice v{b.get(a.id),-int(lround(a.delay*rate)),base*sqrtf(1-a.pan),base*sqrtf(1+a.pan)};
 v.site=a.site;v.source=a.source;v.amplitude=base;
 return v;
}
inline void writeWave(fs::path filename,const Bank& b,const vector<Pulse>& list,float duration){
 vector<Voice> v;
 for(const auto& p:list)v.push_back(cue(b,p));
 int count=int(lround(duration*rate));
 std::ofstream f(filename,std::ios::binary);
 auto word=[&](int value,int len=4){f.write((char*)&value,len);};
 f<<"RIFF";word(count*4+36);f<<"WAVEfmt ";word(16);word(1,2);word(2,2);word(rate);word(rate*4);word(4,2);word(16,2);f<<"data";word(count*4);
 for(int j=0;j<count;j+=1024){
    int n=min(1024,count-j);float mix[2048]={};int16_t out[2048];
    for(auto& voice:v)voice.step(mix,n);
    for(int i=0;i<n*2;i++){
       float gain=ease(float(count),float(count-rate*.48f),float(j+i/2));
       out[i]=compress(mix[i]*gain);
    }
    f.write((char*)out,n*4);
 }
 if(!f)throw std::runtime_error("Could not save audio");
}
inline vector<Pulse> movieMix(const film::Phrase& p){
 vector<Pulse> out={{"score",1,0,0}};
 for(auto c:film::score(p))out.push_back({c.sound(),c.gain,c.pan(),c.t});
 return out;
}
// Six interleaved stereo buffers. The worker has no access to the scene.
class Device{
 static constexpr int packet=384,npack=6;
 struct Buffer {WAVEHDR hdr{};array<int16_t,2*packet> samples{};};
 array<Buffer,npack> storage;
 HANDLE wake=nullptr;
 HWAVEOUT dev=nullptr;
 std::atomic<bool> stop{false};
 std::thread worker;
 std::mutex lock;
 vector<Voice> voices;
 Voice bed,texture;
 float lastGain=0;
 int bedId=0;
 Camera listener;int site=-1;
 void mix(int16_t* samples){
    std::lock_guard g(lock);
    if(paused&&lastGain<.0001f){std::fill_n(samples,packet*2,int16_t(0));return;}
    float bus[packet*2]={};
    bed.step(bus,packet);texture.step(bus,packet);
    for(auto& v:voices)v.step(bus,packet);
    std::erase_if(voices,[](const Voice& v){return v.ended();});
    float aim=paused?0.f:volume;
    for(int i=0;i<packet;i++){
       lastGain+=clamp(aim-lastGain,-.0012f,.0012f);
       samples[i*2]=compress(bus[i*2]*lastGain);
       samples[i*2+1]=compress(bus[i*2+1]*lastGain);
    }
 }
 void run(){
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);
    int j=0;
    while(!stop){
       auto& b=storage[j];
       if((b.hdr.dwFlags&WHDR_INQUEUE)==0){
          mix(b.samples.data());waveOutWrite(dev,&b.hdr,sizeof(WAVEHDR));j=(j+1)%npack;
       }else WaitForSingleObject(wake,30);
    }
 }
 bool paused=false;float volume=0;
 public:
 Bank bank;
 void init(bool live){
    bank.init();if(!live)return;
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,rate,rate*4,4,16,0};
    if(waveOutOpen(&dev,WAVE_MAPPER,&fmt,(DWORD_PTR)wake,0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){dev=nullptr;return;}
    for(auto& b:storage){
       b.hdr.lpData=(LPSTR)b.samples.data();b.hdr.dwBufferLength=packet*4;
       if(waveOutPrepareHeader(dev,&b.hdr,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){close();return;}
    }
    texture=cue(bank,{"sea",.74f});texture.loop=true;texture.amp=.01f;
    worker=std::thread([this]{run();});
 }
 void close(){
    stop=true;if(wake)SetEvent(wake);
    if(worker.joinable())worker.join();
    if(dev){waveOutReset(dev);for(auto& b:storage)if(b.hdr.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(dev,&b.hdr,sizeof(WAVEHDR));waveOutClose(dev);dev=nullptr;}
    if(wake){CloseHandle(wake);wake=nullptr;}
 }
 ~Device(){close();}
 bool available()const{return dev!=nullptr;}
 void play(Pulse p){
    if(!dev)return;
    std::lock_guard g(lock);
    if(voices.size()<70){
       auto note=cue(bank,p);
       if(note.site>=0)note.place(listener,site);
       voices.push_back(note);
    }
 }
 void listen(const Camera& cam,int where){
    if(!dev)return;
    std::lock_guard g(lock);
    listener=cam;site=where;
    for(auto& v:voices)if(v.site>=0)v.place(cam,site);
 }
 void fire(film::Cue e){play({e.sound(),e.gain,e.pan()});}
 void scene(int id,float place=0){
    if(!dev)return;
    std::lock_guard g(lock);
    for(auto& v:voices)if(!v.ended()){v.target=0;v.slew=.00012f;}
    if(!bed.ended()){bed.target=0;bed.slew=.00008f;voices.push_back(bed);}
    bedId=id;
    bed=cue(bank,{id==1?"score":id==3?"letter":"loop",id==1?1.f:id==3?.94f:(id==0?.81f:.71f)});
    bed.pos=int(place*rate)%bed.clip.frames;bed.loop=id!=1&&id!=3;bed.amp=.0001f;bed.slew=.00014f;
 }
 void update(float vol,bool hold,float time,bool waiting){
    if(!dev)return;
    std::lock_guard g(lock);
    volume=vol;paused=hold;
    if(bedId==1){
       texture.target=waiting?1.f:0.f;texture.slew=.000085f;
       bed.target=waiting?0:1;
       bed.slew=.00016f;
       int desired=int((time+.043f)*rate);
       if(!waiting&&(abs(desired-bed.pos)>rate*.14f||(bed.amp<.002f&&desired>0))){
           bed.pos=desired;bed.amp=.001f;
       }
    }else texture.target=bedId==3?0.f:.18f;
 }
};
}
