#pragma once
#include "interface.h"
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <codecapi.h>
#include <mferror.h>
#include <propvarutil.h>
#pragma comment(lib,"mfplat.lib")
#pragma comment(lib,"mfreadwrite.lib")
#pragma comment(lib,"mfuuid.lib")
#pragma comment(lib,"propsys.lib")
#pragma comment(lib,"oleaut32.lib")

namespace movie{
constexpr int hz=10'000'000;
inline fs::path newFile(REFKNOWNFOLDERID type,const wstring& stem,const wstring& ext){
 PWSTR ptr=nullptr;
 fs::path dir;
 if(SUCCEEDED(SHGetKnownFolderPath(type,KF_FLAG_CREATE,nullptr,&ptr))){
    dir=fs::path(ptr)/L"BlindSea";CoTaskMemFree(ptr);
 }else dir=fs::current_path()/L"BlindSea Captures";
 fs::create_directories(dir);
 SYSTEMTIME st;GetLocalTime(&st);
 wstring name=stem+std::format(L"_{:04}{:02}{:02}_{:02}{:02}{:02}",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond);
 fs::path p=dir/(name+ext);
 for(int i=1;fs::exists(p);i++)p=dir/(name+L"_"+std::to_wstring(i)+ext);
 return p;
}
struct Encoder{
 ComPtr<IMFSinkWriter> writer;
 DWORD video=0,audio=0;
 int width=0,height=0,fps=0;
 bool mf=false;
 ~Encoder(){
    writer.Reset();
    if(mf)MFShutdown();
 }
 void open(const fs::path& file,int w,int h,int rate){
    width=w;height=h;fps=rate;
    check(MFStartup(MF_VERSION),"Windows Media Foundation");mf=true;
    ComPtr<IMFAttributes> opts;
    check(MFCreateAttributes(&opts,4));
    opts->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS,TRUE);
    opts->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING,TRUE);
    opts->SetGUID(MF_TRANSCODE_CONTAINERTYPE,MFTranscodeContainerType_MPEG4);
    check(MFCreateSinkWriterFromURL(file.c_str(),nullptr,opts.Get(),&writer),"Video writer");
    auto type=[](GUID kind,GUID codec){
       ComPtr<IMFMediaType> m;check(MFCreateMediaType(&m));m->SetGUID(MF_MT_MAJOR_TYPE,kind);m->SetGUID(MF_MT_SUBTYPE,codec);return m;
    };
    auto resolution=[&](IMFMediaType* m){
       m->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive);
       check(MFSetAttributeSize(m,MF_MT_FRAME_SIZE,w,h));
       check(MFSetAttributeRatio(m,MF_MT_FRAME_RATE,rate,1));
       check(MFSetAttributeRatio(m,MF_MT_PIXEL_ASPECT_RATIO,1,1));
    };
    auto target=type(MFMediaType_Video,MFVideoFormat_H264);
    resolution(target.Get());
    target->SetUINT32(MF_MT_AVG_BITRATE,w>=1920?16900000:9140000);
    target->SetUINT32(MF_MT_MPEG2_PROFILE,eAVEncH264VProfile_High);
    check(writer->AddStream(target.Get(),&video),"Video track");
    auto at=type(MFMediaType_Audio,MFAudioFormat_AAC);
    at->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2);
    at->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,sound::rate);
    at->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16);
    at->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,24000);
    check(writer->AddStream(at.Get(),&audio),"AAC");
    auto input=type(MFMediaType_Video,MFVideoFormat_RGB32);
    resolution(input.Get());
    check(writer->SetInputMediaType(video,input.Get(),nullptr),"ARGB32");
    auto source=type(MFMediaType_Audio,MFAudioFormat_PCM);
    source->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16);
    source->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,sound::rate);
    source->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2);
    source->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,4);
    source->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,sound::rate*4);
    check(writer->SetInputMediaType(audio,source.Get(),nullptr),"Stereo PCM");
    check(writer->BeginWriting(),"Start MP4");
 }
 void putFrame(int j,const uint8_t* pixels,const void* pcm,int n){
    auto timestamp=[&](int i){return (int64_t(i)*hz)/fps;};
    auto push=[&](bool isVideo,DWORD track,const void* data,int size){
       ComPtr<IMFMediaBuffer> mem;check(MFCreateMemoryBuffer(size,&mem));
       BYTE* ptr=nullptr;check(mem->Lock(&ptr,nullptr,nullptr));
       if(isVideo){
          const uint8_t* source=(const uint8_t*)data;
          for(int y=0;y<height;y++)memcpy(ptr+y*width*4,source+(height-1-y)*width*4,width*4);
       }else memcpy(ptr,data,size);
       mem->Unlock();mem->SetCurrentLength(size);
       ComPtr<IMFSample> sample;check(MFCreateSample(&sample));check(sample->AddBuffer(mem.Get()));
       sample->SetSampleTime(timestamp(j));sample->SetSampleDuration(timestamp(j+1)-timestamp(j));
       check(writer->WriteSample(track,sample.Get()),"Encode");
    };
    push(true,video,pixels,width*height*4);push(false,audio,pcm,n*4);
 }
 void finish(){check(writer->Finalize(),"Finish MP4");writer.Reset();}
};
struct Photo{
 std::thread worker;
 std::atomic<bool> done{true};
 fs::path dest;
 string error;
 bool pending=false;
 ~Photo(){if(worker.joinable())worker.join();}
 bool shoot(const Scene& frame,float aspect,fs::path debugDest={}){
    if(!done)return false;
    if(worker.joinable())worker.join();
    done=false;pending=true;error.clear();
    worker=std::thread([this,frame,aspect,debugDest]{
       CoInitializeEx(nullptr,COINIT_MULTITHREADED);
       try{
          dest=!debugDest.empty()?debugDest:newFile(FOLDERID_Pictures,L"盲海",L".png");
          int width=3840,h=clamp(int(3840/aspect+.5f),1080,2880);
          Renderer high;high.init(nullptr,width,h);high.load();
          high.integrate(4,[&](float){return frame;});
          high.save(dest);
       }catch(std::exception& e){error=e.what();}
       CoUninitialize();done=true;
    });
    return true;
 }
};
struct Export{
 std::atomic<int> frame{-1};
 std::atomic<bool> stop{false},done{false};
 fs::path dest;
 string error;
 std::thread worker;
 int total=0;
 ~Export(){cancel();join();}
 void cancel(){stop=true;}
 void join(){if(worker.joinable())worker.join();}
 void render(const film::Phrase& p,fs::path path,int w=1920,int h=1080,int fps=30,float length=film::duration,float start=0,const Reel* custom=nullptr,const mail::Letter* letter=nullptr){
    fs::path tmp=path.parent_path()/(path.stem().wstring()+L".partial.mp4");
    if(fs::exists(tmp)||fs::exists(path)){error="Output already exists";done=true;return;}
    try{
       Encoder enc;enc.open(tmp,w,h,fps);
       Renderer g;g.init(nullptr,w,h);g.load();
       UI ui;ui.setup(g);
       Dive d;d.start(Mode::Movie);d.phrase=p;
       const auto list=film::score(p);
       sound::Bank b;b.init();vector<sound::Voice> voices;
       if(custom||letter){
          if(custom){
             auto music=sound::cue(b,{"loop",.71f});music.loop=true;voices.push_back(music);
             auto texture=sound::cue(b,{"sea",.135f});texture.loop=true;voices.push_back(texture);
          }else voices.push_back(sound::cue(b,{"letter",.94f}));
          if(custom)for(auto& q:custom->sounds)voices.push_back(sound::cue(b,q));
          if(letter)for(auto& q:letter->tones)voices.push_back(sound::cue(b,q));
       }else for(auto a:sound::movieMix(p))voices.push_back(sound::cue(b,a));
       for(auto& v:voices){v.pos+=int(start*sound::rate);if(v.loop&&v.clip.frames>0)v.pos%=v.clip.frames;}
       const int n=sound::rate/fps;
       vector<float> mix(2*n);vector<int16_t> samples(2*n);
       vector<uint8_t> pix;
       int count=int(lround(length*fps));
       for(int j=0;j<count&&!stop;j++){
          float t=start+j/float(fps);
          d.time=d.sim=d.clock=d.elapsed=t;
          g.integrate(2,[&](float sub){
             float when=t+sub*.37f/fps;
             if(letter)return letter->frame(when);
             if(custom){
                auto frame=custom->at(when);
                float pad=min(.39f,length*.13f);
                frame.fade*=ease(start,start+pad,when)*ease(start+length,start+length-pad,when);
                return frame;
             }
             auto c=film::direct(when,list);
             auto master=film::frame(t,t);
             return len2(master.cam.eye-c.cam.eye)<2.1f?c:film::direct(t,list);
          });
          if(!custom&&!letter)ui.draw(d,false,true);
          g.copyPixels(pix);
          std::fill(mix.begin(),mix.end(),0.f);
          if(custom){
             int site=-1;auto ear=custom->at(t,&site);
             for(auto& v:voices)if(v.site>=0)v.place(ear.cam,site);
          }
          for(auto& v:voices)v.step(mix.data(),n);
          for(int k=0;k<2*n;k++){
             float at=t+float(k/2)/sound::rate;
             float pad=min(.5f,length*.2f);
             float fade=custom||letter?ease(start,start+pad,at)*ease(start+length,start+length-(letter?1.31f:pad),at):ease(film::duration,film::duration-.48f,at);
             samples[k]=sound::compress(mix[k]*fade);
          }
          enc.putFrame(j,pix.data(),samples.data(),n);frame=j+1;
       }
       if(!stop)enc.finish();
    }catch(std::exception& e){error=e.what();}
    std::error_code ec;
    if(!stop&&error.empty()){fs::rename(tmp,path,ec);if(ec)error=ec.message();}
    if(stop||!error.empty())fs::remove(tmp,ec);
    done=true;
 }
 void launchLetter(const mail::Letter& letter){
    join();stop=false;done=false;frame=0;error.clear();
    dest=newFile(FOLDERID_Videos,L"给海的信",L".mp4");total=int(mail::duration*30);
    worker=std::thread([this,letter]{
       CoInitializeEx(nullptr,COINIT_MULTITHREADED);
       render({},dest,1920,1080,30,mail::duration,0,nullptr,&letter);
       CoUninitialize();
    });
 }
 void launchReel(const Reel& personal){
    join();stop=false;done=false;frame=0;error.clear();
    dest=newFile(FOLDERID_Videos,L"盲海_潜航",L".mp4");total=int(lround(personal.length()*30));
    worker=std::thread([this,personal]{
       CoInitializeEx(nullptr,COINIT_MULTITHREADED);
       render({},dest,1920,1080,30,personal.length(),personal.begin(),&personal);
       CoUninitialize();
    });
 }
 void launch(const film::Phrase& p){
    join();stop=false;done=false;frame=0;error.clear();
    dest=newFile(FOLDERID_Videos,L"第四声",L".mp4");total=int(film::duration*30);
    worker=std::thread([this,p]{CoInitializeEx(nullptr,COINIT_MULTITHREADED);render(p,dest);CoUninitialize();});
 }
};
}
