#pragma once
#include "base.h"
struct Vertex{V p,n;F q;};
enum Layer :int { ROCK=0, CETACEAN=1, CRAFT=2, MEDUSA=3, BONES=4, CORAL=5, PELAGIC=6 };
struct Surface{
 vector<Vertex> v;
 vector<uint> f;
 void tri(uint a,uint b,uint c){f.insert(f.end(),{a,b,c});}
 template<class Eval> void grid(int nu,int nv,Eval eval,bool reversed=false,bool loopU=false,bool loopV=false){
    uint b=uint(v.size());
    for(int y=0;y<=nv;y++)for(int x=0;x<=nu;x++) v.push_back(eval(float(x)/nu,float(y)/nv));
    auto loc=[&](int x,int y){
      if(loopU){if(x<0)x+=nu;else if(x>nu)x-=nu;}
      if(loopV){if(y<0)y+=nv;else if(y>nv)y-=nv;}
      return b+clamp(y,0,nv)*(nu+1)+clamp(x,0,nu);
    };
    for(int y=0;y<=nv;y++)for(int x=0;x<=nu;x++){
      uint a=loc(x,y);
      if(len2(v[a].n)<.001f){
        V du=v[loc(x+1,y)].p-v[loc(x-1,y)].p,dv=v[loc(x,y+1)].p-v[loc(x,y-1)].p;
        v[a].n=unit(cross(du,dv))*(reversed?-1.f:1.f);
      }
      if(x<nu&&y<nv){
        uint c=a+nu+1,d=c+1;
        if(!reversed){tri(a,a+1,c);tri(c,a+1,d);}else{tri(a,c,a+1);tri(c,d,a+1);}
      }
    }
 }
 template<class Func> void tube(int n,int m,Func path,float material,float var=0,bool cap=false){
    vector<V> a(n+1),r(n+1),s(n+1); vector<float>w(n+1);
    for(int i=0;i<=n;i++){auto [p,rad]=path(float(i)/n);a[i]=p;w[i]=rad;}
    for(int i=0;i<=n;i++){
      V d=unit(a[min(n,i+1)]-a[max(0,i-1)]);
      r[i]=i?unit(cross(s[i-1],d)):side(d);
      s[i]=cross(d,r[i]);
    }
    grid(n,m,[&](float u,float v){
      int i=int(u*n+.5f);V N=r[i]*cosf(v*tau)+s[i]*sinf(v*tau);
      return Vertex{a[i]+N*w[i],N,{u,v,material,var}};
    },true,false,true);
    if(cap){
      uint b=uint(v.size())-(n+1)*(m+1);
      for(int j:{0,n}){uint c=uint(v.size());v.push_back({a[j],unit(a[j]-a[j?j-1:1]),{.5f,.5f,material,var}});
        for(int i=0;i<m;i++)tri(c,b+j+i*(n+1),b+j+(i+1)*(n+1));}
    }
 }
 void rod(V a,V b,float radius,float m,int slices=12,float var=0){
    tube(1,slices,[&](float u){return std::pair{mix(a,b,u),radius};},m,var,true);
 }
 void ring(V p,V dir,float radius,float size,float m,int slices=44,int sides=8){
    V a=side(dir),b=cross(dir,a);
    tube(slices,sides,[&](float u){return std::pair{p+radius*(a*cosf(tau*u)+b*sinf(tau*u)),size};},m);
 }
 void egg(V p,V radius,float m,int slices=24,int bands=16,float var=0,Basis b={}){
    grid(slices,bands,[&](float u,float v){
       float a=tau*u,h=pi*(v-.5f);V d{cosf(a)*cosf(h),sinf(h),sinf(a)*cosf(h)};
       V N=unit(b.mul({d.x/radius.x,d.y/radius.y,d.z/radius.z}));
       return Vertex{p+b.mul(d*radius),N,{u,v,m,var}};
    },true,true);
 }
 void box(V p,V size,float m,Basis b={},float var=0){
   for(int k=0;k<3;k++)for(int sign:{-1,1}){
     V axes[3]={b.i*size.x*.5f,b.j*size.y*.5f,b.k*size.z*.5f};
     V N=axes[k]*float(sign),a=axes[(k+1)%3]*float(sign),d=axes[(k+2)%3];
     grid(1,1,[&](float u,float v){return Vertex{p+N+a*(2*u-1)+d*(2*v-1),unit(N),{u,v,m,var}};});
   }
 }
};
struct Wave{
 V p{};float born=-500;
 float speed=36,power=1,tone=0,type=0;
};
using Constellation=std::shared_ptr<const vector<Vertex>>;
struct Scene{
 Constellation ink;float inkAge=0;
 Camera cam;
 Basis whale=Basis::from({0,0,0}),sub=Basis::from({-16,-2,-2});
 Basis calf{};float young=0;
 float t=0,exposure=1,whaleLight=1,visible=1,blue=1,gold=0,abyss=0,lanterns=1,snow=1;
 float jitterX=0,jitterY=0,musical=0;
 float view=0,beams=1,roll=0,bars=0,fade=1,grain=.55f;
 array<Wave,16> waves{};
 void fire(Wave w){for(auto& a:waves)if(t-a.born>20||a.born<-50){a=w;return;}
    *std::min_element(waves.begin(),waves.end(),[](const auto& a,const auto& b){return a.born<b.born;})=w;}

};
struct Params{
 F eye,forward,right,up;
 F sub,subx,suby,subz,whale,wx,wy,wz;
 F tone,water,style,lens;
 F pulse[16],extra[16];
};
struct ObjectCB{F ix,jy,kz,at,parm;};
