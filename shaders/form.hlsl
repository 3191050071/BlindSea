#include "water.hlsli"
struct Input{float3 p:POSITION;float3 n:NORMAL;float4 q:TEXCOORD;};
struct Form{
 float4 h:SV_Position;
 float3 p:POSITION;
 float3 n:NORMAL;
 float4 q:TEXCOORD0;
 float3 o:TEXCOORD1;
 float4 v:TEXCOORD2;
};
Form vsForm(Input a){
 Form v;
 float3 p=a.p,n=a.n;
 float4 q=a.q;
 v.v=Param;
 if(At.w==1){
   p=bend(p,q.z,0,q.x,q.w);
   float flex=saturate((p.x-25)/102);
   n.xy=mul(rot(-.44*flex*cos(T*.652-p.x*.047)),n.xy);
   if(q.z==6)n.yz=mul(rot((.212*sin(T*.367-.48*q.x+q.w*.38)+.067)*q.w),n.yz);
 }
 if(At.w==2&&q.z==1&&p.x<-1.875&&p.x>-2.04&&length(p.yz)<.526) {
   float2x2 a=rot(T*5);p.yz=mul(a,p.yz);n.yz=mul(a,n.yz);
 }
 if(At.w==3){
    float cycle=T*1.23+Param.x*8+saturate(-p.y*.54);
    float breath=.92+.14*sin(cycle);
    p.xz*=lerp(breath,1,saturate(-p.y*.225));
    p.y+=.41*cos(T*1.23+Param.x*8)+.08*sin(cycle)*p.y;
    float k=saturate(-p.y*.227);
    p.x+=k*(.76*sin(p.y*1.15+T*.78+q.w*6)+.37*cos(p.y*2.13+T*1.61));
    p.z+=k*.41*cos(p.y*.93+T*.72+q.w*3.7);
 }
 if(At.w==5){
    p.z+=sin(p.x+p.y+T*.64)*.11*q.x;
    p.x+=sin(T*.38+p.z*.71+p.y*.6)*.17*q.x;
 }
 if(At.w==6){
    float f=q.y*TAU,group=q.w;
    float cycle=T*.117+group*.092;
    float turn=cycle+.28*sin(p.z*.19+T*.48);
    float x=p.x-group;
    float3 school=float3(12*sin(cycle),3.66*cos(cycle*1.27),4*cos(cycle));
    p+=school;
    float dx=3.43*sin(T*.39+x*.21+group)+.65*sin(f+T*.882);
    p.y+=dx;
    p.z+=cos(T*.286+x*.234+group)*2.31;
    float3 avoid=p-Sub.xyz;
    float d=length(avoid);
    float4 ping=echoes(p);
    p+=normalize(avoid+.0001)*(5*smoothstep(0,1,saturate((10-d)/8))+.4*(ping.y+ping.w));
    float burst=saturate(ping.y+ping.w+ping.x*.68);
    p.y+=burst*sin(f)*.89;
    float3 body=n*float3(1.27,1.21,1);
    body.z+=smoothstep(.21,.59,-n.x)*.206*sin(f*4+T*13);
    body.xy=mul(rot(.22*cos(.39*T+x*.21+group)+.12*sin(T+f)),body.xy);
    body.xz=mul(rot(turn),body.xz);
    p+=body*q.x;
    n=normalize(float3(.23,cos(turn),sin(turn)+.22*sin(f+T)));
    v.v=float4(burst,a.n.y,cos(turn),a.n.x);
 }
 v.p=world(p);v.n=local(n);v.o=a.p;v.q=q;
 v.h=project(v.p);
 return v;
}
float3 whaleShade(Form i,float3 n,float3 view,float4 e){
 float x=i.o.x;float a=i.q.y;
 float k=round(i.q.z),lip=1.61-.28*bell((x-12)/11)+.31*smoothstep(16,27,x);
 float theta=min(a,TAU-a),dl=theta-lip;
 float rim=1-saturate(abs(dot(view,n)));
 float light=.32+.68*saturate(dot(n,normalize(float3(-.66,.73,-.42)))*.72+.37);
 float seed=hash21(floor(i.q.xy*float2(6,80)));
 float2 uv=float2(x,a);
 float ribs=smoothstep(0,.16,dl)*(1-smoothstep(20,72,x));
 float contour=uv.y*44.563+sin(x*.265+a*8)*.156+.45*sin(a*6+x*.117)+1.79*sin(x*.081);
 float4 h=Detail.Sample(WrapS,uv*float2(.012,.25));
 float silt=saturate(.5+(h.x-.5)*1.56);
 float orient=sign(a-PI);
 float fold=(PI-theta)/(PI-lip)*18+.038*sin(x*.4+theta*4);
 float lines=lerp(contour,fold*4*orient,ribs);
 float2 cells=float2(x*3.78+.82*sin(a*24)+.75*sin(x*.41+a*1.8),lines);
 cells.y+=.683*sin(x*.27+a*12)*sin(a*4+x*.074)+.43*h.y+.5*sin(a*16+x*.033);
 cells.x+=.47*h.z+.116*sin(a*38+x*.47);
 if(k>.5){
    cells=i.q.xy*(k>5.5&&k<7.5?float2(158,5.58):float2(26,7));
    if(k>8.5)cells=i.q.xy*float2(32,4.93);
    if(k>5.5&&k<6.5)cells.x+=1.17*sin(a*4.1+x*.18);
    ribs=0;
 }
 float ridge=silk(cells.y,.033);
 float row=silk(cells.y*.25,.036)*ribs;
 float dots=beads(cells,.121,.23)+.46*beads(cells*float2(1.732,1.62),.061,.96);
 float fracture=beads(cells*float2(.723,.8),.067,.93);
 float2 h2=Detail.Sample(WrapS,float2(x*.0061+sin(a*2)*.017,a*.273+.095*sin(x*.061))).xz;
 float ivory=saturate(.51*sq(rim)+ribs*(.28+.39*silt)+.24*silt);
 float lipline=(1-smoothstep(.007,.044,abs(dl-.048)))*(1-smoothstep(20,30,x));
 float freckle=step(.917,seed)*.21;
 float hot=Gold+.46*Param.y+.37*e.z+.53*e.w;
 float lineEnergy=.064+light*(.22+.87*silt)+rim*rim*1.18+freckle;
 float variegation=saturate((silt-.59)*1.8+.52);
 float3 ice=lerp(float3(.051,.46,.881),float3(.43,1.17,1.39),ivory);
 ice=lerp(ice,ivory*.6+FIRE,saturate(hot*.81+fracture*.65));
 float glint=.73+.27*sin(1.37*T+x*1.42+a*38);
 float dust=(.002+.96*dots+.412*row+.04*ridge+fracture*.34)*lineEnergy*glint;
 dust*=.43+1.17*h2.x;
 dust+=.004*light*silt+.015*pow4(rim)+.26*pow(saturate(rim),12);
 float marbling=saturate((h2.y-.36)*3.61);
 float3 col=ice*dust*(.362+.84*marbling);
 if(k<.5){
   float flute=silk((contour*.188+.65*sin(x*.217+a*6)+.273*sin(a*11+x*.36)),.022);
   float wisps=beads(float2(cells.x*.73,contour*.188+.62*sin(x*.217+a*6)+.27*sin(a*11+x*.36)),.104,.15);
   col+=ice*(flute*.13+wisps*.56)*(.21+.67*variegation)*(.46+.52*rim);
 }
 if(k<.5) {
   col+=lipline*lerp(ice,IVORY,.36)*(.34+silt)*(.21+ridge*1.61+.62*seed);
   col*=1-.96*bell(dl*34)*(1-smoothstep(20,27,x));
   col+=ribs*ice*(.079*silk(fold,.024)+.006*sq(sin(fold*PI)))*(.4+light);
 }
 if(k>.5&&k<1.5)col=0;
 if(k>1.5&&k<2.5)col=ice*(.028+.634*dots+.081*silt+.26*ridge)*(.3+.7*rim+.6*light);
 if(k>2.5&&k<3.5){
    float2 uv=n.xy;
    float3 reflex=reflect(-view,n);
    float arc=bell((reflex.y-.47+.08*cos(reflex.x*8))*31);
    float sheen=saturate(reflex.y)*.047+pow4(rim)*.19;
    col=float3(.00011,.00092,.00254)+COLD*sheen+COLD*arc*.038;
    col+=float3(.65,1,1.4)*pow(saturate(dot(reflex,normalize(float3(.038,.37,-1)))),92)*.12;
    // A miniature of the two headlamps caught in the dark pupil.
    float2 q=reflex.xy-float2(.17+.15*sin(.44*T),-.31+.07*cos(.31*T));
    q.x=abs(q.x);
    col+=IVORY*(1.21*exp2(-dot(q-float2(.106,0),q-float2(.106,0))*810)+.071*exp2(-dot(q,q)*22));
    col+=.061*FIRE*bell((length(q-float2(0,.16))-.143)*44);
 }
 if(k>3.5&&k<4.5){
   // Radial iris threads, two rings of differently coloured cells.
   float2 u=(i.o.xy-float2(24.3,-.52))*float2(1,1.08);
   u=n.xy;
   float a=atan2(u.y,u.x);
   float radial=length(u);
   float striation=hash21(float2(floor(314*a+1.26*sin(radial*12)),.2));
   float whorl=sin(91*a+.74*cos(radial*13+a*36))*.18+.32;
   float inner=bell((radial-.41)*12),outer=1-smoothstep(.74,1,radial);
   float3 fibre=lerp(float3(.336,.117,.028),float3(1.82,.962,.224),striation*.73+whorl*.56);
   col=fibre*(.33+.49*inner+striation*.45)*(.17+.83*outer)*(.74-.33*n.y);
   col+=COLD*.073*pow4(rim);
 }
 if(k>4.5&&k<5.5)col=IVORY*5;
 if(k>7.5&&k<8.5)col=ice*(.021*light+.131*rim+dots*.27+.11*pow4(rim));
 float posGlow=.8+.2*sin(T*.58-1.9);
 col*=Life*(.68+.21*posGlow);
 if(k>2.5&&k<5.5)col+=.3*col*Life;
 float gleam=(k>2.5&&k<5.5)?.005:1;
 col+=gleam*(waterNote()*e.x+FIRE*e.z)*(.004+dust*.27+.043*sq(rim));
 col+=gleam*(.021+dust*1.19+.37*pow4(rim)+dots*.634)*(waterNote()*e.y+FIRE*e.w)*1.43;
 if(Param.y>.5)return lerp(col,(col.r*.41+col.g*.51+col.b*.23)*IVORY,.74)*Param.x*1.32;
 return col*Shown;
}
float3 subShade(Form i,float3 n,float3 v,float4 e){
 float k=round(i.q.z);
 float3 l=normalize(float3(.55,1,-.325));
 float nd=saturate(dot(l,n)),vo=abs(dot(v,n)),rim=1-saturate(vo);
 float3 refl=reflect(-v,n);
 float3 tex=Detail.Sample(WrapS,i.o.xy*.738+i.o.z*.354).xyz;
 float sp=pow(saturate(dot(l,refl)),54)+.32*pow(saturate(dot(l,refl)),8);
 float3 c=float3(.681,.086,.007);
 if(k==1)c=float3(.016,.031,.045);
 if(k==2)c=float3(.371,.431,.455);
 if(k==6)c=float3(.85,.657,.392);
 if(k==8)c=float3(.004,.005,.009);
 c*=.71+.53*tex.y;
 float3 amb=float3(.098,.139,.183)+.29*saturate(n.y)*float3(.51,.884,1.14);
 float3 col=c*(amb+nd*1.47*float3(1.37,1.08,.73)+.8*saturate(-n.x)*float3(1.05,.43,.151));
 col+=float3(1,.792,.552)*sp*(.71+.29*tex.x);
 col+=(.012+sq(rim))*(.076+.171*saturate(n.y))*COLD;
 col+=sq(rim)*FIRE*.07*saturate(-n.x);
 if(k==3) {
   col=float3(.001,.004,.009)+COLD*(.051*pow4(rim)+.021*saturate(refl.y));
   col+=pow(saturate(dot(refl,l)),172)*float3(2.4,1.67,.97);
   col+=float3(.7,.94,1)*.33*bell((refl.y-.58)*27)*saturate(refl.x*5)*smoothstep(.12,.48,n.x);
   col+=FIRE*bell((refl.y+.61)*31)*.154;
   col+=.16*COLD*bell((i.o.y+.23)*42)*saturate(n.x*3);
 }
 if(k==4)col=float3(5.5,3.54,1.58)*(.2+Lights*.8);
 if(k==5)col=COLD*1.62;
 if(k==7)col=FIRE*(1.6+1.88*pow(saturate(sin(T*3.82)),14));
 float signal=1-smoothstep(.016,.083,abs(i.o.x-.424));
 col+=waterNote()*signal*min(1,e.x+e.y)*.36;
 if(Sight>0){
   float2 q=i.o.xy+float2(.36,-.35)*i.o.z;
   float bars=silk(q.y*48,.051),b=beads(q*41,.16,.31);
   float3 gold=lerp(FIRE,IVORY,.29+rim*.49);
   float3 hologram=gold*(.015+.42*bars+.98*b+.48*pow4(rim))*(.18+nd*.44+sq(rim)+e.z*.54);
   if(k==4||k==7||k==5)hologram=gold*1.95;
   col=lerp(col,hologram*.61,Sight);
 }
 return col+(waterNote()*e.y+FIRE*e.w)*(.031+rim*.19);
}
float3 ground(Form i,float3 n,float3 v,float4 e){
 float3 p=i.p;float k=round(i.q.z);
 float face=saturate(dot(n,normalize(float3(.23,.83,-.54))));
 float rim=1-abs(dot(n,v));
 float3 tangent=abs(n);
 float top=smoothstep(.51,.91,tangent.y);
 float2 uv=float2(p.x+p.z*.57,p.y+.126*p.z+0);
 float3 marks=Detail.Sample(WrapS,uv*.0172).rgb;
 float3 fine=Detail.Sample(WrapS,uv*.113).rgb;
 float level=p.y+marks.r*.414+fine.x*.071;
 float2 q=float2(uv.x*4.6+marks.r*.55,(p.y+p.z*.13+fine.x*.053)*5.61);
 float contour=silk(level*1.47,.025),dots=beads(q,.082,.82);
 float fringe=silk(level*.313,.024);
 float strata=(.12+marks.g*.68+fine.z*.61);
 float w=.09+.76*face+pow4(rim)*.745;
 float3 shade=lerp(float3(.013,.085,.231),float3(.143,.596,.861),marks.x);
 float lineart=(.008+.941*dots+.158*contour+.168*fringe)*w*strata;
 if(k>2.5){
    float fault=silk(i.q.x*8,.036);
    lineart+=(.066*fault+.036*contour)*w;
    lineart+=smoothstep(.983,1,i.q.w)*(.05+.236*dots);
 }
 float light=pow(saturate(rim),14)*strata;
 float3 c=shade*(lineart+.014*marks.y+.093*light)*Sea;
 c+=tint(e)*(.024+lineart*1.44+pow4(rim)*.17+contour*.063);
 return c;
}
float3 ossein(Form i,float3 n,float3 v,float4 e){
 float rim=abs(dot(n,v)),f=abs(dot(n,normalize(float3(-.18,.86,-.47))));
 float3 weather=Detail.Sample(WrapS,i.p.xy*.073+i.p.z*.024).xyz;
 float t=silk(i.p.y*3.37+weather.x*.84,.026);
 float bead=beads((i.p.xy+i.p.z*float2(.72,.17))*6.51,.144,.74);
 float level=.23+.77*weather.x;
 float3 pearl=lerp(float3(.162,.474,.68),float3(.734,.82,.71),weather.z);
 float edge=pow4(1-rim);
 float3 c=pearl*(.017+.21*bead+.053*t+.114*edge)*(.22+f*.78)*level*Sea;
 c+=tint(e)*(.092+.61*bead+.081*t+.556*edge+.11*f)*level;
 c+=IVORY*(.023+.091*edge)*level*Sea;
 return c;
}
float3 coral(Form i,float3 n,float3 v,float4 e){
 float k=i.q.z,t=i.q.w;
 float3 c=lerp(float3(.081,.44,.562),float3(.852,.194,.089),smoothstep(.46,.87,t));
 float edge=1-abs(dot(n,v));
 float glint=saturate(1.61-k)*(.45+.53*cos(i.p.y*3.1+T)*sin(i.p.x*.121+T*.31));
 float level=.041+.47*glint+.082*edge*edge;
 return c*level*Sea+.38*tint(e)*(.24+.77*glint);
}
float3 medusa(Form i,float3 n,float3 v,float4 e){
 float u=i.q.x,w=i.q.y,k=round(i.q.z);
 float seed=i.v.y,t=T*1.23+i.v.x*8;
 float glow=.46+.46*saturate(sin(t-.46));
 float ring=pow4(1-abs(dot(n,v)));
 float3 aqua=lerp(float3(.061,.672,.923),float3(.399,.192,.902),smoothstep(.12,.63,seed));
 float3 base=lerp(aqua,float3(1.42,.292,.237),smoothstep(.64,1,seed));
 float3 silkTone=lerp(float3(1.08,.235,.338),float3(.971,.712,.382),smoothstep(.28,.77,seed));
 float3 bio=lerp(base,silkTone,saturate(ring*.92+e.z*.36));
 float hot=saturate(e.x*.57+.61*e.z+e.y*.26+e.w*.61);
 float spoke=silk(u*16+.022*sin(w*29),.035);
 float thin=silk(u*48+.031*cos(w*11),.017);
 float bands=silk(w*25,.038),dots=beads(i.q.xy*float2(146,39),.108,.46);
 float a=saturate(1-.21*e.y-.39*e.w);
 float3 c=0;
 if(k<1.5){
   float edge=bell((w-.987)*86)+.39*bell((w-.943)*128);
   float flares=saturate(cos(8*TAU*u+.84*w))*.54+.33;
   float pulse=bell((frac(t*.16)-w)*9);
   float light=(.008+.046*thin+.033*bands+.109*spoke+.33*dots+.227*ring+.096*pulse)*(.45+flares)*glow;
   c=bio*light*(1+.52*hot)+edge*(.122+.31*flares)*silkTone;
   c+=base*.099*pow4(1-w);
   if(k>.5)c*=.49;
 }else if(k<2.5){
   c=(silkTone*.55+base*.098)*(.066+.41*ring+.61*dots)*glow;
 }else if(k<3.5){
   c=bio*(.014+.102*silk(w*3,.06)+.05*ring+.066*dots)*(1-u*.78);
 }else{
   float beat=pow(saturate(cos(t*2-u*20+6*i.q.w)),12);
   c=lerp(base,silkTone,beat)*(.078+beat*.49+.102*glow)*(1-u*.81);
 }
 c+=tint(e)*(.044+.117*ring+.08*dots);
 return c*Jellies*(.72+.91*hot)*i.v.z*1.38;
}
float4 psForm(Form i):SV_Target{
 float3 d=i.p-Eye.xyz;
 // A long orbit can pass behind or below a cliff. Cut away the foreground
 // relief in that view; keep nearby skeletal ribs unless the lens touches one.
 [branch] if(Flex>.01){
    float depth=dot(d,Forward.xyz);
    if(At.w==0 || At.w==5){
       float fade=smoothstep(max(.62,Flex*.73),max(1.38,Flex*.873),depth);
       clip(fade-hash21(floor(i.h.xy)));
    }
    if(At.w==4)clip(depth-min(1.56,Flex*.3));
 }
 float3 n=normalize(i.n+1e-8),v=normalize(-d);
 float4 e=echoes(i.p);
 float3 col=0;float density=.0098;
 [branch] if(At.w==1){
   col=whaleShade(i,n,v,e);
   density=.0052;
 }else if(At.w==2){
   col=subShade(i,n,v,e);density=.006;
 }else{
   if(At.w==3)return float4(medusa(i,n,v,e)*exp2(-length(d)*.021),0);
   if(At.w==4){col=ossein(i,n,v,e);density=.016;}
   else if(At.w==5){col=coral(i,n,v,e);density=.017;}
   else if(At.w==6){
      float3 fish=lerp(float3(.158,.56,.719),float3(1.24,.727,.252),smoothstep(.66,1,i.q.z));
      float glitter=pow(saturate(cos(T*1.63+i.q.y*7+i.p.x*.23)),6);
      float shine=(.027+glitter*.52+.122*abs(i.v.z)+.22*i.v.x)*(.46+.67*bell((i.v.y-.011)*17));
      col=fish*shine*Sea+tint(e)*(.211+.26*glitter);
      col*=.36+.64*smoothstep(-.561,-.19,i.v.w);
      col*=smoothstep(.09,1.5,length(d));
      density=.017;
   }
   else {col=ground(i,n,v,e);density=.019;}
 }
 if(At.w!=2)col+=beamColor(i.p)*(.261+.48*abs(dot(n,SX.xyz)));
 return float4(mist(col,d,density),1);
}
