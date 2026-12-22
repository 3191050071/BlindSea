#pragma once
#include "desktop.h"
namespace proof {
inline void require(bool v,const string& message){if(!v)throw std::runtime_error(message);}
inline void test(std::ofstream& log,HINSTANCE inst,bool snapshot){
 double start=seconds();
 App app;app.smoke=true;app.quiet=false;
 app.open(inst,true);
 auto& d=app.d;
 d.muted=true;
 log<<"Direct3D "<<utf8(app.g.gpuName)<<"   geometry "<<app.g.tris<<"   sound "<<app.audio.available()<<std::endl;
 // Compare both channels at a fixed world point with the listener looking
 // from each side, and once across a continuous camera turn.
 auto balance=[&](sound::Voice& v){
    vector<float> pcm(4800*2);
    v.step(pcm.data(),4800);double l=0,r=0;
    for(int j=0;j<4800;j++){l+=sq(pcm[2*j]);r+=sq(pcm[2*j+1]);}
    return 10*log10((r+1.e-12)/(l+1.e-12));
 };
 Camera south{{0,0,-8},{0,0,0}},north{{0,0,8},{0,0,0}};
 auto left=sound::cue(app.audio.bank,{"tap2",.52f,0,0,3,{5,0,0}});
 auto right=left;right.place(south,3);left.place(north,3);
 double firstR=balance(right),firstL=balance(left);
 right.place(north,3);balance(right);
 double change=balance(right);
 log<<"Stereo R/L dB south "<<firstR<<" north "<<firstL<<" turned "<<change<<std::endl;
 require(firstR>3.f&&firstL<-3.f&&change<-2.f,"Spatial audio");
 auto tick=[&](float dt){d.step(dt);};
 auto draw=[&](const char* name){
    app.paint();
    if(snapshot)app.g.save(fs::path(L"checks")/(string(name)+".png"));
 };
 auto key=[&](uint v){SendMessageW(app.window,WM_KEYDOWN,v,1);SendMessageW(app.window,WM_KEYUP,v,1);};
 for(int j=0;j<16;j++)tick(.1f);draw("title");
 key(VK_F1);require(d.help,"F1");draw("manual");key(VK_ESCAPE);
 key(VK_SPACE);require(d.mode==Mode::Story,"Start");
 auto gate=[&](int next){
   int guard=0;
   while(d.waiting<0&&d.mode==Mode::Story&&guard++<14000)tick(.016667f);
   require(d.waiting==next,"Missing cue "+std::to_string(next));
   log<<"Gate "<<next<<" t="<<d.time<<" sim="<<d.sim<<std::endl;
   for(int j=0;j<9;j++)tick(.1f);
 };
 gate(0);draw("gate1");
 key(VK_ESCAPE);require(d.paused,"Pause");float old=d.sim;tick(.1f);require(d.sim==old,"Time advanced");
 key(VK_ESCAPE);key(VK_SPACE);
 gate(1);draw("gate2");
 auto click=[&](int x,int y){
    SendMessageW(app.window,WM_MOUSEMOVE,0,MAKELPARAM(x,y));
    SendMessageW(app.window,WM_LBUTTONDOWN,1,MAKELPARAM(x,y));
    SendMessageW(app.window,WM_LBUTTONUP,0,MAKELPARAM(x,y));
 };
 click(630,300);
 for(int j=0;j<5;j++)tick(.051f);
 key('2');
 for(int j=0;j<21;j++)tick(.061f);
 key('7');
 require(d.waiting<0&&d.picked==3,"Input not registered");
 require(abs(d.phrase.offset[1]-.255)<.001&&abs(d.phrase.offset[2]-1.536)<.001,"Timing");
 require(d.phrase.note[1]==1&&d.phrase.note[2]==6,"Tone");
 while(d.time<59.62f)tick(1.f/60);
 int n=0;float first=-1;
 for(auto& m:d.marks)if(m.gold){
    if(first<0)first=m.t;
    log<<"Gold "<<m.note<<" dt="<<m.t-first<<std::endl;
    if(n<3){require(d.phrase.note[n]==m.note,"Wrong playback key");require(abs(m.t-first-d.phrase.offset[n])<.00072,"Wrong playback timing");}
    n++;
 }
 require(n==4,"Expecting a fourth note");
 draw("reply");gate(2);key('1');gate(3);draw("gate4");key(VK_SPACE);
 for(int i=0;i<430;i++)tick(.074f);require(d.mode==Mode::End,"End card");
 draw("end");
 // Simulate pen input via the real hidden window, then return to this exact ending.
 key('L');require(d.writing()&&d.returnTo==Mode::End,"Open letter");for(int j=0;j<14;j++)tick(.07f);
 draw("blank");
 auto stroke=[&](std::initializer_list<POINT> pts){
     int i=0;auto first=*pts.begin(),last=*(pts.end()-1);
     SendMessageW(app.window,WM_LBUTTONDOWN,1,MAKELPARAM(first.x,first.y));
     for(auto& a:pts)SendMessageW(app.window,WM_MOUSEMOVE,1,MAKELPARAM(a.x,a.y));
     SendMessageW(app.window,WM_LBUTTONUP,0,MAKELPARAM(last.x,last.y));
 };
 stroke({{420,337},{450,304},{527,276},{623,298},{700,362},{762,376},{814,343}});
 stroke({{410,350},{438,328},{491,301},{560,302},{606,328},{663,374},{735,402},{833,376}});
 click(718,253);require(d.draft.paths.size()==3,"Stroke input");
 key('Z');require(d.draft.paths.size()==2,"Undo");draw("drawn");
 key(VK_RETURN);require(d.watching()&&d.letter.ink,"Send a letter");
 require(d.letter.phrase.note[1]==1&&abs(d.letter.phrase.offset[2]-1.536f)<.001f,"Letter score");
 for(int j=0;j<65;j++)tick(.1f);
 key(VK_SPACE);float pauseTime=d.postTimer;tick(.1f);require(d.paused&&pauseTime==d.postTimer,"Letter pause");
 draw("letters");
 if(snapshot){
    key('P');app.paint();
    if(app.photo.worker.joinable())app.photo.worker.join();
    require(app.photo.done&&app.photo.error.empty()&&!app.photo.dest.empty()&&fs::file_size(app.photo.dest)>200000,"Photo export");
    log<<"4K photo bytes "<<fs::file_size(app.photo.dest)<<std::endl;
 }
 key(VK_SPACE);
 for(int j=0;j<121;j++)tick(.1f);
 require(d.phase==mail::Delivered&&d.letter.ink,"Letter end");draw("received");
 key('G');require(d.seal,"Letter export key");d.seal=false;
 key(VK_ESCAPE);key(VK_DELETE);require(d.draft.count==0,"Clear");
 key('X');require(d.draft.count>120,"Sample");key(VK_ESCAPE);
 require(d.mode==Mode::End&&d.showSong,"Return from letter");
 key('R');require(d.mode==Mode::Movie&&d.phrase.note[1]==1,"Replay");
 for(int j=0;j<1600;j++)tick(.084f);
 require(d.mode==Mode::End,"Replay ended");key('F');require(d.mode==Mode::Swim,"Free mode");
 for(int j=0;j<sites;j++){
    require(d.site==j,"Site mismatch");
    for(int i=0;i<37;i++)tick(.032f);
    draw(("site"+std::to_string(j)).c_str());
    key(VK_TAB);
 }
 for(int j=0;j<3;j++){key('2'+j);tick(.086f);tick(.12f);}
 for(int j=0;j<65;j++)tick(.07f);
 require(std::count_if(d.marks.begin(),d.marks.end(),[](auto m){return m.gold;})==4,"Free response");
 key('B');for(int j=0;j<20;j++)tick(.1f);
 key(VK_SPACE);for(int j=0;j<6;j++)tick(.1f);
 key('T');float before=d.sim;
 auto p=d.scene().cam.eye;
 SendMessageW(app.window,WM_LBUTTONDOWN,1,MAKELPARAM(600,320));
 SendMessageW(app.window,WM_MOUSEMOVE,1,MAKELPARAM(749,388));
 SendMessageW(app.window,WM_LBUTTONUP,0,MAKELPARAM(749,388));
 for(int j=0;j<20;j++)tick(.086f);
 require(d.sim==before&&len(p-d.scene().cam.eye)>5,"Frozen orbit");
 draw("freeze");key(VK_LEFT);
 require(abs(d.scene().t-(d.sim-.025f))<.0002f,"Rewind step");
 d.seek(.48f);
 require(abs(d.scene().t-(d.sim-.48f))<.0002f,"Rewind");
 draw("slice");key('T');
 V oldPos=d.position();
 SendMessageW(app.window,WM_KEYDOWN,'W',1);
 for(int j=0;j<20;j++)tick(.099f);
 SendMessageW(app.window,WM_KEYUP,'W',1);
 require(len(oldPos-d.position())>4,"Navigation");
 key('G');require(d.record,"Capture history");d.record=false;
 require(app.g.boundaries.faces.size()>5000,"Spatial index");
 for(int j=0;j<sites;j++){
    Dive orbit;orbit.boundaries=&app.g.boundaries;orbit.start(Mode::Swim);orbit.location(j);
    orbit.autoRotate=true;orbit.keys['D']=orbit.keys[VK_SHIFT]=true;
    for(int i=0;i<750;i++){
       orbit.step(.032f);auto shot=orbit.scene();
       require(std::isfinite(shot.cam.eye.z)&&len2(shot.cam.eye-shot.cam.at)>1,"Orbit failure");
       require(len(shot.sub.p)<400,"Navigation out of bounds");
    }
 }
 log<<"Tested six extended orbits with "<<app.g.boundaries.faces.size()<<" collision faces"<<std::endl;
 key('H');draw("nohud");key('H');key(VK_ESCAPE);draw("pause");key(VK_BACK);
 require(d.mode==Mode::Title,"Home");
 key('V');require(d.mode==Mode::Movie,"Movie");
 for(int j=0;j<18;j++)tick(.1f);key(VK_SPACE);require(d.paused,"Movie pause");key(VK_SPACE);require(!d.paused,"Movie resume");
 app.resize=true;app.cw=1024;app.ch=640;draw("resize");
 app.audio.close();app.ui.release();DestroyWindow(app.window);
 log<<"PASS full interactive, handwritten letters, replay, six scenes, frozen orbit, captures, response, controls, resize   "<<seconds()-start<<" s"<<std::endl;
}
// A wall-clock run, including real hidden-window rendering and waveOut buffers.
// Only input is scripted. No OS volume or cursor changes are made here.
inline void continuous(std::ofstream& log,HINSTANCE inst){
    App app;app.smoke=true;app.open(inst,true);auto& d=app.d;
    d.muted=true;app.cw=1920;app.ch=1080;app.resize=true;app.paint();
    auto key=[&](int k){SendMessageW(app.window,WM_KEYDOWN,k,1);SendMessageW(app.window,WM_KEYUP,k,1);};
    key(VK_SPACE);
    log<<utf8(app.g.gpuName)<<"  "<<app.g.W<<"x"<<app.g.H<<"  muted audio device "<<app.audio.available()<<std::endl;
    int seen=-1,cues=0;
    FramePacer pacer;
    double start=seconds(),last=start,when=start,next=start;
    std::vector<float> samples;
    bool heard=false;
    while(d.mode!=Mode::End&&seconds()-start<180){
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        double now=seconds();float dt=float(now-last);last=now;d.step(dt);
        if(d.waiting>=0){
           if(seen!=d.waiting){seen=d.waiting;log<<"gate "<<seen<<" film "<<d.time<<" wall "<<now-start<<std::endl;}
           if(seen!=1&&d.waited>.62f)key(VK_SPACE);
           else if(seen==1){
              if(cues==0&&d.waited>.41f){key('2');cues++;}
              if(cues==1&&d.waited>.71f){key('5');cues++;}
              if(cues==2&&d.waited>2.19f){key('7');cues++;}
           }
        }
        if(!heard&&d.time>=59.95f){
           int n=0;float t0=0;
           for(auto& p:d.marks)if(p.gold){
              if(!n)t0=p.t;
              if(n<3){require(p.note==d.phrase.note[n]&&abs(p.t-t0-d.phrase.offset[n])<.001f,"Live response");}
              log<<"note "<<p.note<<" at "<<p.t-t0<<std::endl;n++;
           }
           require(n==4,"Missing note");heard=true;
        }
        double before=seconds();app.paint();samples.push_back(float(seconds()-before)*1000.f);
        if(now-when>15){log<<"progress "<<d.time<<" s, frames "<<samples.size()<<std::endl;when=now;}
        next+=1./60;
        if(next<now-.2)next=now;
        pacer.until(next,false);
    }
    auto total=seconds()-start;
    std::sort(samples.begin(),samples.end());
    auto ms=[&](float k){return samples[size_t(k*(samples.size()-1))];};
    log<<"Elapsed "<<total<<" s, frames "<<samples.size()<<", paint/submit (ms) median "<<ms(.5f)<<" p95 "<<ms(.95f)<<" p99 "<<ms(.99f)<<" max "<<samples.back()<<std::endl;
    app.audio.close();app.ui.release();DestroyWindow(app.window);
    require(d.mode==Mode::End&&heard&&seen==3&&cues==3,"Incomplete run");
    log<<"PASS real time hidden window"<<std::endl;
}
inline void stream(uint8_t* bytes,DWORD count){
 auto h=GetStdHandle(STD_OUTPUT_HANDLE);
 while(count){
    DWORD n=0;if(!WriteFile(h,bytes,count,&n,nullptr)||n==0)throw std::runtime_error("Stream closed");
    count-=n;bytes+=n;
 }
}
inline int run(HINSTANCE h,int ac,wchar_t** av,std::ofstream& log){
 auto arg=[&](int i,const wchar_t* otherwise=L""){return i<ac?av[i]:otherwise;};
 wstring cmd=arg(1);
 if(cmd==L"--playtest"){continuous(log,h);return 0;}
 if(cmd==L"--selftest"||cmd==L"--snapshot"){
     test(log,h,cmd==L"--snapshot");return 0;
 }
 film::Phrase p;
 if(cmd==L"--greeting-score"){
    mail::Draft sketch;homecoming(sketch);mail::Letter letter;letter.compose(sketch,welcomePhrase());
    sound::Bank b;b.init();
    vector<sound::Pulse> score={{"letter",.94f}};
    for(auto& q:letter.tones)score.push_back(q);
    sound::writeWave(arg(2,L"greeting.wav"),b,score,mail::duration);
    log<<"Greeting soundtrack"<<std::endl;return 0;
 }
 if(cmd==L"--score"){
    sound::Bank b;b.init();sound::writeWave(arg(2,L"track.wav"),b,sound::movieMix(p),film::duration);
    log<<"Full stereo score rendered"<<std::endl;return 0;
 }
 if(cmd==L"--reel"){
    Dive d;d.start(Mode::Swim);d.location(0,false);
    int taps=0;
    constexpr float schedule[]={3.24f,3.86f,4.98f,10.22f,11.15f,11.97f,12.31f,12.81f,17.f,17.48f,18.79f};
    constexpr int keys[]={0,3,5,2,4,6,5,3,5,3,6};
    for(int j=0;j<=22*60;j++){
       float t=j/60.f;
       d.goalYaw=-.12f-.18f*sinf(t*.406f);
       d.goalPitch=.027f+.069f*sinf(t*.44f);
       d.goalDistance=61+4*cosf(t*.714f);
       if(j==9*60)d.location(3);
       if(j==16*60)d.location(5);
       if(t>=9&&t<16){d.goalYaw=-.47f+.27f*cosf(t);d.goalPitch=-.013f;d.goalDistance=29.f;}
       if(t>=16){d.goalYaw=-.346f+.16f*(t-16);d.goalDistance=134;d.goalPitch=.12f;}
       if(taps<(int)std::size(schedule)&&t>=schedule[taps])d.ping(keys[taps++]);
       d.step(1.f/60);d.reel.add(d.elapsed,d.scene(),d.site);
    }
    require(abs(d.reel.length()-20)<.01f,"Clip length");
    require(d.reel.sounds.size()>18,"Clip music");
    movie::Export e;e.render({},arg(2,L"reel.mp4"),1920,1080,30,d.reel.length(),d.reel.begin(),&d.reel);
    log<<"Reel "<<e.frame<<" frames, notes "<<d.reel.sounds.size()<<", "<<e.error<<std::endl;
    require(e.error.empty()&&e.frame>=599,"Reel export");
    return 0;
 }
 if(cmd==L"--letter"){
    mail::Draft sketch;sketch.example();mail::Letter letter;letter.compose(sketch,{});
    require(letter.ink&&letter.ink->size()>11000,"Letter development");
    movie::Export e;
    e.render({},arg(2,L"Letter.mp4"),1920,1080,30,mail::duration,0,nullptr,&letter);
    log<<e.frame<<" letter frames "<<e.error<<std::endl;
    require(e.frame==540&&e.error.empty(),"Letter export");return 0;
 }
 if(cmd==L"--personal"){
    movie::Export e;
    p.note={1,4,6};p.offset={0,.255f,1.536f};
    e.render(p,arg(2,L"personal.mp4"),1920,1080,30,_wtof(arg(3,L"126")),_wtof(arg(4,L"0")));
    log<<e.frame<<" frames "<<e.error<<std::endl;require(e.error.empty(),e.error);return 0;
 }
 bool gift=cmd==L"--greeting",input=cmd==L"--frames",bench=cmd==L"--bench",streaming=cmd==L"--stream"||gift;
 if(!input&&!bench&&!streaming)return 3;
 int w=clamp(_wtoi(arg(2,L"1600")),320,7680),height=clamp(_wtoi(arg(3,L"900")),180,4320);
 Renderer g;double stamp=seconds();
 g.init(nullptr,w,height);g.load();UI u;u.setup(g);
 log<<utf8(g.gpuName)<<"   "<<w<<"x"<<height<<"   "<<g.tris<<" triangles   "<<seconds()-stamp<<" s"<<std::endl;
 Dive d;d.start(Mode::Movie);auto cues=film::score({});
 mail::Letter sampleLetter;mail::Draft sketch;
 if(gift){homecoming(sketch);sampleLetter.compose(sketch,welcomePhrase());}
 int fps=clamp(_wtoi(arg(4,L"60")),1,240);
 int start=input||bench?0:_wtoi(arg(5,L"0"));
 int count=input?ac-4:bench?480:_wtoi(arg(6,L"7560"));
 vector<uint8_t> pixels;stamp=seconds();
 for(int j=0;j<count;j++){
    float t=input?_wtof(arg(j+4)):bench?126.f*j/count:float(j+start)/fps;
    Scene s;
    if(t<0){
      int e=int(-t);
      d.start(e==1?Mode::Title:e==2?Mode::End:Mode::Swim);
      if(e>=4&&e<=9)d.location(e-4,false);
      if(e==11)d.help=true;
      if(e==10)d.paused=true;
      d.elapsed=d.sim=d.clock=3.61f+(-t-e)*10;d.siteFade=1;
      s=d.scene();
      if(e>=14&&e<=19){
         d.location(e-14,false);d.siteFade=1;d.sim=5.3f;
         d.goalYaw=d.yaw+=tau*(-t-e);s=d.scene();d.hidden=true;
      }
      if(e>=20){
         if(e>=50){homecoming(sketch);sampleLetter.compose(sketch,welcomePhrase());}
         else {sketch.example();sampleLetter.compose(sketch,{});}
         d.start(Mode::Letter);d.sim=d.elapsed=3.6f;
         d.letter=sampleLetter;
         if(e==40){}else if(e==41||e==70)d.draft=sketch;
         else{d.phase=e==42?mail::Delivered:mail::Showing;d.postTimer=-t-(e>=50?50:20);d.hidden=e!=43;}
         s=d.scene();
      }
      if(e==12||e==13){d.start(Mode::Story);d.time=e==12?25.19f:99.84f;d.sim=d.time;d.waiting=e==12?1:3;d.waited=2;s=d.scene();}
    }else{
       d.mode=Mode::Movie;d.help=d.paused=false;d.waiting=-1;d.sim=d.time=d.elapsed=d.clock=t;
       s=gift?sampleLetter.frame(t):film::direct(t,cues);
    }
    int aa=streaming?clamp(_wtoi(arg(7,L"1")),1,8):input?4:1;
    g.integrate(aa,[&](float delta){
       if(t<0||aa==1)return s;
       float when=t+delta*.44f/fps;
       if(gift)return sampleLetter.frame(when);
       auto other=film::direct(when,cues);
       return len2(s.cam.eye-other.cam.eye)<1.4f?other:s;
    });
    if(!gift)u.draw(d,false,t>=0);
    if(input)g.save(std::format("checks/f{:03d}.png",j));
    else if(streaming){g.copyPixels(pixels);stream(pixels.data(),DWORD(pixels.size()));}
    if(!(j%240)&&!input)log<<"frame "<<j<<" / "<<count<<" t "<<t<<" elapsed "<<seconds()-stamp<<std::endl;
 }
 if(bench)g.copyPixels(pixels);
 log<<"PASS "<<count<<" frames, "<<seconds()-stamp<<" s, "<<count/(seconds()-stamp)<<" fps (offscreen)"<<std::endl;
 return 0;
}
}
