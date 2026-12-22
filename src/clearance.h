#pragma once
#include "leviathan.h"
namespace space {
inline V nearest(V p,V a,V b){
    V ab=b-a;return a+ab*sat(dot(p-a,ab)/max(1e-9f,len2(ab)));
}
inline V pointOnFace(V p,V a,V b,V c){
    V n=cross(b-a,c-a);float w=len2(n);
    if(w>.0000001f&&dot(n,cross(b-a,p-a))>=0&&dot(n,cross(c-b,p-b))>=0&&dot(n,cross(a-c,p-c))>=0)
      return p+n*(dot(n,a-p)/w);
    V x=nearest(p,a,b),y=nearest(p,b,c),z=nearest(p,c,a);
    return len2(p-x)<len2(p-y)?(len2(p-x)<len2(p-z)?x:z):(len2(p-y)<len2(p-z)?y:z);
}
// Only interactive windows need a collision index. Buckets contain references
// to nearby triangles of the same skeletal and basalt meshes used for rendering.
struct Index{
    struct Face{V a,b,c;};
    vector<Face> faces;
    std::unordered_map<int,vector<uint>> cells;
    static int coord(float x){return int(floorf(x*.25f));}
    static int id(int x,int y,int z){return x+256*y+32768*z;}
    void read(const Surface& m){
       for(size_t i=0;i<m.f.size();i+=3){
          V a=m.v[m.f[i]].p,b=m.v[m.f[i+1]].p,c=m.v[m.f[i+2]].p;
          V lo{min({a.x,b.x,c.x}),min({a.y,b.y,c.y}),min({a.z,b.z,c.z})};
          V hi{max({a.x,b.x,c.x}),max({a.y,b.y,c.y}),max({a.z,b.z,c.z})};
          if(hi.x<-223||lo.x>129||hi.y<-45||lo.y>52||hi.z<-35||lo.z>20)continue;
          if(len2(cross(b-a,c-a))<1e-8f)continue;
          uint index=uint(faces.size());faces.push_back({a,b,c});
          for(int z=coord(lo.z);z<=coord(hi.z);z++)
           for(int y=coord(lo.y);y<=coord(hi.y);y++)
            for(int x=coord(lo.x);x<=coord(hi.x);x++)cells[id(x,y,z)].push_back(index);
       }
    }
    V safe(V p,V old,float radius=1.91f)const{
       for(int pass=0;pass<5;pass++){
          float closest=sq(radius);V d{};
          for(int z=coord(p.z-radius);z<=coord(p.z+radius);z++)
           for(int y=coord(p.y-radius);y<=coord(p.y+radius);y++)
            for(int x=coord(p.x-radius);x<=coord(p.x+radius);x++){
              auto b=cells.find(id(x,y,z));if(b==cells.end())continue;
              for(auto i:b->second){
                 auto& f=faces[i];
                 V delta=p-pointOnFace(p,f.a,f.b,f.c);
                 if(len2(delta)<closest){closest=len2(delta);d=delta;}
              }
            }
          if(closest>=radius*radius-.00001f)break;
          if(closest<.000001f)return old;
          p+=unit(d)*(radius-sqrtf(closest)+.0025f);
       }
       return p;
    }
};
// Spheres along the animated spine keep the camera outside the moving animal.
// Smooth blending where a viewing ray just grazes the curved surface.
struct Body{
    struct Orb{V center;float radius;};
    array<Orb,23> shell;
    Body(Basis b,float t,bool calf=false){
       float size=len(b.i),swim=calf?t*1.33f+4.39f:t;
       int j=0;
       for(float x:{4.f,8.f,13.f,18.f,24.f,30.f,38.f,46.f,54.f,62.f,70.f,78.f,85.f,91.f,97.f,103.f,108.f,113.f,117.f,121.f,125.f,129.f,132.f}){
          V shape=animal::section(min(130.f,x));
          float r=max((shape.x-shape.y)*.5f,shape.z);
          r=min(r,x+.16f);
          float a=sat((x-25)/103.f),phase=swim*.652f-x*.047f;
          V c{x,.5f*(shape.x+shape.y),0};
          c.y+=sinf(phase)*(1.02f+sq(a)*15.9f)*ease(4,78,x)+.56f*sinf(t*.482f-.3f);
          c.z+=cosf(phase*.818f+.51f)*(.46f+sq(a)*9.2f)*ease(0,72,x);
          c.x-=2.84f*sq(a)*sq(cosf(phase));
          shell[j++]={b.pos(c),size*(r+.48f)};
       }
    }
    V resolve(V p,float gap)const{
       for(int i=0;i<5;i++){
          float shift=0;V normal;
          for(auto& a:shell){
             V v=p-a.center;float d=len(v);
             float amount=a.radius+gap-d;
             if(amount>shift){shift=amount;normal=d>.00001f?v/d:-Z;}
          }
          if(shift<=.001f)break;
          p+=normal*shift;
       }
       return p;
    }
    float view(V p,V dir,float dist)const{
       float reach=dist;
       for(auto& b:shell){
          V delta=b.center-p;
          float along=dot(delta,dir);if(along<=0)continue;
          float side=sqrtf(max(0.f,len2(delta)-along*along));
          float r=b.radius+1.24f;
          if(side>r+3.65f)continue;
          float entry=along-sqrtf(max(0.f,sq(r)-sq(side)));
          float u=ease(r+3.65f,r-.18f,side);
          reach=min(reach,mix(dist,max(2.37f,entry),u));
       }
       return reach;
    }
};
}
