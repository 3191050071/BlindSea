#pragma once
#include "audio.h"
#include "abyss.h"
#include "letter.h"
#include "greeting.h"
#include "clearance.h"
enum class Mode{Title,Story,Movie,Swim,End,Letter};
enum Action:int{
 A_NONE,A_START,A_MOVIE,A_FREE,A_HOME,A_EXIT,A_FULL,A_VOL,A_HELP,A_HIDE,A_SNAP,A_CONTINUE,A_REPEAT,A_PAUSE,A_BACK,
 A_SLOW,A_PING,A_SITE,A_RESET,A_FADE,A_EXPORT,A_CAPTURE,A_REPLAY,A_VOLUP,A_VOLDN,A_WHALE,A_TOGGLE,
 A_MAIL,A_DELIVER,A_EDIT,A_STAMP,A_ERASE,A_UNDO,A_EXAMPLE,A_DONE,A_LEAVE,A_GREETING,
 A_SCRUB=38,
 A_SITE0=40,A_SITE1,A_SITE2,A_SITE3,A_SITE4,A_SITE5,
 A_KEY0=50,A_KEY1,A_KEY2,A_KEY3,A_KEY4,A_KEY5,A_KEY6
};
struct Location{
 const wchar_t* name,*latin;
 V ship,eye,target;float fov;
};
constexpr Location places[]={
 {L"初见",L"FIRST CONTACT",{-14,-5,-11},{-12,-6,-62},{10,-2,0},42},
 {L"石门",L"THE GATE",{-210,-8,-8},{-216,-12,-20},{-207,-6,-8},67},
 {L"鲸落",L"WHALEFALL",{-156,-17,-8},{-176,-20,-10},{-154,-14,-7},54},
 {L"灯海",L"DRIFTERS",{-101,-9,-14},{-111,-6,-34},{-95,-5,-7},52},
 {L"回望",L"THROUGH HER EYES",{-11,-2,-15},{18,-1,-16},{-11,-2,-15},21},
 {L"归途",L"THE RETURN",{-36,4,-18},{-18,-24,-131},{34,3,1},49}
};
constexpr int sites=int(std::size(places));
struct Mark{float t;int note;bool gold;};
struct Reel {
 struct Still{float wall;Scene scene;int site;};
 std::deque<Still> frames;
 std::deque<sound::Pulse> sounds;
 static constexpr float limit=20.f;
 void add(float t,const Scene& s,int site){
    if(!frames.empty()&&t-frames.back().wall<.006f)return;
    frames.push_back({t,s,site});
    while(frames.size()>2&&frames[1].wall<t-limit-.01f)frames.pop_front();
    while(!sounds.empty()&&sounds.front().delay<t-limit-11)sounds.pop_front();
 }
 float end()const{return frames.empty()?0.f:frames.back().wall;}
 float begin()const{return frames.empty()?0.f:max(end()-limit,frames.front().wall);}
 float length()const{return end()-begin();}
 Scene at(float t,int* siteOut=nullptr)const{
    if(frames.empty())return {};
    auto i=std::lower_bound(frames.begin(),frames.end(),t,[](auto& a,float v){return a.wall<v;});
    if(siteOut)*siteOut=i==frames.end()?frames.back().site:i==frames.begin()?i->site:
                 t-(i-1)->wall<i->wall-t?(i-1)->site:i->site;
    if(i==frames.end())return frames.back().scene;
    if(i==frames.begin())return i->scene;
    auto& a=*(i-1);auto& b=*i;
    float f=ramp(a.wall,b.wall,t);
    Scene s=f<.5f?a.scene:b.scene;
    if(a.site==b.site&&abs(a.scene.t-b.scene.t)<.14f&&len2(a.scene.cam.eye-b.scene.cam.eye)<144){
       s.cam=mix(a.scene.cam,b.scene.cam,f);s.t=mix(a.scene.t,b.scene.t,f);
       s.sub.p=mix(a.scene.sub.p,b.scene.sub.p,f);
       s.whale.p=mix(a.scene.whale.p,b.scene.whale.p,f);
    }
    return s;
 }
};
struct Dive{
 Reel reel;
 const space::Index* boundaries=nullptr;
 mail::Letter letter;mail::Draft draft;
 mail::Phase phase=mail::Write;
 Mode returnTo=Mode::Title;
 bool seal=false,penDown=false,oldSong=false;
 float postTimer=0;
 Mode mode=Mode::Title;
 sound::Device* sound=nullptr;
 film::Phrase phrase{};
 vector<film::Cue> events=film::score({});
 vector<Mark> marks;
 vector<Wave> waves;
 struct Motif{float time;int note;};
 vector<Motif> melody,answers;
 int picked=0,stage=0,site=0,waiting=-1;
 float elapsed=0,sim=0,time=0,waited=0,begin=0;
 float volume=.78f,clock=0,toastUntil=0,navUntil=0,topUntil=0,linger=0,actionGlow=0;
 bool paused=false,help=false,muted=false,hidden=false,slow=false,frozen=false,black=false,showSong=false;
 bool closing=false,toggleWindow=false,capture=false,saveFilm=false,record=false,autoRotate=false;
 bool audioOut=true,booted=false;
 wstring toast;
 std::array<bool,256> keys{};
 float yaw=0,pitch=0,distance=0,goalYaw=0,goalPitch=0,goalDistance=0,siteFade=1;
 V offset{},shift{},thrust{},panGoal{};
 float userYaw=0,yawTarget=0,diveAngle=0;
 float roam=0,blind=0,look=0,lookAim=0,peek=0,peekAim=0,zoom=1,zoomAim=1;
 float lastTap=-50,lastSong=-50,firstTap=-50;
 int lastKey=-1,replyStage=0;
 float displayRatio=16.f/9;
 struct Trace{float time;V delta;float turn,dip;};
 std::deque<Trace> history;
 float rewind=0;
 float available()const{return history.empty()?0.f:std::min(8.f,sim-history.front().time);}
 void seek(float secondsAgo){if(frozen)rewind=clamp(secondsAgo,0.f,available());}
 float rangeAt(float t)const{
    return available()>.002f?sat((available()-(sim-t))/available()):1.f;
 }
 void remember(){
    if(mode!=Mode::Swim||frozen)return;
    if(history.empty()||sim-history.back().time>=.007f)history.push_back({sim,offset,userYaw,diveAngle});
    while(!history.empty()&&sim-history.front().time>8.13f)history.pop_front();
 }
 Trace trace()const{
    Trace a{sim,offset,userYaw,diveAngle};
    if(!frozen||rewind<=.00001f||history.empty())return a;
    float t=sim-rewind;
    auto it=std::lower_bound(history.begin(),history.end(),t,[](const Trace& a,float k){return a.time<k;});
    if(it==history.begin())return *it;
    Trace b=it==history.end()?a:*it;auto l=*(it-1);
    float u=sat((t-l.time)/max(.0001f,b.time-l.time));
    return {t,mix(l.delta,b.delta,u),mix(l.turn,b.turn,u),mix(l.dip,b.dip,u)};
 }
 bool writing()const{return mode==Mode::Letter&&phase==mail::Write;}
 bool watching()const{return mode==Mode::Letter&&phase==mail::Showing;}
 void stylus(V p,bool beginStroke){
    if(!writing()||paused||help)return;
    if(beginStroke){
       penDown=true;
       int key=clamp(int((p.y+.5f)*7),0,6);
       play(string("tap")+char('0'+key),.154f,clamp(p.x*.48f,-.73f,.73f));
    }
    if(penDown&&draft.add(p,beginStroke))letter.ink.reset();
 }
 void deliver(){
    if(!draft.count){note(L"先写几笔，也可以试试小帆船");return;}
    if(!letter.ink)letter.compose(draft,phrase);
    if(!letter.ink)return;
    phase=mail::Showing;penDown=false;postTimer=0;toastUntil=0;
    if(sound){
       sound->scene(3);
       for(auto& p:letter.tones)sound->play(p);
    }
 }
 void edit(){
    phase=mail::Write;penDown=false;postTimer=0;hidden=false;
    if(sound)sound->scene(2);
 }
 bool filmMode()const{return mode==Mode::Story||mode==Mode::Movie;}
 bool atSea()const{return filmMode()||mode==Mode::Swim;}
 void note(const wstring& s,float duration=2.6f){toast=s;toastUntil=clock+duration;}
 void play(string id,float v=.37f,float p=0){if(sound)sound->play({id,v,p});if(mode==Mode::Swim)reel.sounds.push_back({id,v,p,elapsed});}
 void emit(const string& id,V point,float gain){
    sound::Pulse ping{id,gain,0,0,site,point};
    if(sound)sound->play(ping);
    ping.delay=elapsed;reel.sounds.push_back(ping);
 }
 void location(int dest,bool feedback=true){
    site=(dest+sites)%sites;
    auto& l=places[site];V d=l.eye-l.target;
    goalPitch=pitch=asinf(d.y/len(d));goalDistance=distance=len(d);goalYaw=yaw=atan2f(d.x,-d.z);
    waveReset();autoRotate=false;roam=0;thrust=offset=shift=panGoal={};userYaw=yawTarget=.15f;diveAngle=0;
    frozen=false;siteFade=0;navUntil=clock+4;
    if(feedback){
       play("dive",.25f);play("press",.16f);
       send(l.ship,sim-.29f,site==4?2:0,false,.85f,32,false);
    }
 }
 void waveReset(){history.clear();rewind=0;waves.clear();marks.clear();answers.clear();melody.clear();lastTap=-40;lastSong=-50;lastKey=-1;replyStage=0;}
 void start(Mode dest,bool replay=false){
    Mode prev=mode;reel={};
    if(dest==Mode::Letter){
       returnTo=prev==Mode::End?Mode::End:Mode::Title;oldSong=showSong;
       phase=mail::Write;penDown=false;postTimer=0;letter.ink.reset();
    }
    mode=dest;paused=help=slow=hidden=frozen=black=showSong=record=seal=false;
    elapsed=time=sim=begin=waited=0;
    clock=max(clock,0.f);toastUntil=navUntil=topUntil=0;linger=0;
    stage=picked=0;waiting=-1;blind=0;
    look=lookAim=peek=peekAim=0;zoom=zoomAim=1;
    waveReset();keys.fill(false);
    if(!replay&&filmMode())phrase={};
    events=film::score(phrase);
    if(sound&&dest!=Mode::End)sound->scene(filmMode()?1:dest==Mode::Title?0:2);
    if(dest==Mode::Swim)location(0,prev!=Mode::Title);
    if(dest==Mode::End){booted=true;showSong=prev==Mode::Story||replay;if(sound)sound->scene(0,1.1f);}
    if(prev!=Mode::Title&&dest==Mode::Title)play("press",.28f);
    if(dest==Mode::Story||dest==Mode::Movie)play("dive",.19f);
 }
 void send(V source,float at,int key,bool answer,float power=1,float speed=34,bool withTone=true){
    Wave w{source,at,speed,power,float(key),answer?1.f:(mode==Mode::Swim?2.f:0.f)};
    waves.push_back(w);
    marks.push_back({at,key,answer});
    if(withTone){
       string label=string(answer?"back":"tap")+char('0'+key);
       if(mode==Mode::Swim)emit(label,source,answer?.54f:.56f);
       else play(label,answer?.54f:.56f,answer?.37f:-.19f);
    }
 }
 V positionAt(float t,V delta)const{
    return places[site].ship+delta+V{.074f*cosf(t*.44f),.159f*sinf(t*.91f),.166f*sinf(t*.76f)};
 }
 V position()const{return positionAt(sim,offset);}
 Basis host(float t=-1)const{
    float sim=t<0?this->sim:t;
    if(site==5)return Basis::from({-18,6,1},-.056f,-.148f+.063f*cosf(sim*.25f),.04f*sinf(sim*.37f));
    if(site==4)return Basis::from({-4,0,2},0,.073f,0);
    return Basis::from({.46f*sinf(sim*.214f),.417f*sinf(sim*.29f),.52f*cosf(sim*.217f)},-.068f+.05f*cosf(sim*.238f),.134f+.044f*sinf(sim*.183f),-.054f+.043f*cosf(sim*.42f));
 }
 Basis calf(float t)const{return Basis::from({1,-9,-22},-.12f,-.121f+.054f*cosf(t*.376f),.15f,.411f);}
 V partner()const{
    switch(site){
       case 1:return {-212,7,12};
       case 2:return {-141,-12,-6};
       case 3:return {-91,-3,-5};
       default:return host().pos({15.6f,-1.46f,-3.24f});
    }
 }
 void reply(int key,bool last=false){
    send(partner(),sim,key,true,1.04f,site==5?42.f:27.f);
    if(last&&site!=1&&site!=2&&site!=3&&sim-lastSong>5.96f){
       emit(site==5?"young":"whale",site==5?calf(sim).pos({12,-1,0}):partner(),.329f);lastSong=sim;
    }
 }
 void ping(int key=-1){
    if(paused||help)return;
    if(mode==Mode::Title){start(Mode::Story);return;}
    if(mode==Mode::End){start(Mode::Swim);return;}
    if(mode==Mode::Movie){paused=true;return;}
    if(mode==Mode::Swim){
       if(frozen){frozen=false;note(L"海流已恢复");}
       if(sim-lastTap<.063f)return;
       if(key<0){static const int seq[]={5,3,6,2,4,1,3,0};key=seq[melody.size()%8];}
       auto p=position();
       send(p,sim,key,false,.964f,32+key*.85f);
       lastKey=key;lastTap=sim;
       if(melody.size()<16)melody.push_back({sim,key});
       if(!answers.empty()&&answers.front().time-sim>.55f)answers.clear();
       if(melody.size()>=16)schedule();
       return;
    }
    if(mode!=Mode::Story)return;
    if(sim-lastTap<.101f)return;
    auto p=film::vesselAt(time,sim).p;
    if(waiting>=0){
       int g=waiting;
       if(g==1){
          if(picked>=3)return;
          if(picked&&sim-firstTap>4.31f){picked=0;note(L"间隔太长，重新记三拍");}
          if(picked==0)firstTap=sim;
          if(key<0)key=array<int,3>{5,3,6}[picked];
          phrase.note[picked]=key;phrase.offset[picked]=sim-firstTap;
          picked++;
          send(p,sim,key,false,1,30);
          if(picked==3){stage++;waiting=-1;events=film::score(phrase);actionGlow=clock+1.24f;}
       }else{
          if(key<0)key=(g==3?phrase.last:0);
          if(g==0)phrase.first=key;
          if(g==2)phrase.scan=key;
          if(g==3)phrase.confirm=key;
          events=film::score(phrase);
          send(p,sim,key,false,g==3?1.49f:1.37f,g==2?37.f:31.f);
          stage++;waiting=-1;actionGlow=clock+.7f;
       }
       lastTap=sim;lastKey=key;return;
    }
    if(time>118||time<1.15f)return;
    constexpr float gates[]={film::gate0,film::gate1,film::gate2,film::gate3};
    if(stage<4&&gates[stage]-time<.1f)return;
    if(key<0)key=3;
    send(p,sim,key,false,.81f,32.f);
    lastTap=sim;lastKey=key;
 }
 void schedule(){
    if(melody.empty())return;
    float t=sim+.167f;
    if(!answers.empty())t=max(t,answers.back().time+.43f);
    for(auto& a:melody)answers.push_back({t+(a.time-melody.front().time),a.note});
    if(melody.size()==3)answers.push_back({answers.back().time+1.089f,2});
    melody.clear();
 }
 void progress(float dt){
    if(waiting>=0){
       waited+=dt;
       if(waiting==1&&picked&&sim-firstTap>4.31f){
         picked=0;note(L"再试一次，四秒内敲完三拍");
       }
       return;
    }
    float old=time,next=min(film::duration,time+dt);
    constexpr float gates[]={film::gate0,film::gate1,film::gate2,film::gate3};
    if(mode==Mode::Story&&stage<4&&next>=gates[stage]){
       waiting=stage;next=gates[stage];waited=0;
       hidden=false;lookAim=peekAim=0;zoomAim=1;
    }
    time=next;
    for(auto& e:events)if(e.t>old&&e.t<=next){
       if(mode==Mode::Story&&(abs(e.t-film::gate0)<.002f||abs(e.t-film::gate2)<.002f||
           abs(e.t-film::gate3)<.002f||(e.t>=film::gate1-.001f&&e.t<=film::gate1+4.36f)))continue;
       if(sound)sound->fire(e);
       waves.push_back(e.wave(sim-(time-e.t)));
       marks.push_back({sim-(time-e.t),e.note,e.kind>.5f});
    }
    if(time>=film::duration)start(Mode::End);
 }
 void changeOrbit(float dx,float dy,bool move){
    if(mode==Mode::Swim){
       if(move){
          V a{cosf(goalYaw),0,sinf(goalYaw)};
          V b=unit(cross(V{-sinf(goalYaw)*cosf(goalPitch),-sinf(goalPitch),cosf(goalYaw)*cosf(goalPitch)},a));
          panGoal+=(b*dy-a*dx)*goalDistance*.00118f;
          if(len(panGoal)>71)panGoal=unit(panGoal)*71;
       }else{
          goalYaw-=dx*.0052f;goalPitch=clamp(goalPitch+dy*.00463f,-1.489f,1.489f);autoRotate=false;
       }
    }else if(filmMode()){
       lookAim=clamp(lookAim-dx*.0026f,-.79f,.79f);
       peekAim=clamp(peekAim+dy*.0026f,-.47f,.47f);linger=clock+1.36f;
    }
 }
 void wheel(float steps){
    if(mode==Mode::Swim)goalDistance=clamp(goalDistance*expf(-steps*.145f),2.45f,205.f);
    else if(filmMode()){zoomAim=clamp(zoomAim*expf(-steps*.117f),.47f,1.47f);linger=clock+2.61f;}
 }
 void swim(float dt,float gameDt){
    float f=1-expf(-dt*10.51f);
    if(autoRotate)goalYaw+=dt*.092f;
    yaw=mix(yaw,goalYaw,f);pitch=mix(pitch,goalPitch,f);distance=mix(distance,goalDistance,f);
    shift=mix(shift,panGoal,f);siteFade=min(1.f,siteFade+dt*1.81f);
    blind=mix(blind,black?1.f:0.f,1-expf(-dt*3.7f));
    if(gameDt<=0)return;
    V h{sinf(-yaw),0,cosf(yaw)},x{cosf(yaw),0,sinf(yaw)};
    V input=x*(float(keys['D'])-keys['A'])+h*(float(keys['W'])-keys['S'])+Y*(float(keys['E'])-keys['Q']);
    float speed=keys[VK_SHIFT]?22.f:7.9f;
    thrust=mix(thrust,unit(input)*speed,1-expf(-gameDt*3.6f));
    if(len2(thrust)>.011f){
       if(sq(thrust.x)+sq(thrust.z)>.641f)yawTarget=atan2f(thrust.z,thrust.x);
       auto& l=places[site];V old=l.ship+offset,p=old+thrust*gameDt;
       p.x=clamp(p.x,-220.f,126.f);p.z=clamp(p.z,-32.f,17.f);
       p.y=clamp(p.y,max(abyss::bed(p.x,p.z)+3.1f,-41.f),48.f);
       if(boundaries){
          int steps=max(1,int(ceilf(len(p-old)/.67f)));
          V step=(p-old)/float(steps);p=old;
          for(int i=0;i<steps;i++)p=boundaries->safe(p+step,p);
       }
       offset=p-l.ship;
    }
    if(places[site].ship.x+offset.x>-40){
       V p=places[site].ship+offset;
       p=space::Body(host(),sim).resolve(p,2.03f);
       if(site==5)p=space::Body(calf(sim),sim,true).resolve(p,1.87f);
       offset=p-places[site].ship;
    }
    userYaw+=atan2f(sinf(yawTarget-userYaw),cosf(yawTarget-userYaw))*(1-expf(-gameDt*4));
    diveAngle=mix(diveAngle,clamp(thrust.y/10,-.91f,.91f),1-expf(-gameDt*2.71f));
    if(!melody.empty()&&sim-lastTap>1.09f)schedule();
    while(!answers.empty()&&answers.front().time<=sim){
       int key=answers.front().note;answers.erase(answers.begin());reply(key,answers.empty());
    }
 }
 void step(float dt,bool foreground=true){
    dt=min(dt,.125f);clock+=dt;
    bool held=paused||help||!foreground;
    if(sound)sound->update(muted?0.f:volume,held,time,waiting>=0);
    if(held)return;
    elapsed+=dt;
    float gameDt=mode==Mode::Swim?(frozen?0:slow?dt*.24f:dt):dt;
    sim+=gameDt;
    if(filmMode()){
       progress(dt);
       if(clock>linger){lookAim=peekAim=0;zoomAim=1;}
       float f=1-expf(-dt*(clock<linger?11.5f:2.27f));
       look=mix(look,lookAim,f);peek=mix(peek,peekAim,f);zoom=mix(zoom,zoomAim,f);
    }else if(mode==Mode::Swim){swim(dt,gameDt);remember();}
    else if(watching()){
       postTimer+=dt;
       if(postTimer>=mail::duration){
          phase=mail::Delivered;hidden=false;postTimer=0;
          if(sound)sound->scene(2);
       }
    }
    std::erase_if(waves,[&](auto& a){return sim-a.born>29;});
    std::erase_if(marks,[&](auto& m){return sim-m.t>15;});
 }
 Scene menu()const{
    Scene s;s.t=sim;
    s.whale=Basis::from({4,.081f*cosf(sim*.43f),2},-.111f,.174f+.03f*cosf(sim*.29f),-.068f);
    s.sub=Basis::from({-5,-5,-11},.112f,.082f,.064f*cosf(sim*.63f));
    s.sub.p.y+=.211f*sinf(sim*.73f);
    s.cam={{-5.7f+2.66f*sinf(sim*.13f),-6.8f+.87f*sinf(sim*.315f),-56.5f+2.63f*cosf(sim*.182f)},{4.41f,-3.51f,0},43,.031f};
    s.whaleLight=.97f;s.abyss=.62f;s.lanterns=.062f;s.snow=.55f;s.blue=.85f;s.exposure=1.124f;
    for(int i=0;i<2;i++){
       float age=fmodf(sim+float(i)*6.1f+.69f,12.2f);
       V source=i?s.whale.pos({3,-.94f,-3}):s.sub.p;
       s.waves[i]={source,sim-age,i?16.f:22.f,i?.77f:.622f,0,float(i)};
    }
    s.fade=ease(0,.69f,elapsed);
    return s;
 }
 Scene scene()const{
    if(mode==Mode::Title||mode==Mode::End)return menu();
    if(mode==Mode::Letter)return phase==mail::Write?mail::paper(sim):letter.frame(phase==mail::Showing?postTimer:mail::still);
    Scene s;
    if(filmMode()){
       s=film::frame(time,sim);
       Camera& c=s.cam;
       float z=len(c.at-c.eye);
       c.at+=c.right()*look*z+c.up()*peek*z;
       c.fov=clamp(c.fov*zoom,11.f,83.f);
    }else{
       auto historic=trace();
       float sim=historic.time;V offset=historic.delta;
       V boat=positionAt(sim,offset);
       s.t=sim;s.musical=1;s.whale=host(sim);
       s.calf=calf(sim);
       s.young=site==5?1.f:0.f;s.visible=(site==1||site==2)?0.f:1.f;
       s.sub=Basis::from(boat,historic.turn,historic.dip+.061f+.041f*sinf(sim*.782f),.076f*cosf(sim*.714f));
       auto& l=places[site];
       V center=l.target+offset+shift;
       if(site==0)center=mix(center,boat+shift,ease(49,16,distance));
       if(site==5)center=mix(center,boat+shift,ease(109,17,distance));
       V dir{sinf(yaw)*cosf(pitch),sinf(pitch),-cosf(yaw)*cosf(pitch)};
       float reach=distance;
       if(site==4&&len2(shift)<2.f){
           reach=space::Body(s.whale,sim).view(center,dir,distance);
       }
       V eye=center+dir*reach;
       if(eye.x>-30&&s.visible>.1f){
           eye=space::Body(s.whale,sim).resolve(eye,1.64f);
           if(s.young>.1f)eye=space::Body(s.calf,sim,true).resolve(eye,1.4f);
       }
       if(len2(eye-center)<1.41f)eye=center+dir*1.64f;
       s.cam={eye,center,l.fov,0};
       s.view=site==4?1.f:0.f;s.abyss=site==1?.08f:.41f;s.lanterns=site==3?1:.21f;
       s.fade=ease(0,.91f,siteFade);
       s.blue=1-blind*.963f;s.whaleLight=1.107f*(1-blind*.987f);s.snow=.8f*(1-.63f*blind);
       s.beams=1-blind*.931f;s.lanterns*=1-.932f*blind;s.exposure=1.14f;
    }
    for(auto& w:waves)if(w.born<=s.t&&s.t-w.born<20)s.fire(w);
    return s;
 }
 void act(int id){
    if(id==A_NONE)return;
    if(id==A_MAIL){start(Mode::Letter);return;}
    if(mode==Mode::Letter&&!help){
       if(id==A_LEAVE||id==A_BACK&&phase==mail::Write){
          start(returnTo);if(mode==Mode::End)showSong=oldSong;return;
       }
       if(id==A_EDIT||id==A_BACK){paused=false;edit();return;}
       if(id==A_DELIVER){deliver();return;}
       if(id==A_STAMP&&letter.ink){seal=true;return;}
       if(id==A_ERASE){draft.clear();letter.ink.reset();play("press",.129f);return;}
       if(id==A_UNDO){draft.undo();letter.ink.reset();play("press",.112f);return;}
       if(id==A_GREETING){homecoming(draft);letter.ink.reset();play("press",.14f);return;}
       if(id==A_EXAMPLE){draft.example();letter.ink.reset();play("press",.14f);return;}
       if(id==A_DONE||id==A_PAUSE){if(watching())paused=!paused;return;}
    }
    if(id==A_HOME){start(Mode::Title);return;}
    if(id==A_START){start(Mode::Story);return;}
    if(id==A_MOVIE){start(Mode::Movie);return;}
    if(id==A_REPLAY){start(Mode::Movie,true);return;}
    if(id==A_FREE){start(Mode::Swim);return;}
    if(id==A_EXIT){closing=true;return;}
    if(id==A_FULL){toggleWindow=true;return;}
    if(id==A_HELP){help=!help;return;}
    if(id==A_BACK){
       if(help)help=false;else if(paused)paused=false;else if(mode==Mode::End)start(Mode::Title);
       else if(mode==Mode::Title)closing=true;else paused=true;return;
    }
    if(id==A_VOL||id==A_VOLUP||id==A_VOLDN){
       if(id==A_VOL)muted=!muted;
       else {muted=false;volume=clamp(volume+(id==A_VOLUP?.05f:-.05f),0.f,1.f);}
       note(muted?L"已静音":std::format(L"音量  {}%",int(lround(100*volume))),1.72f);return;
    }
    if(id==A_CONTINUE){paused=false;help=false;return;}
    if(id==A_REPEAT){start(mode);return;}
    if(id==A_EXPORT){saveFilm=true;return;}
    if(id==A_PAUSE&&atSea()){paused=!paused;return;}
    if(id==A_SNAP&&watching()){capture=true;return;}
    if(paused||help)return;
    if(id==A_PING){ping();return;}
    if(id>=A_KEY0&&id<=A_KEY6){ping(id-A_KEY0);return;}
    if(id==A_HIDE){hidden=!hidden;return;}
    if(id==A_SNAP){capture=true;return;}
    if(mode!=Mode::Swim)return;
    if(id==A_SITE)location(site+1);
    if(id>=A_SITE0&&id<A_SITE0+sites)location(id-A_SITE0);
    if(id==A_RESET)location(site,false);
    if(id==A_SLOW){slow=!slow;frozen=false;note(slow?L"海流放慢至 24%":L"正常流速");}
    if(id==A_FADE){black=!black;note(black?L"熄灯  ·  用声波重新看见海底":L"常亮测绘");}
    if(id==A_TOGGLE){frozen=!frozen;rewind=0;toastUntil=0;}
    if(id==A_WHALE){autoRotate=!autoRotate;note(autoRotate?L"自动环绕":L"手动镜头");}
    if(id==A_CAPTURE){if(reel.length()<1)note(L"再潜航一会儿，就可以保存片段了");else record=true;}
 }
};
