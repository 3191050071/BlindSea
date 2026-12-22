#pragma once
#include "mesh.h"
namespace life {
inline void bellShape(Surface& m,bool detailed){
 Rng r(98236);
 for(int layer=0;layer<(detailed?2:1);layer++){
    m.grid(detailed?140:72,detailed?31:15,[&](float u,float v){
      float a=u*tau,t=v*1.97f;
      float d=1+.019f*sinf(16*a)+.044f*cosf(8*a+.5f*t);
      float w=d*sinf(t)*(1-.173f*layer);
      float y=.78f*cosf(t)+(.061f*cosf(16*a)+.03f*sin(32*a))*sq(v)*v;
      return Vertex{{cosf(a)*w,y*(1-.11f*layer),sinf(a)*w},{},{u,v,float(layer),0}};
    },false,true,false);
 }
 for(int j=0;j<(detailed?4:1);j++){
   float f=j*tau*.25f+.42f;
   V a{cosf(f),0,sinf(f)};
   m.egg(a*.285f+Y*.226f,{.135f,.097f,.207f},2,detailed?17:8,8,.64f,Basis::from({},f));
 }
 // Ribbon-like oral arms, each with a ruffled edge.
 for(int j=0;j<(detailed?8:4);j++){
    float a=j*tau/8,l=r.r(1.58f,3.06f),phase=r.f();
    m.grid(detailed?47:20,4,[&](float u,float v){
       float f=a+1.33f*u+sinf(u*6.23f+j)*.461f+.31f*sinf(24*u+a*3)*v;
       float width=.191f+.176f*u+.131f*sinf(7*u+phase*3)+.275f*(v-.5f)*(1-u);
       float y=.146f-l*u+.059f*cosf(39*u+v*7.12f+a);
       return Vertex{{cosf(f)*width,y,sinf(f)*width},{},{u,v,3,phase}};
    });
 }
 int threads=detailed?37:14;
 for(int j=0;j<threads;j++){
    float a=j*tau/threads,phase=r.f();
    float length=r.r(2.23f,5.62f),radius=r.r(.0062f,.014f)*(detailed?1:1.78f);
    m.tube(detailed?48:23,3,[&](float u){
       float f=a+.11f*sinf(11*u+phase*7)+.343f*u;
       float w=.88f-.3f*sinf(u*3.4f)+.36f*u+.09f*cosf(12*u+a);
       return std::pair{V{w*cosf(f),-.231f-length*u,w*sinf(f)},radius*(1-.69f*u)};
    },4,phase);
 }
}
struct Jelly{
 V p;float size,phase,kind,lean;
 Basis pose(float t)const{
    V c=p+V{1.23f*cosf(.253f*t+phase*9),2.2f*sinf(.134f*t+phase*29),.662f*cosf(.35f*t+phase*9)};
    return Basis::from(c,phase*tau+t*.046f,lean+.14f*sin(t*.282f+phase*5),.18f*sinf(t*.24f+phase*4),size);
 }
};
inline vector<Jelly> swarm(){
 vector<Jelly> result={
  {{-94,1,-4},4.13f,.67f,.1f,-.19f},
  {{-80,-10,-3},2.65f,.22f,.99f,.21f},{{-105,-7,-8},1.66f,.85f,.48f,.22f},
  {{-87,4,4},2.13f,.91f,.74f,.17f},{{-72,8,-7},3.16f,.59f,.35f,-.24f},
  {{-99,-11,1},2.61f,.33f,.44f,.16f}
 };
 Rng r(893267);
 for(int j=0;j<92;j++){
   V p{r.r(-121,-59),r.r(-36,27),r.r(-12,46)};
   if(abs(p.z+10)<7&&abs(p.y+9)<9)p.z+=16;
   result.push_back({p,r.r(.48f,2.9f),r.f(),r.f(),r.s()*.54f});
 }
 for(int j=0;j<31;j++){
   V p{r.r(-142,-96),r.r(-23,-5),r.r(-11,16)};
   result.push_back({p,r.r(.15f,.69f),r.f(),r.f(),r.s()*.54f});
 }
 return result;
}
inline void school(Surface& m){
 // One packed set of independent swimmers. Each vertex retains its school coordinates.
 Rng r(8695);
 struct Shoal{V p; float len,width,height,size;int n;};
 for(Shoal g:{
  Shoal{{-33,-8,-3},33,11,6,.41f,1170},{{-98,-15,-6},24,8,5,.3f,530},
  {{-156,-14,-10},18,4,4,.29f,490},{{-205,9,-5},28,9,6,.44f,480},
  {{16,-16,7},42,9,4,.42f,865},{{57,13,23},33,7,5,.38f,720},
  {{-18,12,5},26,6,4,.26f,518},{{-56,-28,-13},19,8,6,.47f,480}
 }){
   for(int j=0;j<g.n;j++){
      V o=r.dir()*powf(r.f(),.471f);
      V p=g.p+o*V{g.len,g.height,g.width}+Y*(sinf(o.x*3.5f)*g.height);
      float size=g.size*r.r(.51f,1.31f),phase=r.f(),warm=r.f();
      uint b=uint(m.v.size());
      auto vert=[&](V v){m.v.push_back({p,v,{size,phase,warm,g.p.x}});};
      vert({.52f,.016f,0});
      for(int k=0;k<3;k++){
         float x=(k==0?.303f:k==1?.042f:-.31f);
         float height=k==0?.072f:k==1?.113f:.023f;
         for(int s=0;s<6;s++)vert({x,height*cosf(tau*s/6),height*sinf(tau*s/6)*.631f});
      }
      for(int k=0;k<6;k++){
        uint u=b+1+k,v=b+1+(k+1)%6;
        m.tri(b,u,v);
        for(int s=0;s<2;s++){
           m.tri(u,v,u+6);m.tri(v,v+6,u+6);u+=6;v+=6;
        }
      }
      vert({-.551f,.142f,0});vert({-.461f,0,0});vert({-.543f,-.127f,0});
      m.tri(b+13,b+19,b+20);m.tri(b+13,b+20,b+16);m.tri(b+16,b+20,b+21);
      vert({-.12f,.173f,0});m.tri(b+7,b+22,b+13);
      vert({-.14f,-.063f,.13f});vert({-.14f,-.063f,-.13f});
      m.tri(b+8,b+23,b+9);m.tri(b+11,b+24,b+12);
   }
 }
}
}
