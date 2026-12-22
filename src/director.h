#pragma once
#include "leviathan.h"
namespace film {
constexpr float duration=126.f;
struct Knot{float t; V p;};
template<size_t N> V track(const Knot(&v)[N],float t){
    if(t<=v[0].t)return v[0].p;
    for(int i=0;i<int(N)-1;i++)if(t<=v[i+1].t){
        const auto &a=v[max(0,i-1)],&b=v[i],&c=v[i+1],&d=v[min(int(N)-1,i+2)];
        float dt=c.t-b.t,u=sat((t-b.t)/dt);
        V s=(c.p-a.p)*(dt/(c.t-a.t)),f=(d.p-b.p)*(dt/(d.t-b.t));
        return mix(b.p,c.p,smooth(u))+s*(u*sq(1-u))-f*(sq(u)*(1-u));
    }
    return v[N-1].p;
}
constexpr Knot route[]={
 {-1,{-212,28,-9}},{4.2f,{-211,15,-9}},{8,{-209,2,-8}},{12,{-203,-10,-7}},
 {16,{-193,-17.5f,-8.1f}},{21,{-176,-19,-8}},{25,{-164,-17.5f,-8}},{28,{-161,-17,-8}},
 {31,{-155,-17,-8.45f}},{33.42f,{-144.5f,-17,-8.75f}},{36,{-131,-13,-13}},{40,{-111,-11,-14}},
 {44,{-94,-9,-14}},{47,{-83,-8,-15}},{51,{-64,-4,-14}},{54,{-49,-2,-12}},
 {59,{-37,-2,-12}},{65,{-28,-3,-13}},{72,{-19,-4,-12}},{77,{-14,-5,-12}},
 {85,{-10,-4,-12}},{92,{-9,-2,-13}},{98,{-11,-1,-14}},
 {103,{-19,3,-15}},{110,{-48,23,-14}},{117,{-72,44,-12}},{126,{-106,68,-4}}
};
constexpr Knot path[]={
 {0,{93,-20,32}},{51,{76,-23,26}},{60,{39,-17,11}},{66,{17,-8,5}},
 {72,{6,-2,2}},{77,{1,0,1}},{83,{-2,2,0}},{92,{-6,3,0}},{100,{-8,4,0}},
 {105,{-16,7,2}},{111,{-36,17,8}},{119,{-62,34,15}},{126,{-86,50,34}}
};
inline Basis vesselAt(float t,float anim){
    V p=track(route,t);
    p+=V{.064f*cosf(anim*.93f),.129f*sinf(anim*1.31f),.096f*sinf(anim*.88f)};
    float dip= -.52f*ease(18,5,t)+.089f*sinf(t*.48f)*ease(108,101,t)+.144f*ease(52,81,t);
    float yaw=.05f+.053f*cosf(t*.541f)+.22f*ease(66,84,t)+2.81f*ease(99.83f,105.61f,t);
    return Basis::from(p,yaw,dip+.467f*ease(98,107,t),.079f*sinf(anim*.65f));
}
inline Basis mother(float t,float anim){
    float pitch=.163f-.054f*ease(72,85,t)-.51f*ease(97,116,t);
    float yaw=-.115f+.13f*ease(81,92,t)-.32f*ease(97,119,t);
    return Basis::from(track(path,t),yaw,pitch,-.047f+.049f*cosf(anim*.35f));
}
inline V orbitEye(Basis b,float anim){
    V o=animal::eye();o.y+=.56f*sinf(anim*.482f-.3f);
    return b.pos(o);
}
inline Basis calfAt(float t,float anim){
    constexpr Knot youngRoute[]={
      {0,{40,-34,35}},{98,{25,-24,3}},{103,{7,-14,-7}},{108,{-12,-6,-23}},
      {114,{-30,6,-30}},{120,{-57,26,-20}},{126,{-68,44,7}}
    };
    return Basis::from(track(youngRoute,t),.26f-.42f*ease(112,122,t),-.27f-.19f*ease(103,116,t),.073f*sinf(.53f*anim),.406f);
}
struct Phrase{
    array<int,3> note={5,3,6};
    array<float,3> offset={0,.635f,1.962f};
    int last=2,first=0,scan=0,confirm=2;
    float fourth()const{return max(57.37f,54.62f+offset[2]);}
};
struct Cue{
    float t; int note; float kind; float power; float speed; int src; float gain;
    V origin() const{
       switch(src){
        case 1:return mother(t,t).pos({2,-2,-3});
        case 2:return calfAt(t,t).pos({1.6f,-1,-3});
        case 3:return {-157,-16,-6};
        case 4:return {-14,-7,6};
        default:return vesselAt(t,t).p;
       }
    }
    Wave wave(float now)const{return {origin(),now,speed,power,float(note),kind};}
    float pan()const{return src==1?.39f:(src==2?-.23f:(src==4?.67f:-.17f));}
    string sound()const{return string(kind<.5f?"tap":"back")+char('0'+note);}
};
constexpr float gate0=7.43f,gate1=25.19f,gate2=64.88f,gate3=99.84f;
constexpr float answer=53.36f;
inline vector<Cue> score(const Phrase& p){
    vector<Cue> sounds={
      {gate0,p.first,0,1.31f,33,0,.57f},
      {15.47f,3,0,.92f,35,0,.41f},
      {20.71f,1,0,.61f,31,3,.34f},
      {34.28f,0,0,.85f,32,0,.28f},
      {42.11f,5,0,.72f,29,0,.33f},
      {p.fourth(),p.last,1,1.43f,47,4,.69f},
      {gate2,p.scan,0,1.43f,37,0,.58f},
      {73.87f,3,1,1.27f,27,1,.47f},
      {80.33f,2,1,.83f,21,1,.33f},
      {gate3,p.confirm,0,1.46f,29,0,.59f},
      {104.22f,5,1,1.24f,28,2,.46f},
      {109.98f,2,1,.82f,39,1,.37f},
      {114.53f,6,1,.74f,39,2,.31f}
    };
    for(int i=0;i<3;i++){
       sounds.push_back({gate1+p.offset[i],p.note[i],0,.97f,30,0,.61f});
       sounds.push_back({answer+p.offset[i],p.note[i],1,1.22f,43,4,.61f});
       sounds.push_back({94.43f+p.offset[i],p.note[i],1,.81f,29,1,.485f});
    }
    std::sort(sounds.begin(),sounds.end(),[](auto& a,auto& b){return a.t<b.t;});
    return sounds;
}
inline Camera shot(float t,const Scene& s){
    V p=s.sub.p,w=s.whale.p,e=orbitEye(s.whale,s.t);
    Camera c;
    auto k=[&](float a,float b){float u=ramp(a,b,t);return mix(u,smooth(u),.29f);};
    if(t<7.43f){
       float u=k(0,7.43f);
       c={p+mix(V{5.3f,-1.57f,-4.25f},V{7.2f,-3.96f,-8.72f},u),
          p+mix(V{.29f,.01f,0},V{1.21f,-.68f,.21f},u),mix(36.f,47.f,u),.047f-.096f*u};
    }else if(t<14.92f){
       float u=k(7.43f,14.92f);
       c={mix(V{-214,-10,-20.2f},V{-199,-15,-19.2f},u),p+V{1.5f,1.65f-3*u,1},mix(73.f,64.f,u),-.069f+.106f*u};
    }else if(t<20.66f){
       float u=k(14.92f,20.66f);
       c={mix(V{-182,17,-19.5f},V{-161,19,-26},u),p+mix(V{11.4f,1,1},V{8,1,1},u),61,-.094f+.21f*u};
    }else if(t<25.05f){
       float u=k(20.66f,25.05f);
       c={mix(V{-187,-22,-6.5f},V{-175,-19,-6.2f},u),p+V{1.12f,1.4f,0},57,.047f};
    }else if(t<31.62f){
       float u=k(25.05f,31.62f);
       c={p+mix(V{.8f,-1.7f,-5.79f},V{1.88f,-2.36f,-5.78f},u),p+V{1.39f,.39f,1.02f},49,.012f-.074f*u};
    }else if(t<37.12f){
       float u=k(31.62f,37.12f);
       c={p+mix(V{-10.7f,-1.4f,1.05f},V{-11.6f,-2.4f,1.65f},u),p+V{4,1,-.08f},62,.05f-.11f*u};
    }else if(t<44.73f){
       float u=k(37.12f,44.73f);
       c={mix(V{-119,-12,-30},V{-100,-10,-35},u),p+V{4.6f,2.4f,3},55,.047f-.122f*u};
    }else if(t<50.68f){
       float u=k(44.73f,50.68f);
       c={p+mix(V{-10.8f,-4.7f,-5.62f},V{-11.8f,-4.1f,-7.39f},u),
          p+V{3,1.71f,1.09f},62,.11f-.062f*u};
    }else if(t<60.27f){
       float u=k(50.68f,60.27f);
       c={mix(V{-61,-.18f,-39},V{-42,-3.9f,-49},u),
          p+mix(V{9,1.41f,0},V{17,0,1},u),48,.024f-.074f*u};
    }else if(t<65){
       float u=k(60.27f,65);
       c={p+mix(V{3.21f,-.181f,-4.1f},V{1.16f,-.61f,-5.24f},u),p+V{.82f,0,.13f},38,-.036f};
    }else if(t<73.87f){
       float u=k(65,73.87f);
       c={p+mix(V{-13.4f,4.1f,-1.65f},V{-7.18f,-1.26f,-10.1f},u),
          mix(p+V{6.64f,.26f,4.3f},w+V{3.82f,-.48f,-1.27f},u),mix(52.f,56.f,u),.081f-.136f*u};
    }else if(t<84.1f){
       float u=k(73.87f,84.1f);
       c={mix(V{-16,-10,-68},V{-6,-3,-49},u),mix(V{10,-2,0},V{9,-1,0},u),mix(44.f,40.f,u),.021f+.04f*u};
    }else if(t<90.78f){
       float u=k(84.1f,90.78f);
       c={e+mix(V{-18,-3.7f,-13},V{-3.8f,.35f,-5.1f},u),e+mix(V{-4.8f,0,1.15f},V{-.6f,0,0},u),44,-.021f+.065f*u};
    }else if(t<93.12f){
       float u=k(90.78f,93.12f);
       c={e+mix(V{-.48f,.13f,-2.62f},V{-.22f,.04f,-1.14f},u),e+V{-.16f,.04f,-.48f},37,.042f+.04f*u};
    }else if(t<100.14f){
       float u=k(93.12f,100.14f);
       c={mix(e+V{-1.64f,-.28f,-1.14f},p+V{6.93f,.23f,-1.44f},u),p+V{-.1f,0,0},mix(19.f,33.f,u),-.02f};
    }else if(t<106.12f){
       float u=k(100.14f,106.12f);
       c={mix(V{-16,1,-62},V{-21,-9,-77},u),mix(V{3,1,-2},V{-3,1,-6},u),51,.042f-.062f*u};
    }else{
       float u=k(106.12f,122.83f);
       c={mix(V{-41,2,-108},V{3,-33,-171},u),
          mix(V{9,3,1},V{-23,24,-7},u),mix(53.f,50.f,u),-.081f+.107f*u};
    }
    c.eye+=V{.029f*cosf(s.t*.64f),.061f*sinf(s.t*.49f),.033f*cosf(s.t*.884f)}*
            (ease(90,89,t)+ease(94,95,t));
    return c;
}
inline Scene frame(float t,float anim){
    Scene s;s.t=anim;
    s.sub=vesselAt(t,anim);s.whale=mother(t,anim);s.calf=calfAt(t,anim);
    s.young=ease(101.6f,104.48f,t);s.visible=ease(65.81f,66.38f,t);
    s.whaleLight=.037f+.38f*ease(66.56f,70,t)+.68f*ease(71.25f,74.43f,t);
    s.gold=.016f*ease(73.94f,79,t)+.04f*ease(100,109,t);
    float quiet=ease(46,51,t)*ease(68,62,t);
    s.blue=(.32f+.75f*ease(4,14,t))*(1-.948f*quiet);
    s.abyss=.46f+.48f*quiet-.45f*ease(102,114,t);
    s.beams=1-.66f*quiet;
    s.snow=.84f-.36f*quiet;
    s.lanterns=.1f+.9f*ease(30,37,t)*ease(53,48,t);
    s.view=ease(92.71f,93.34f,t)*ease(100.16f,99.83f,t);
    s.exposure=1.12f+.16f*ease(64,83,t);
    s.fade=ease(.01f,1.47f,t)*ease(120.65f,115.13f,t)*(1-.99f*bell((t-93.115f)/.287f));
    s.cam=shot(t,s);
    return s;
}
inline Scene direct(float t,const vector<Cue>& events){
    Scene s=frame(t,t);
    for(auto& e:events)if(t>=e.t&&t-e.t<20)s.fire(e.wave(e.t));
    return s;
}
}
