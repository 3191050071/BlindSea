#pragma once
#include "mesh.h"
// Longitudinal loft. X grows from the rostrum towards the flukes.
namespace animal {
struct Station{float x,top,low,width;};
constexpr Station outline[]={
 {0,-1.72f,-1.78f,.05f},{.36f,-.86f,-2.62f,2.21f},{1.55f,.07f,-3.77f,4.51f},
 {4,1.22f,-5.45f,6.48f},{9,3.3f,-8.55f,8.65f},{16,5.78f,-10.62f,10.7f},
 {24,8.05f,-12.16f,12.1f},{31,10.2f,-12.9f,12.75f},{40,11.72f,-12.61f,13.36f},
 {50,12.04f,-11.78f,13.19f},{63,11.47f,-9.94f,12.08f},{76,10.04f,-7.1f,9.83f},
 {87,8.75f,-5.06f,7.28f},{100,6.28f,-3.5f,4.38f},{111,4.57f,-2.4f,2.76f},
 {121,3.17f,-1.66f,2.12f},{127,1.38f,-.67f,1.76f},{131,.51f,.46f,.04f}};
inline V section(float x){
 constexpr int n=int(std::size(outline));
 auto pt=[](int i){auto a=outline[clamp(i,0,n-1)];return V{a.top,a.low,a.width};};
 int i=0;while(i<n-2&&x>outline[i+1].x)i++;
 float a=outline[i].x,b=outline[i+1].x,t=sat((x-a)/(b-a));
 V A=pt(i),B=pt(i+1);
 V v=(B-pt(i-1))*((b-a)/(b-outline[max(0,i-1)].x)),u=(pt(i+2)-A)*((b-a)/(outline[min(i+2,n-1)].x-a));
 return mix(A,B,smooth(t))+v*(t*sq(1-t))-u*(sq(t)*(1-t));
}
inline float lip(float x){return 1.61f-.28f*bell((x-12)/11.f)+.31f*ease(16,27,x);}
inline V skin(float x,float a){
 V s=section(x);
 float top=s.x,low=s.y,w=s.z,theta=acosf(clamp(cosf(a),-1.f,1.f));
 float da=theta-lip(x);
 float chin=ease(31,24,x)*ease(0,1.4f,x);
 float edge=ease(0,4,x)*ease(129,108,x);
 float relief=.042f*chin*bell((da-.07f)*11)-.026f*chin*bell(da*35);
 relief+=.014f*bell((theta-1.425f)*6)*bell((x-24)*.32f);
 relief+=.009f*edge*sinf(a*4+x*.08f)+.002f*edge*sinf(x*1.11f+sin(a*6))*cosf(a*8);
 // Ventral pleats get closer at the chin and run back along the belly.
 float btm=(pi-theta)/(pi-lip(x));
 float ribs=cosf(btm*18*pi+.14f*sinf(x*.4f+theta*4));
 relief+=.0095f*ribs*ease(0,.08f,da)*ease(68,23,x);
 float y=(top+low)*.5f+(top-low)*.5f*cosf(a)*(1+relief);
 y+=.76f*bell(theta*5)*bell((x-16)/11)*edge;
 y+=1.1f*bell((theta-.05f)*3.8f)*bell((x-86)*.23f);
 float z=-w*sinf(a)*(1+relief)* (1-.10f*cosf(a)*ease(39,4,x));
 return {x,y,z};
}
constexpr float eyeX=24.45f,eyeAngle=1.445f;
inline V eye(){return skin(eyeX,eyeAngle)-Z*.18f;}
inline void loft(Surface& m){
 m.grid(454,240,[](float u,float v){
   float x=131*powf(u,1.42f),a=v*tau;
   return Vertex{skin(x,a),{},{x,a,0,u}};
 },false,false,true);
 Rng r(98338);
 for(float side:{-1.f,1.f}){
   auto at=[&](float x,float a,float offset=0){
     return skin(x,a*side)+V{0,cosf(a),-sinf(a)*side}*offset;
   };
   // A raised, asymmetric lower lip and the shadow above it.
   for(int l=0;l<3;l++){
     m.tube(144,10,[&](float u){
       float x=.1f+u*27.45f,rad=(.07f+.93f*ease(0,.2f,u))*ease(1,.85f,u);
       float delta=l==0?.013f:(l==1?.054f:-.037f);
       return std::pair{at(x,lip(x)+delta,l==0?.224f:.064f),rad*(l==0?.205f:(l==1?.17f:.105f))+.006f};
     },l==0?1.f:2.f,l*.35f);
   }
   V e=eye(); e.z*=side;
   // Orbital folds sweep toward the ear.
   for(int j=0;j<10;j++){
      float k=(j%2==0?1.f:-1.f);
      m.tube(60,6,[&](float u){
        float t=(u-.46f)*(6.2f+j*.61f);
        float delta=bell(t*.45f)*(.54f+.13f*j)+.03f*j;
        float a=eyeAngle+(delta*k+.24f*t+.09f*sinf(t*1.8f+j*.36f))*.0735f;
        return std::pair{at(eyeX+t,a,.046f),.015f+.025f*sinf(pi*u)};
      },2,j*.13f);
   }
   m.egg(e,{.86f,.555f,.49f},3,32,18);
   for(int j=0;j<3;j++){
     m.tube(56,8,[&](float u){
       float a=u*tau;
       V p=e+V{(.84f+.15f*j)*cosf(a),(.482f+j*.14f)*sinf(a)-.14f*cosf(a),(-.23f+.09f*j)*side};
       return std::pair{p,(.048f+.022f*sinf(a))};
     },j==0?2.f:8.f,float(j));
   }
   m.egg(e+V{-.15f,.034f,-.401f*side},{.304f,.275f,.146f},4,88,56);
   m.egg(e+V{-.205f,.035f,-.529f*side},{.188f,.18f,.062f},3,72,48);
   m.egg(e+V{-.283f,.16f,-.555f*side},{.029f,.029f,.019f},5,26,18);
   // Tubercles along the jaw and rostrum.
   for(int j=0;j<3;j++)for(int k=0;k<11;k++){
     float x=r.r(.74f,1.24f)+k*1.62f+r.s()*.29f;
     float t=(.08f+j*.331f)*lip(x)/1.27f+r.s()*.074f;
     float w=r.r(.064f,.258f)*ease(20,11,x)+.05f;
     m.egg(at(x,t,-w*.35f),{w*1.36f,w*.92f,w},8,9,7,r.f());
   }
   // Flexible pectoral hydrofoil. Cross sections grow narrow towards the tip.
   m.grid(152,48,[&](float s,float u){
     float b=u*tau,so=side;
     float bump=.95f*powf(max(0.f,sinf(s*18*pi)),4)*ease(.08f,.25f,s)*ease(.9f,.29f,s);
     float w=(2.2f+3.85f*bell((s-.25f)/.26f)+1.28f*bell((s-.67f)/.15f))*powf(max(.0001f,1-s),.36f)+.04f;
     float dep=(1.8f*expf(-s*3)+.42f)*powf(max(.0001f,1-s),.35f);
     float x=35.25f+s*(18+7*s)+cosf(b)*w-bump*powf(max(0.f,-cosf(b)),5);
     float y=-4.2f-24*s+11*sq(s)+1.3f*sinf(1.63f*pi*s);
     float z=10.15f+34*s-2.4f*sq(s);
     y+=dep*sinf(b)-.36f*w*cosf(b);
     z-=dep*.61f*sinf(b)+.32f*w*cosf(b);
     return Vertex{{x,y,-z*so},{},{s,b,6,side}};
   },side<0,false,true);
   // Trailing flukes with a fine scalloped edge and deep median notch.
   m.grid(148,40,[&](float s,float u){
     float a=u*tau,edge=ease(.93f,.995f,s);
     float w=(5.3f+2.93f*bell((s-.37f)*4.2f)-.92f*bell(s*16))*powf(1.0001f-s,.57f);
     float x=123.5f+8.85f*s+3.46f*s*s+w*cosf(a)+.38f*sinf(63*s)*max(0.f,cosf(a))*(1-edge);
     float y=.71f+sinf(pi*s)*2.9f-2*s*s+sinf(a)*(1.61f-.91f*s)*sqrtf(1.0001f-s)+.24f*w*cosf(a);
     return Vertex{{x,y,-side*s*27},{},{s,a,7,side}};
   },side<0,false,true);
 }
 m.grid(41,28,[](float s,float u){
    float a=u*tau;
    return Vertex{{84+7.8f*s+cosf(a)*8*powf(1.001f-s,1.9f),8.16f+5.88f*s,1.94f*sinf(a)*(1.001f-s)},{},{s,a,9,0}};
 },true,false,true);
}
inline void dust(Surface& m,int n){
  Rng r(58919);m.v.reserve(n);
  for(int i=0;i<n;i++){
    float u=r.f(),x=.1f+130*powf(u,1.37f),a=r.f()*tau;
    if(i%15==0){ x=r.r(1,32);a=(lip(x)+r.s()*.067f)*(r.s()>0?1:-1); }
    V p=skin(x,a),N=unit(cross(skin(x+.12f,a)-p,skin(x,a+.016f)-p));
    if(dot(N,V{0,cosf(a),-sinf(a)})<0)N=-N;
    float h=powf(r.f(),3.24f)*r.r(1.32f,5.79f);
    m.v.push_back({p,N,F(h,a,r.f(),r.f())});
  }
}
}
