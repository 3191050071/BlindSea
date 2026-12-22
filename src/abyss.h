#pragma once
#include "mesh.h"
namespace abyss {
constexpr float graveX=-151, graveZ=-8;
inline float chasm(float x){return -6.f+4*sinf(x*.034f)+6*sinf(.022f*x-1.3f);}
inline float bed(float x,float z){
 float nc=noise(x*.013f+30,z*.014f+90)-.5f;
 float shape=noise(x*.053f+2,z*.043f)-.5f;
 float fine=noise(x*.14f+74,z*.17f)-.5f;
 float d=z-chasm(x);
 float front=ease(-38,-109,d);
 float back=ease(17,76,d);
 float right=ease(141,219,x);
 float left=ease(-216,-303,x);
 float frontNotch=1-.86f*bell((x-34)/86);
 float walls=sat(back+.79f*front*frontNotch+left+right);
 float stone=38+nc*56+shape*19+fine*6;
 float y=-62+walls*stone+nc*17+shape*6+fine*1.94f;
 y-=ease(22,73,d)*ease(-176,-45,x)*19;
 float bones=ease(1.2f,.47f,len(V{(x-graveX)/62,0,(z-graveZ)/35}));
 y=mix(y,-30.f+shape*3.22f+fine*1.73f,bones);
 y+=12*bell((x+216)/21)*bell((z+6)/41);
 y+=9*bell((x-52)/38)*bell((z-21)/28);
 return y;
}
inline void terrain(Surface& m){
 m.grid(516,351,[](float u,float v){
    float x=-358+664*u,z=-231+502*v;
    float y=bed(x,z);
    float a=noise(x*.17f,z*.16f);
    return Vertex{{x+.87f*a,y,z+.92f*a},{},{x,z,0,a}};
 },true);
}
inline void outcrop(Surface& m,Rng& rnd,V p,float w,float h,int count,float jag){
 float angle=rnd.r(-.45f,.45f);
 float scale=rnd.r(.46f,1.13f);
 int around=14+min(16,int(w*.72f));
 for(int j=0;j<count;j++){
   V q=p;float r=w,y=h;
   if(j){
     float pos=j*2.39996f+rnd.s()*.53f,dis=rnd.r(.46f,1.04f);
     q+=V{cosf(pos),0,sinf(pos)*scale}*(w*dis);
     r*=rnd.r(.141f,.54f);y=h*(1.05f-dis*rnd.r(.27f,.96f));
   }
   float a=rnd.r(-1.21f,1.21f),b=rnd.f();
   V tilt{rnd.s()*.054f+angle*.17f,0,rnd.s()*.057f};
   int sides=j?9:around,bands=j?9:17;
   m.grid(sides,bands,[&](float u,float v){
      float d=tau*u;
      float phase=a+d;
      float k=v*1.2f-.2f;
      float f=1-.27f*k-.34f*ease(.87f,1,v);
      float stripe=cosf(d*5+a)+.53f*sinf(d*7);
      float t=sinf(v*15+b*31)+.8f*cosf(v*31+stripe);
      float radial=f+.079f*stripe+.058f*t+.091f*cosf(phase*3-v*4);
      radial*=1-ease(.921f,1,v);
      float Y=y*(1-powf(max(0.f,1-k),1.24f))+jag*r*(.094f*sinf(d*3+v*3)+.126f*cosf(d+v*2)+.042f*stripe)*sin(pi*v);
      V pt=q+V{cosf(phase),0,sinf(phase)*scale}*(r*radial)+::Y*Y+tilt*Y;
      return Vertex{pt,{},{u,v,1,b}};
   },true,true,false);
 }
}
struct Arch{V p;float yaw,r,h,w;};
constexpr Arch archs[]={
 {{-207,-43,10},-.1f,28,72,5.9f},
 {{-223,-39,25},.17f,32,58,4.6f},
 {{-79,-58,31},-.39f,41,51,5.4f},
 {{87,-51,39},.22f,42,41,3.8f},
 {{73,-57,42},.16f,33,31,3.6f}
};
inline void pillars(Surface& m){
 Rng r(18218);
 for(int j=0;j<168;j++){
   float x=r.r(-300,266),z=r.r(42,168);
   if(j>120)z=r.r(-134,-62);
   float w=r.r(9,27),h=r.r(14,52);
   float f=bed(x,z);
   float top=min(z>0?17.f:-16.f,f+h);
   if(x>-68&&x<170&&z<0)top=min(-39.f,top);
   if(x>-77&&x<170&&z>0){
     top=min(top, -23.f+min(33.f,(z-34)*.46f)+r.s()*4);
   }
   if(z<69&&x<75&&x>-116)top=min(-13.f,top);
   if(z<0&&x<16&&x>-200)top=min(-22.f,top);
   outcrop(m,r,{x,min(-61.f,f-21),z},w,top-min(-61.f,f-21),5,1.5f);
 }
 // Tall basalt colonnades bound the deep central cleft.
 for(int k=0;k<9;k++){
   float x0=-184+k*40+r.s()*10,z0=r.r(39,86);
   float top=r.r(-34,-22);
   if(k==5||k==7)top=-13;
   for(int l=0;l<42;l++){
      float a=r.f()*tau,dis=r.r(0,24);
      float xx=x0+cosf(a)*dis,zz=z0+sinf(a)*dis*.72f;
      if(xx>-120&&xx<-61)zz+=20;
      float d=r.r(1.25f,4.42f);
      float high=top-dis*.78f+r.s()*3;
      if(l<3)high+=r.r(4,9);
      if(xx>-15&&xx<130&&zz<51)high=min(high,-26.f);
      V p{xx,-74,zz};float twist=r.s()*.17f,width=r.r(.75f,1.21f);
      m.grid(8,8,[&](float u,float v){
         float phi=u*tau+twist;
         float h=(v*1.28f>1?(.986f+v*.014f):v*1.27f);
         float w=d*(1-.072f*h+.093f*cosf(v*13+phi*3))*(1-ease(.85f,1,v));
         V a=p+V{w*cosf(phi)+twist*v*4,mix(0.f,high+74,h),w*width*sinf(phi)};
         return Vertex{a,{},{u,v,3,h}};
      },true,true);
   }
 }
 for(int j=0;j<145;j++){
   float x=r.r(-268,178),z=r.r(-38,38);
   if(abs(z+9)<14&&x<-113)continue;
   float w=r.r(2,13),y=bed(x,z)-3;
   outcrop(m,r,{x,y,z},w,min(r.r(.46f,1.69f)*w,-25-y),3,1);
 }
 for(int j=0;j<38;j++){
   float x=r.r(-258,-185),z=(j%2)?r.r(18,44):r.r(-51,-30);
   outcrop(m,r,{x,-58,z},r.r(3.3f,11),r.r(58,123),5,.84f);
 }
 for(auto a:archs){
   Basis b=Basis::from(a.p,a.yaw);
   auto path=[&](float u){return b.pos({cosf(u*pi)*a.r,sinf(u*pi)*a.h,3*cosf(u*3*pi)});};
   m.tube(90,19,[&](float u){
     return std::pair{path(u),a.w*(.93f+.11f*cosf(u*18*pi)+.09f*sinf(67*u)+.065f*cosf(132*u)+.21f*sq(cosf(u*pi)))};
   },2,0);
   for(int i=0;i<70;i++){
     float u=r.f();
     V p=path(u)+r.dir()*a.w*.75f;
     m.egg(p,r.sv()*a.w*.241f+V{.34f,.61f,.43f}*a.w,2,8,6);
   }
 }
}
inline V backbone(float u){
 return {graveX+81*(u-.43f),-9.6f-sq(u-.25f)*32+1.2f*sinf(u*6),graveZ+sin(4*u)*2.1f+12*ease(.43f,.81f,u)};
}
inline void grave(Surface& m){
 Rng r(722796);
 for(int i=0;i<35;i++){
    float u=i/34.f;
    V spine=backbone(u);float size=1.76f*(1-.62f*sq(u));
    V axis=backbone(u+.01f)-backbone(u-.01f);
    Basis b=Basis::from(spine,atan2f(axis.z,axis.x),-.7f*(u-.21f),sinf(u*6)*.24f);
    m.egg(spine,{1.115f,size,size*.942f},0,18,12,u,b);
    m.ring(spine,b.i,size*.945f,.21f,1,22,6);
    m.tube(13,7,[&](float t){
       return std::pair{b.pos({t*t*2,size*(.77f+t*1.77f),.38f*sinf(4*t)}),size*(.36f-.24f*t)};
    },0,u,true);
    for(float side:{-1.f,1.f}){
      m.tube(9,7,[&](float t){
        return std::pair{b.pos({.83f*t,size*(.25f+.42f*sinf(t*2.41f)),side*(size*(.66f+t*1.41f))}),size*(.27f+.077f*cosf(t*pi*2))};
      },0,u,true);
      if(i>15||i==3||i==14||(side>0&&i==9))continue;
      float h=(15.9f+5.4f*sinf(i*.19f))*r.r(.94f,1.06f);
      float span=8+2.1f*sinf(i*.237f)+r.s()*.41f;
      float broken=r.f()<.17f?r.r(.39f,.81f):1;
      m.tube(42,12,[&](float t){
         float a=t*broken*2.31f+.14f;
         V p{(.31f+.069f*i)*t+5*t*t,1.1f-h*(1-cosf(a))*.642f,side*(1.5f+span*sinf(a))};
         return std::pair{b.pos(p),(.679f+.25f*bell((t-.045f)*18)-.45f*t+.06f*cosf(a*8))*(1-.27f*u)};
      },0,u,true);
    }
 }
 // Collapsed skull lying at the entrance. Its mandibles have fallen apart.
 for(float side:{-1.f,1.f}){
   m.tube(45,12,[&](float t){
      return std::pair{V{-211+24*t,-29.5f+2.55f*sinf(2.15f*t),graveZ+side*(3+10*sinf(1.78f*t))},.42f+t*.81f};
   },1,1,true);
   m.tube(36,12,[&](float t){
     return std::pair{V{-197+11*t,-28+13.6f*t,graveZ+side*(1.7f+3*sinf(t*2.53f))},.56f+1.09f*sinf(t*2.66f)};
   },1,1,true);
 }
 for(int i=0;i<89;i++){
   float x=r.r(-187,-100),z=graveZ+(r.s()>0?1.f:-1.f)*r.r(7,16);
   V a{x,bed(x,z),z};
   m.rod(a,a+r.dir()*r.r(1.41f,5),r.r(.13f,.43f),0,7);
 }
}
struct Garden{V base;int count;float width,size;};
constexpr Garden gardens[]={
 {{-176,-28,-11},18,10,2.3f},{{-158,-28,2},18,9,3.4f},{{-122,-29,-16},21,12,3.7f},
 {{-84,-42,14},30,14,5.6f},{{-33,-45,26},16,14,5.1f},{{25,-48,28},35,25,5.4f},
 {{-205,-28,17},26,9,6.3f},{{-100,-34,-9},18,11,3.f}
};
inline void fans(Surface& m){
 Rng r(7229341);
 for(auto g:gardens)for(int i=0;i<g.count;i++){
    V a=g.base+r.sv()*g.width;a.y=bed(a.x,a.z)-.45f;
    float h=g.size*r.r(.42f,1.7f);
    float tint=r.f();
    V sideAxis=unit(V{1,0,r.s()*1.92f});
    auto branch=[&](auto&& self,V p,float angle,float size,int depth)->void{
       V dir=unit(Y*cosf(angle)+sideAxis*sinf(angle)+r.dir()*.2f);
       V end=p+dir*size;
       float w=(.015f+depth*.035f)*h*.191f;
       m.tube(2,4,[&](float u){return std::pair{mix(p,end,u)+dir*(sinf(u*pi)*.04f),w*(1-.35f*u)};},float(depth),tint);
       if(depth>0){
         self(self,end,angle+r.r(-.24f,.42f),size*r.r(.58f,.92f),depth-1);
         self(self,mix(p,end,r.r(.48f,.95f)),angle+r.r(.39f,.95f)*(r.s()<0?-1:1),size*r.r(.57f,.93f),depth-1);
       }
    };
    branch(branch,a,r.s()*.61f,h*.41f,5);
 }
}
}
