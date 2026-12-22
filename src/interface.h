#pragma once
#include "dive.h"
#include "canvas.h"
struct UI: Canvas{
 int focus=0;
 bool fullscreen=false,noAudio=false;
 float focusAt=0;
 void rightControls(const Dive& d,bool menu){
    float y=55,x=W-68;
    auto icon=[&](int k,int action,const wstring& msg){
       float u=x-56*k;
       bool over=zone(action,u-23,y-23,46,46);
       float a=over?1.f:.81f;uint c=over?glint:paper;
       if(over){disc(u,y,21,paper,.09f);text(msg,u,y+37,14,glint,.95f,Sans,Centre,1);}
       if(action==A_EXIT||action==A_HOME){
          line(u-7,y-7,u+7,y+7,c,a,1.66f);line(u-7,y+7,u+7,y-7,c,a,1.66f);
       }else if(action==A_HELP){
          ring(u,y,10,c,a,1.42f);text(L"?",u,y-.11f,15,c,a,Latin,Centre,0,600);
       }else if(action==A_VOL){
          soundLines(u,y,11.8f,d.clock,c,a,d.muted||d.volume<.01f||!d.audioOut);
       }else if(action==A_FULL){
          float s=fullscreen?-6.2f:6.2f;
          for(int i:{-1,1})for(int j:{-1,1}){
             float u0=u+(fullscreen?4:10)*i,v0=y+(fullscreen?2:8)*j;
             line(u0,v0,u0-i*s,v0,c,a,1.51f);line(u0,v0,u0,v0-j*s,c,a,1.51f);
          }
       }else if(action==A_PAUSE){
          for(int i:{-1,1})box(u+i*4-1.36f,y-8,2.72f,16,c,a,1);
       }
    };
    icon(0,menu?A_EXIT:A_PAUSE,menu?L"退出":L"暂停");
    icon(1,A_FULL,fullscreen?L"窗口":L"全屏");
    icon(2,A_VOL,d.muted?L"声音":L"静音");
    icon(3,A_HELP,L"操作");
 }
 bool button(int act,wstring label,float x,float y,float w,float h,bool prime=false,wstring key=L"",bool focus=false){
    bool over=zone(act,x,y-h*.5f,w,h);
    bool lit=over||focus;
    if(prime){
       box(x,y-h*.5f,w,h,lit?0xffdaa8:0xf1cc99,.99f,5);
    }else{
       box(x,y-h*.5f,w,h,lit?0x325068:0x0b1928,lit?.87f:.74f,5);
       outline(x,y-h*.5f,w,h,lit?glint:dim,lit?.9f:.31f,5);
    }
    uint c=prime?0x0A1B24:lit?glint:paper;
    text(label,x+(key.empty()?w*.5f:24),y-1,21,c,1,Sans,key.empty()?Centre:Left,2,500);
    if(!key.empty()){
       if(key==L">")arrow(x+w-35+(lit?3.f:0),y,1,c,.89f,21);
       else text(key,x+w-23,y,15,c,.74f,Latin,End,1.22f);
    }
    return over;
 }
 void title(const Dive& d){
    alpha=ease(.11f,1.29f,d.elapsed);
    auto y=H*.273f,x=W*.085f;
    grad(0,0,W*.49f,H,baseInk,.67f,0,true);
    grad(0,0,W,131,baseInk,.62f,0);
    grad(0,H-229,W,229,baseInk,0,.84f);
    float cx=x+123;
    sigil(cx,y-95,37,d.clock,glint,.98f);
    text(L"盲海",cx,y+12,112,paper,1,Serif,Centre,24,500);
    text(L"SOUNDINGS",cx+1,y+108,19,glint,1,Latin,Centre,12.37f,400);
    float first=y+203;
    auto entry=[&](int j,int id,wstring label,wstring key){
       float yy=first+j*65;
       bool hover=zone(id,x-13,yy-29,297,57);
       if(hover)focus=j;
       bool hot=focus==j;
       float l=hot?39.f:17.f;
       uint c=hot?glint:paper;
       line(x+2,yy+1,x+l,yy+1,c,hot?.88f:.39f,1.25f);
       if(hot)disc(x+l,yy+1,2.72f,c,.91f);
       text(label,x+58,yy-1,hot?27:24,c,hot?1:.86f,Sans,Left,3.16f,hot?500:400);
       if(hot)keycap(x+235,yy+1,key,key.size()>1?72.f:36.f,.85f,c);
    };
    entry(0,A_START,L"开始下潜",L"SPACE");
    entry(1,A_FREE,L"自由潜航",L"F");
    entry(2,A_MOVIE,L"观看短片",L"V");
    entry(3,A_MAIL,L"给海写信",L"L");
    const wstring desc[]={L"敲三下，给海的深处留一句话。",L"六处海景，七个音。可自由移动、定格与拍照。",L"《第四声》    02:06    ·    自动播放",L"写下一个字，让它在海里活过来。"};
    text(desc[focus],x,H-62,17,dim,1,Sans,Left,.76f);
    if(d.audioOut){
       soundLines(W-266,H-63,10,d.clock,dim,.81f,d.muted);
       text(L"建议佩戴耳机",W-235,H-63,16,dim,.98f,Sans,Left,2);
    }else text(L"无音频设备  ·  可静音体验",W-70,H-63,16,dim,1,Sans,End);
    rightControls(d,true);alpha=1;
 }
 void legend(float x,float y,wstring key,wstring label,float w=74){
    keycap(x+w*.5f,y,key,w,.96f,glint);text(label,x+w+21,y-1,19,paper,.94f,Sans,Left,.61f);
 }
 void helpSheet(const Dive& d){
    areas.clear();float cx=W*.5f,cy=H*.5f;
    box(0,0,W,H,0x01070C,.82f);
    float x=cx-467,y=cy-286;
    box(x-48,y-45,1030,666,0x06131e,.97f,14);
    outline(x-48,y-45,1030,666,dim,.24f,14);
    sigil(x+23,y+23,24,d.clock);
    text(L"操作指南",x+72,y+19,31,paper,1,Serif,Left,3.1f,600);
    bool hover=zone(A_HELP,cx+448,y-11,57,59);
    for(int i:{-1,1})line(cx+467,y+19+i*8,cx+483,y+19-i*8,hover?glint:paper,.92f,1.6f);
    line(x,y+78,cx+462,y+78,dim,.27f);
    text(L"互动下潜",x,y+119,21,glint,1,Sans,Left,1.6f);
    text(L"提示出现时，按空格、数字键或单击画面。",x,y+164,18,paper,.91f);

    text(L"通用操作",x,y+274,21,glint,1,Sans,Left,1.6f);
    legend(x,y+323,L"M   ±",L"静音与音量");
    legend(x,y+375,L"F11",L"切换全屏");
    legend(x,y+427,L"P   H",L"4K 拍照  /  隐藏界面");
    legend(x,y+479,L"ESC",L"暂停与返回");
    legend(x,y+221,L"L",L"主画面 / 片尾  ·  给海写信");
    text(L"自由潜航",cx+35,y+119,21,glint,1,Sans,Left,1.6f);
    auto a=cx+35;
    legend(a,y+168,L"1 – 7",L"演奏，停顿后听回声",94);
    legend(a,y+220,L"SPACE",L"发出一声探测音",94);
    legend(a,y+272,L"TAB",L"前往下一处，R 复位",94);
    legend(a,y+324,L"W A S D",L"水平移动，Q 下潜，E 上浮",94);
    legend(a,y+376,L"T   J",L"定格回看  /  慢速",94);
    legend(a,y+428,L"B   O",L"熄灯  /  自动环绕",94);
    text(L"左键拖动环绕，右键平移，滚轮变焦。",a,y+480,18,paper,.88f);
    line(x,y+525,cx+462,y+525,dim,.27f);
    text(L"G  保存最近 20 秒潜航    ·    按 F1 或 Esc 关闭",cx,y+567,16,dim,1,Sans,Centre,1);
 }
 void pauseScreen(const Dive& d){
    areas.clear();float cx=W*.5f,cy=H*.5f;
    box(0,0,W,H,baseInk,.77f);
    sigil(cx,cy-224,34,d.clock);
    text(L"已暂停",cx,cy-150,42,paper,1,Serif,Centre,4);
    if(d.filmMode()){
       int t=int(d.time);
       text(std::format(L"{:02d}:{:02d}    /    02:06",t/60,t%60),cx,cy-93,17,dim,1,Mono,Centre,1.1f);
    }else text(places[d.site].name,cx,cy-93,19,dim,1,Sans,Centre,2);
    button(A_CONTINUE,L"继续",cx-142,cy-22,284,56,true,L"ESC");
    button(A_REPEAT,L"重新开始",cx-142,cy+48,284,56);
    button(A_HELP,L"操作指南",cx-142,cy+118,284,56,false,L"F1");
    button(A_HOME,L"返回主画面",cx-142,cy+188,284,56);
 }
 void subtitle(const wchar_t* msg,float t,float start,float stop){
    float a=ease(start,start+.61f,t)*ease(stop,stop-.68f,t);
    if(a<.002f)return;
    float x=W*.5f,y=H-101;
    grad(0,H-191,W,152,0x00050B,0,a*.39f);
    text(msg,x,y+2,27,0x000406,a*.76f,Serif,Centre,1.86f,500);
    text(msg,x,y,27,0xf6f5eb,a,Serif,Centre,1.86f,500);
 }
 void beats(const film::Phrase& p,float x,float y,float at,float age,int got,bool gold,float opacity,float width=224){
    int n=gold?4:3;
    float offsets[4]={0,.635f,1.963f,3.98f};
    if(gold||got==3){
       for(int i=0;i<3;i++)offsets[i]=p.offset[i];
       offsets[3]=p.fourth()-film::answer;
    }
    float duration=max(3.19f,offsets[3]);
    uint c=gold?glint:teal;
    for(int i=0;i<n;i++){
       float xpos=x+(i-1.5f)*width/3;
       if(!gold)xpos=x+(i-1)*width*.265f;
       float d=age-offsets[i];
       float glow=gold?d>=0?expf(-d*2.71f):0.f:(i<got?1.f:.01f);
       if(i<got){
         float k=gold?min(1.f,d*6.1f):1;
         if(gold&&k<0)continue;
         ring(xpos,y,6.5f,c,opacity*.77f,1.4f);disc(xpos,y,3.4f,c,opacity);
         if(gold)ring(xpos,y,7+(1-glow)*19,c,opacity*glow,1.28f);
         if(i>=3)ring(xpos,y,11,c,opacity*.74f);
       }else ring(xpos,y,5.6f,c,opacity*.43f,1.17f);
       if(i>0)line(xpos-(gold?width/3:width*.265f)+14,y,xpos-14,y,c,opacity*.33f);
    }
 }
 void gate(const Dive& d){
    float cx=W*.5f,y=H-122,t=d.waited;
    int g=d.waiting;
    const wchar_t* msg[]={L"发出第一声探测音",L"按你的节奏，敲三下",L"照亮前方的水域",L"轮到你了。补上第四声"};
    grad(0,H-287,W,249,0x000509,0,.82f);
    alpha=ease(0,.29f,t);
    if(g==1)beats(d.phrase,cx,y-65,0,0,d.picked,false,.99f);
    if(g==3)beats(d.phrase,cx,y-65,0,12,3,true,.99f);
    float base=cx-(g==3?211.f:178.f);
    keycap(base+42,y,L"SPACE",84,.92f,glint);
    text(msg[g],base+106,y-1,24,paper,1,Sans,Left,2.1f);
    text(g==1?L"四秒内完成    ·    也可用 1 – 7 选音":L"或单击鼠标左键",cx,y+47,16,dim,.95f,Sans,Centre,1.23f);
    alpha=1;
 }
 void story(const Dive& d,bool pure=false){
    float t=d.time,cx=W*.5f,cy=H*.5f;
    auto& p=d.phrase;
    bool clean=d.hidden&&!pure;
    if(!clean){
       box(0,0,W,H*.0511f,0x000103);box(0,H*.9489f,W,H*.0511f,0x000103);
       subtitle(L"十七年前，这片海最后一次传来鲸歌。",t,1.61f,6.86f);
       subtitle(L"后来，我们在海沟里找到了它。",t,10.32f,14.83f);
       subtitle(L"每年今天，我都会来这里，敲三下。",t,18.39f,23.83f);
       subtitle(L"前十六年，传回来的也都是三声。",t,32.08f,36.91f);
       subtitle(L"今年，多了一声。",t,60.26f,64.31f);
       subtitle(L"我关掉了声呐。",t,85.12f,88.71f);
       subtitle(L"黑暗中，它也在用声音看我。",t,94.02f,98.99f);
       if(t>=film::gate1-.35f&&t<=30.21f&&d.waiting<0){
          int count=0;for(float off:p.offset)count+=(t>=film::gate1+off);
          if(d.mode==Mode::Story)count=d.picked;
          beats(p,cx,H-107,0,t-film::gate1,count,false,ease(30.21f,29,t));
       }
       if(t>=film::answer-.6f&&t<60.19f){
          int count=t>=p.fourth()?4:0;
          if(!count)for(float off:p.offset)count+=(t>=film::answer+off);
          beats(p,cx,H-107,0,t-film::answer,count,true,ease(film::answer-.6f,film::answer-.05f,t)*ease(60.19f,59.58f,t));
       }
    }
    if(t>117.77f){
       alpha=ease(118.4f,120.06f,t)*ease(125.85f,124.76f,t);
       float y=cy+13*(1-alpha);
       sigil(cx,y-108,34,t,glint);
       text(L"第四声",cx,y-8,66,paper,1,Serif,Centre,20,500);
       text(L"THE FOURTH NOTE",cx+2,y+78,17,glint,1,Latin,Centre,6.87f);
       if(t>119.86f){
          int n=1+(t>120.49f)+(t>121.83f)+(t>123.08f);
          for(int j=0;j<n;j++){
            float u=cx+(j-1.5f)*36;
            float ages[]={119.86f,120.49f,121.83f,123.08f};
            float v=ease(ages[j],ages[j]+.25f,t);
            disc(u,y+154,2.7f,j==3?glint:teal,v);
            ring(u,y+154,5.35f,j==3?glint:teal,v*.67f);
          }
       }
       alpha=1;
    }
    if(d.waiting>=0)gate(d);
    if(pure||clean||d.clock>=d.topUntil)return;
    alpha=ease(d.topUntil,d.topUntil-.45f,d.clock);
    grad(0,0,W,147,baseInk,.78f,0);
    rightControls(d,false);
    text(d.mode==Mode::Story?L"互动下潜":L"第四声",61,53,20,paper,1,Sans,Left,1.7f);
    text(std::format(L"{:02d}:{:02d}   /   02:06",int(t)/60,int(t)%60),188,54,16,dim,1,Mono);
    box(0,H-3,W,3,paper,.13f);box(0,H-3,W*t/film::duration,3,glint,.75f);
    alpha=1;
 }
 void notes(const Dive& d,float cx,float y){
    float t=d.sim;
    constexpr uint notes[]={0x74A8F9,0x5ECFFA,0x65E5BB,0xA1E4FA,0xB4A9F8,0xD490FA,0xF48BA8};
    for(int k=0;k<7;k++){
       float x=cx+(k-3)*54;
       float hot=0;bool answer=false;
       for(auto& a:d.marks)if(a.note==k&&t-a.t<1.41f){
          hot=expf(-(t-a.t)*2.35f);
          answer=a.gold;
       }
       bool hover=zone(A_KEY0+k,x-23,y-32,46,66);
       uint c=answer?glint:notes[k];
       float f=hot;
       if(hover)f=max(.39f,hot);
       float h=5.f+f*12;
       for(int i=-2;i<3;i++){
          float height=h*(.11f+.91f*bell(i*.81f))*(.81f+.19f*cosf(t*6+i*k));
          line(x+4*i,y-17-height,x+4*i,y-17+height,c,.44f+.56f*f,1.61f);
       }
       if(hot>.1f)disc(x,y+12,15,c,hot*.23f);
       text(std::to_wstring(k+1),x,y+12,18,hover||hot>.056f?c:paper,.87f,Mono,Centre);
    }
 }
 void loupe(const Dive& d,float cx,float y){
    float left=cx-298,right=cx+298;
    float amount=d.available();
    float u=amount>.0001f?1-d.rewind/amount:1;
    float x=mix(left,right,u);
    bool active=zone(A_SCRUB,left-16,y-33,right-left+32,65);
    line(left,y,right,y,paper,.27f,1.37f);
    line(left,y,x,y,teal,.78f,1.77f);
    for(int k=0;k<=40;k++){
       float px=mix(left,right,k/40.f);
       line(px,y+4,px,y+(k%5?7:11),paper,k%5?.23f:.47f);
    }
    for(auto& a:d.marks){
       if(d.sim-a.t>amount)continue;
       float px=mix(left,right,d.rangeAt(a.t)),height=11+2*a.note;
       uint c=a.gold?glint:teal;
       line(px,y-height,px,y-3,c,.83f,1.34f);disc(px,y-height,2.6f,c);
    }
    float lab=clamp(x,left+9,right-9);
    text(std::format(L"−{:.2f} s",d.rewind),lab,y-39,16,glint,1,Mono,Centre);
    disc(x,y,active?7:6,glint);ring(x,y,active?12:9,glint,.52f);
    text(L"拖动回看    ·    ←  →  微调    ·    P  保存 4K 照片",cx,y+39,15,paper,.88f,Sans,Centre,.98f);
 }
 void swim(const Dive& d){
    if(d.hidden)return;
    float cx=W*.5f;
    auto& place=places[d.site];
    grad(0,0,W,163,baseInk,.73f,0);
    grad(0,H-197,W,197,baseInk,0,.86f);
    rightControls(d,false);
    sigil(81,57,22,d.clock,glint,.91f);
    text(place.name,123,50,27,paper,1,Serif,Left,4,500);
    text(place.latin,125,84,12,dim,1,Latin,Left,2.62f);
    if(d.frozen||d.slow||d.black||d.autoRotate){
       wstring label=d.frozen?L"已定格":d.slow?L"慢速":L"";
       if(d.black)label+=(label.empty()?L"":L"  ·  ")+wstring(L"熄灯");
       if(d.autoRotate)label+=(label.empty()?L"":L"  ·  ")+wstring(L"环绕");
       text(label,cx,57,17,glint,.94f,Sans,Centre,1.7f);
    }
    float x=68,y=H-71;
    for(int k=0;k<sites;k++){
       float x0=x+k*32;
       bool v=zone(A_SITE0+k,x0-15,y-29,30,54);
       uint c=k==d.site||v?glint:dim;
       disc(x0,y,3.31f,c);
       if(k==d.site||v)ring(x0,y,8.36f,c,.85f,1.37f);
       if(v)text(places[k].name,x0,y-36,16,c,1,Sans,Centre,1.1f);
    }
    text(L"TAB   切换地点",x-4,y+38,15,dim,.94f,Sans,Left,1.34f);
    if(d.frozen)loupe(d,cx,y);
    else notes(d,cx,y);
    wstring hint;
    if(d.frozen)hint=L"";
    else if(!d.answers.empty())hint=L"海在回答";
    else if(!d.melody.empty())hint=L"正在聆听";
    else hint=L"空格探测  ·  数字键演奏";
    text(hint,cx,y+45,15,!d.answers.empty()?glint:dim,1,Sans,Centre,1.1f);
    auto tiny=[&](int id,float x,wstring k,wstring m,bool lit){
       bool a=zone(id,x-12,y-27,110,58);
       uint c=lit||a?glint:paper;
       keycap(x+10,y,k,31,a?1:.87f,c);
       text(m,x+37,y-1,17,c,.94f,Sans,Left,.7f);
    };
    tiny(A_CAPTURE,W-477,L"G",L"留影",false);
    tiny(A_FADE,W-368,L"B",d.black?L"亮灯":L"熄灯",d.black);
    tiny(A_TOGGLE,W-258,L"T",d.frozen?L"实时":L"定格",d.frozen);
    tiny(A_SNAP,W-148,L"P",L"拍照",false);
    if(!areas.empty()&&hit()==A_CAPTURE)text(L"保存过去 20 秒",W-453,y-44,15,glint,.91f,Sans,Centre,1);
    text(L"拖动环绕    滚轮变焦    WASD 移动",W-65,y+38,15,dim,.93f,Sans,End,.7f);
 }
 void correspondence(const Dive& d){
    const float x=W*.5f,y=H*.482f;
    auto close=[&](int action,wstring label){
       bool hot=zone(action,W-216,31,168,53);
       keycap(W-171,58,L"ESC",51,.81f,hot?glint:dim);
       text(label,W-126,57,18,hot?glint:paper,1,Sans,Left,1.6f);
    };
    if(d.phase==mail::Showing){
       if(d.hidden&&!d.paused)return;
       if(d.clock>d.topUntil&&d.postTimer>2.19f&&!d.paused)return;
       grad(0,H-167,W,167,baseInk,0,.92f);
       if(d.paused){
          disc(x,H*.5f,40,baseInk,.72f);
          for(int i:{-1,1})box(x+i*7-2.33f,H*.5f-12,4.66f,24,glint,1,2);
       }
       close(A_EDIT,L"返回书写");
       auto quick=[&](float a,int act,wstring key,wstring name){
          bool over=zone(act,a-9,H-99,151,65);
          keycap(a+21,H-65,key,key.size()>2?68.f:39.f,.94f,over?glint:paper);
          text(name,a+(key.size()>2?67:53),H-66,18,over?glint:paper,.97f,Sans,Left,1.5f);
       };
       quick(77,A_DONE,L"SPACE",d.paused?L"继续":L"暂停");
       quick(W-380,A_SNAP,L"P",L"留作照片");
       quick(W-210,A_STAMP,L"G",L"保存短片");
       line(246,H-65,W-433,H-65,dim,.31f,1.4f);
       line(246,H-65,mix(246.f,W-433,d.postTimer/mail::duration),H-65,glint,.86f,1.59f);
       return;
    }
    grad(0,0,W,172,baseInk,.81f,0);
    grad(0,H-194,W,194,baseInk,0,.91f);
    sigil(84,68,27,d.clock,glint,.95f);
    text(L"给海写信",133,55,29,paper,1,Serif,Left,4.6f,500);
    text(L"LETTERS TO THE SEA",135,92,12,glint,.86f,Latin,Left,2.4f);
    close(A_LEAVE,L"返回");
    float base=H-85;
    if(d.phase==mail::Delivered){
       text(L"信已送达",x,70,22,glint,.96f,Serif,Centre,3.1f);
       button(A_EDIT,L"继续书写",x-443,base,207,55);
       button(A_DELIVER,L"再看一遍",x-219,base,207,55);
       button(A_SNAP,L"保存照片",x+6,base,207,55);
       button(A_STAMP,L"保存短片",x+230,base,207,55,true,L">");
       return;
    }

    float f=mail::Draft::unitSize(W,H);
    float Y0=y-f*.5f;
    box(x-f,Y0,f*2,f,baseInk,.265f,8);
    outline(x-f,Y0,f*2,f,dim,.216f,8);
    for(int u:{-1,1})for(int v:{-1,1}){
       float a=x+u*f,b=y+v*.5f*f;
       line(a,b-v*9,a,b-v*38,glint,.69f,1.41f);
       line(a-u*9,b,a-u*38,b,glint,.69f,1.41f);
    }
    text(d.draft.count?L"按空格，等海回信":L"按住鼠标左键，在框里写字或画画",x,69,19,dim,1,Sans,Centre,1.63f);
    bool blank=d.draft.paths.empty();
    if(blank&&!d.penDown){
       sigil(x,y-34,38,d.clock,teal,.61f);
       text(L"想给海留点什么？",x,y+42,27,paper,.71f,Serif,Centre,3.14f);
       text(L"只在这台电脑上生成",x,y+94,15,dim,.83f,Sans,Centre,1.54f);
    }
    for(const auto& stroke:d.draft.paths){
       Pt prev{};int index=0;
       for(auto p:stroke){
          Pt a{x+p.x*f,y-p.y*f};
          float d0=index?std::hypot(prev.x-a.x,prev.y-a.y):0;
          if(index){
             line(prev.x,prev.y,a.x,a.y,teal,.114f,10);
             line(prev.x,prev.y,a.x,a.y,teal,.38f,4.7f);
             line(prev.x,prev.y,a.x,a.y,paper,.88f,2.31f);
          }
          if(!index||d0>4||index%8==0){
             disc(a.x,a.y,5,teal,.25f);
             disc(a.x,a.y,index?1.61f:2.81f,paper,.94f);
          }
          prev=a;index++;
       }
    }
    if(abs(mx-x)<f&&abs(my-y)<f*.5f){ring(mx,my,7,glint,.81f);disc(mx,my,1.92f,glint);}
    if(blank){
       button(A_EXAMPLE,L"小帆船",x-f,base,147,56);
       button(A_GREETING,L"写句问候",x-f+162,base,174,56);
    }
    else{
       button(A_UNDO,L"撤销",x-f,base,153,56,false,L"Z");
       button(A_ERASE,L"清空",x-f+168,base,153,56,false,L"DEL");
    }
    text(L"18 秒   ·   可保存为视频",x,base,16,dim,.9f,Sans,Centre,.94f);
    button(A_DELIVER,L"寄出",x+f-214,base,214,58,true,L"SPACE");
 }
 void endCard(const Dive& d){
    float cx=W*.5f,cy=H*.5f;
    grad(0,0,W*.572f,H,baseInk,.94f,.048f,true);
    float x=W*.083f,y=cy-208;
    sigil(x+21,y-16,23,d.clock);
    text(L"盲海     /     第 四 声",x+67,y-16,17,glint,1,Sans,Left,1.96f);
    text(L"海有了回音。",x,y+72,50,paper,1,Serif,Left,3,500);
    float width=360;
    for(int j=0;j<4;j++){
       float delay=j<3?d.phrase.offset[j]:d.phrase.fourth()-film::answer;
       float a=fmodf(d.elapsed,7.f)-delay-.16f;
       int key=j<3?d.phrase.note[j]:d.phrase.last;
       float pos=x+14+j*56+delay*39;
       float h=22+key*3;
       for(int k=-5;k<=5;k++){
          float r=bell(k*.38f)*h*(.91f+.19f*sinf(k*3.81f+a*5));
          line(pos+k*3,y+181-r,pos+k*3,y+181+r,j==3?glint:teal,.45f+.53f*bell(a*3),1.88f);
       }
    }
    for(int j=0;j<2;j++){
       float t=d.phrase.offset[j+1]-d.phrase.offset[j];
       text(std::format(L"{:.2f} s",t),x+16+j*115,y+249,16,dim,.96f,Mono);
    }
    text(d.showSong?L"你的两段间隔":L"片中的两段间隔",x+232,y+249,15,dim,.94f,Sans,Left,1.4f);
    button(A_FREE,L"自由潜航",x,y+334,212,57,true,L">");
    button(A_REPLAY,L"重看这次相遇",x+226,y+334,201,57);
    button(A_EXPORT,L"保存我的短片",x,y+405,212,57);
    button(A_MAIL,L"给海写信",x+226,y+405,201,57,false,L"L");
    bool back=zone(A_HOME,x-4,y+461,225,48);
    keycap(x+24,y+485,L"ESC",47,1,back?glint:dim);
    text(L"返回主画面",x+62,y+485,17,back?glint:dim,.95f,Sans,Left,1);
    rightControls(d,true);
 }
 void draw(const Dive& d,bool cleanStill=false,bool movie=false){
    begin();
    if(movie)story(d,true);
    else if(!cleanStill){
       if(d.mode==Mode::Title)title(d);
       else if(d.filmMode())story(d);
       else if(d.mode==Mode::Swim)swim(d);
       else if(d.mode==Mode::End)endCard(d);
       else if(d.mode==Mode::Letter)correspondence(d);
       if(d.paused&&!d.watching())pauseScreen(d);
       if(d.help)helpSheet(d);
       if(d.toastUntil>d.clock){
          float t=ease(d.toastUntil,d.toastUntil-.36f,d.clock);
          float w=max(174.f,23.f*d.toast.size()+56);
          float y=(d.waiting>=0?H*.25f:H-191);
          box((W-w)*.5f,y-24,w,48,0x061119,.88f*t,23);
          text(d.toast,W*.5f,y-1,17,glint,t,Sans,Centre,1);
       }
    }
    finish();
 }
};
