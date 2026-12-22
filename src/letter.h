#pragma once
#include "audio.h"

// The original stroke and the whale live in different coordinate systems.
// A particle stores a position in each. The vertex shader animates their travel.
namespace mail {
constexpr float duration=18.f,still=6.56f;
enum Phase{Write,Showing,Delivered};
struct Draft {
    vector<vector<V>> paths;
    size_t count=0;
    void clear(){paths.clear();count=0;}
    static float unitSize(float W,float H){return min(H*.613f,W*.41f);}
    static V cursor(float x,float y,float W,float H){
       float f=unitSize(W,H);
       return {(x-W*.5f)/f,(H*.482f-y)/f,0};
    }
    void undo(){
        if(paths.empty())return;
        count-=paths.back().size();paths.pop_back();
    }
    bool add(V p,bool first){
        if(count>=48000||first&&paths.size()>=440)return false;
        if(first||paths.empty())paths.emplace_back();
        auto& a=paths.back();
        if(!a.empty()&&len2(a.back()-p)<.000008f)return false;
        a.push_back(p);++count;return true;
    }
    void example(){
        clear();
        // A curling wave with a paper boat and a small offshore sun.
        auto curve=[&](V p,V a,V b,V c){
           for(int i=0;i<=110;i++){
              float u=i/110.f,v=1-u;
              add(p*(v*v*v)+a*(3*v*v*u)+b*(3*v*u*u)+c*(u*u*u),i==0);
           }
        };
        auto stroke=[&](std::initializer_list<V> pts){
           bool initial=true;for(auto p:pts){add(p,initial);initial=false;}
        };
        curve({-.87f,-.19f,0},{-.53f,.099f,0},{-.31f,-.53f,0},{.115f,-.235f,0});
        curve({.115f,-.235f,0},{.367f,-.039f,0},{.57f,-.039f,0},{.866f,-.18f,0});
        curve({-.78f,-.268f,0},{-.549f,-.118f,0},{-.361f,-.48f,0},{-.073f,-.376f,0});
        curve({.127f,-.348f,0},{.348f,-.166f,0},{.557f,-.166f,0},{.674f,-.216f,0});
        stroke({{-.469f,-.06f,0},{-.115f,.016f,0},{-.223f,.413f,0},{-.469f,-.06f,0}});
        stroke({{-.149f,.387f,0},{.148f,.112f,0},{-.055f,.072f,0},{-.149f,.387f,0}});
        stroke({{-.565f,-.131f,0},{.267f,.054f,0},{.115f,-.142f,0},{-.181f,-.219f,0},{-.565f,-.131f,0}});
        stroke({{-.39f,-.121f,0},{.106f,-.004f,0}});
        for(int i=0;i<=112;i++){
           float a=i*tau/112;add({.508f+.115f*cosf(a),.213f+.115f*sinf(a),0},i==0);
        }
        for(int j=0;j<2;j++){
           V b={-.73f+j*.164f,.198f+j*.127f,0};
           stroke({b+V{-.076f,.036f,0},b+V{-.038f,.033f,0},b,b+V{.04f,.064f,0},b+V{.086f,.078f,0}});
        }
    }
    Constellation develop()const{
        if(!count)return {};
        V low{20,20,0},high{-20,-20,0};
        struct Span{V a,b;float len;};
        vector<Span> table;
        float total=0;
        for(auto& path:paths){
            for(int i=0;i<(int)path.size();i++){
               V p=path[i],prev=i?path[i-1]:p;
               low.x=min(p.x,low.x);low.y=min(p.y,low.y);
               high.x=max(p.x,high.x);high.y=max(p.y,high.y);
               if(!i&&path.size()>1)continue;
               total+=max(.012f,len(p-prev));
               table.push_back({prev,p,total});
            }
        }
        if(table.empty())return {};
        V center=(low+high)*.5f;
        float scale=min(160.f,min(52.f/max(high.x-low.x,.0001f),25.2f/max(high.y-low.y,.0001f)));
        int n=clamp(int(190*total*scale),7700,47400);
        // The destinations follow the surface area of the actual calf mesh.
        // This includes the little scallops of the flukes and the long pectoral fins.
        Surface whale;animal::loft(whale);
        vector<float> area;area.reserve(whale.f.size()/3);
        float sum=0;
        auto pt=[&](size_t i){return whale.v[whale.f[i]].p;};
        for(size_t i=0;i<whale.f.size();i+=3){
            float size=len(cross(pt(i+1)-pt(i),pt(i+2)-pt(i)));
            sum+=size;area.push_back(sum);
        }
        Rng r(33277252);
        auto stars=std::make_shared<vector<Vertex>>();stars->reserve(n);
        for(int i=0;i<n;i++){
            float u=r.f(),f=u*total;
            auto it=std::lower_bound(table.begin(),table.end(),f,[](const Span& a,float f){return a.len<f;});
            if(it==table.end())it=table.end()-1;
            float k=ramp(it==table.begin()?0.f:(it-1)->len,it->len,f);
            V q=(mix(it->a,it->b,k)-center)*scale;
            float haze=r.f(),width=(.04f+.31f*haze+1.71f*powf(haze,8));
            if(total*scale<9.3f)width+=.31f*r.f()+2.74f*powf(r.f(),4.f);
            q+=r.dir()*width*V{1,1,1.52f};
            q.z+=1.09f*sinf(7*u)+.53f*sinf(.48f*q.x+.26f*q.y);
            size_t j=3*std::min<size_t>(area.size()-1,std::lower_bound(area.begin(),area.end(),r.f()*sum)-area.begin());
            float a=sqrtf(r.f());
            V skin=mix(pt(j),mix(pt(j+1),pt(j+2),r.f()),a);
            stars->push_back({q,skin,F(u,r.f(),r.f(),haze)});
        }
        return stars;
    }
};
struct Letter {
    Constellation ink;
    film::Phrase phrase;
    vector<sound::Pulse> tones;
    void compose(const Draft& d,const film::Phrase& p){
        ink=d.develop();phrase=p;
        tones={{"dive",.24f,0,0},{"whale",.291f,.38f,8.23f},{"young",.307f,-.25f,12.36f}};
        for(int j=0;j<3;j++){
            tones.push_back({string("tap")+char('0'+p.note[j]),.444f,-.39f+.21f*j,.68f+p.offset[j]});
            tones.push_back({string("back")+char('0'+p.note[j]),.416f,.35f-.21f*j,8.42f+p.offset[j]});
        }
        tones.push_back({string("back")+char('0'+p.last),.51f,.16f,5.26f});
        tones.push_back({string("back")+char('0'+p.confirm),.44f,-.11f,13.67f});
    }
    Scene frame(float t)const{
        Scene s;s.t=t+8.2f;s.ink=ink;s.inkAge=t;
        float k=ease(8.19f,17.93f,t),h=ease(10.92f,17.89f,t),a=ease(0,6,t);
        s.sub=Basis::from({-28.5f-31*k,-11.14f+.32f*sinf(t)+25*h,-7-12*k},.126f,.351f+.23f*h,-.09f*cosf(t*.63f));
        s.calf=Basis::from({-20-24*h,1.12f+6.14f*h,-.31f-11.2f*h},-.119f+.45f*h,-.097f-.15f*h,.117f+.17f*cosf(t*.57f),.344f);
        s.whale=Basis::from({40-71*k,7+11*k,22-15*k},.119f-.217f*k,-.155f-.104f*k,.037f+.09f*sinf(t*.46f));
        s.visible=1;s.young=ease(11.27f,12.98f,t);
        s.whaleLight=.29f+.77f*k;s.abyss=.59f-.48f*h;s.snow=.582f;
        s.lanterns=.034f;s.blue=.71f+.37f*k;s.exposure=1.13f;
        s.cam={mix(V{-22+3.22f*t,-4+4*a,-61-4*a},V{-22,-20,-133},k),mix(V{-4+4*a,0,0},V{-7,11,1},h),42+9*h,.041f*cosf(.47f*t)};
        s.fade=ease(0,.67f,t)*ease(duration,duration-1.18f,t);
        for(auto& tone:tones)if(t>=tone.delay&&t-tone.delay<6.f&&tone.id.size()>=4){
            bool tap=tone.id.starts_with("tap"),back=tone.id.starts_with("back");
            if(!tap&&!back)continue;
            V start=tap?s.sub.p:(tone.delay<7?V{0,.12f,1}:tone.delay>13?s.calf.p:s.whale.p);
            float age=t-tone.delay;
            s.fire({start,s.t-age,tap?23.f:34.f,tap?.67f:.84f,float(tone.id.back()-'0'),tap?0.f:1.f});
        }
        return s;
    }
};
inline Scene paper(float t){
    Scene s;
    s.t=t;s.cam={{0,-2,-81},{0,0,0},43,.01f};
    s.sub=Basis::from({-41,-14+cosf(t*.631f)*.33f,-6},.13f,.23f,.07f);
    s.whale=Basis::from({36,12+.5f*sinf(t*.41f),8},-.14f,.04f,-.07f);
    s.blue=.68f;s.whaleLight=.674f;s.abyss=.53f;s.snow=.46f;s.lanterns=.071f;
    s.fade=ease(0,.5f,t);
    return s;
}
}
