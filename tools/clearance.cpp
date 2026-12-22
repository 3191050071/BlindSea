#include "../src/abyss.h"
#include "../src/director.h"
#include <iomanip>
#include <iostream>
struct Hit {float d2=1e20f;int i=-1;V p;};
V nearest(V p,V a,V b){
 V ab=b-a;return a+ab*sat(dot(p-a,ab)/max(1e-9f,len2(ab)));
}
V pointTri(V p,V a,V b,V c){
 V n=cross(b-a,c-a);float w=dot(n,n);
 if(w>.0000001f&&dot(n,cross(b-a,p-a))>=0&&dot(n,cross(c-b,p-b))>=0&&dot(n,cross(a-c,p-c))>=0)
    return p+n*(dot(n,a-p)/w);
 V x=nearest(p,a,b),y=nearest(p,b,c),z=nearest(p,c,a);
 return len2(p-x)<len2(p-y)?(len2(p-x)<len2(p-z)?x:z):(len2(p-y)<len2(p-z)?y:z);
}
struct Tri{V a,b,c,lo,hi;int first;};
struct Event{
 V eye,ship,dir;float d;float time;Hit cam,craft,los;
};
inline bool inside(V p,V a,V b){return p.x>=a.x&&p.x<=b.x&&p.y>=a.y&&p.y<=b.y&&p.z>=a.z&&p.z<=b.z;}
inline bool intersects(V o,V d,V a,V b,V c){
 V edge=b-a,e=c-a,r=cross(d,e);
 float det=dot(edge,r);if(abs(det)<1e-8)return false;float inv=1/det;
 V s=o-a;float u=inv*dot(s,r);if(u<0||u>1)return false;
 V q=cross(s,edge);float v=inv*dot(d,q);if(v<0||u+v>1)return false;
 float t=inv*dot(e,q);return t>0&&t<1;
}
int main(){
 vector<Event> events;
 for(int j=0;j<530;j++){
    float t=j/12.f;if(t<=7)continue;
    auto s=film::frame(t,t);
    events.push_back({s.cam.eye,s.sub.p,s.sub.p-s.cam.eye,len(s.sub.p-s.cam.eye),t});
 }
 for(auto maker:{abyss::pillars,abyss::grave}){
   Surface m;maker(m);
   for(uint j=0;j<m.f.size();j+=3){
      uint k=m.f[j];V a=m.v[k].p,b=m.v[m.f[j+1]].p,c=m.v[m.f[j+2]].p;
      V lo{min({a.x,b.x,c.x}),min({a.y,b.y,c.y}),min({a.z,b.z,c.z})};
      V hi{max({a.x,b.x,c.x}),max({a.y,b.y,c.y}),max({a.z,b.z,c.z})};
      if(hi.x<-245||lo.x>-60||hi.y<-39||hi.z<-43||lo.z>10)continue;
      V margin{5,5,5};lo-=margin;hi+=margin;
      for(auto& e:events){
         auto test=[&](Hit& h,V p){
            if(!inside(p,lo,hi))return;
            V q=pointTri(p,a,b,c);
            if(float v=len2(q-p);v<h.d2)h={v,(int)k,q};
         };
         test(e.cam,e.eye);test(e.craft,e.ship);
         if(intersects(e.eye,e.dir,a,b,c)){e.los={0,(int)k,a};}
      }
   }
   std::cout<<(maker==abyss::grave?"Grave":"Rock")<<std::endl;
   for(auto& e:events){
      if(e.cam.d2<2.5f*2.5f||e.craft.d2<1.94f*1.94f||e.los.i>=0){
        std::cout<<std::format("t {:5.2f} cam {:5.2f} id {:6}  boat {:5.2f} id {:6}   blocked {} camXYZ {:.1f} {:.1f} {:.1f} P {:.1f} {:.1f} {:.1f} \n",e.time,min(999.f,sqrt(e.cam.d2)),e.cam.i,min(999.f,sqrt(e.craft.d2)),e.craft.i,e.los.i,e.eye.x,e.eye.y,e.eye.z,e.ship.x,e.ship.y,e.ship.z);
      }
      e.cam={};e.craft={};e.los={};
   }
 }
}
