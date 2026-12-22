static const float PI=3.14159265359, TAU=6.28318530718, NEAR=.065;
static const float3 COLD=float3(.135,.65,1.28), DEEP=float3(.031,.263,.58), FIRE=float3(1.72,.683,.182), IVORY=float3(1.64,1.23,.686);
cbuffer Frame: register(b0) {
 float4 Eye, Forward, Right, Up; // time, focal, aspect, number of waves
 float4 Sub, SX, SY, SZ, Head, WX, WY, WZ;
 float4 Tone, Water, Style, Lens;
 float4 Ball[16], Attr[16]; // origin, current radius; intensity, note, kind, age
};
cbuffer Object: register(b1) {float4 I,J,K,At,Param;}
#define T Eye.w
#define Expose Tone.x
#define Life Tone.y
#define Shown Tone.z
#define Sea Tone.w
#define Gold Water.x
#define Dark Water.y
#define Jellies Water.z
#define Snow Water.w
#define Sight Style.x
#define Lights Style.y
#define Mask Style.z
#define Fade Style.w
#define Pixels Lens.xy
#define Grain Lens.z
#define Flex Lens.w
Texture2D<float4> Tex:register(t0);
Texture2D<float> Dist:register(t1);
Texture2D<float4> Glow:register(t2);
Texture2D<float4> Detail:register(t3);
SamplerState ClampS:register(s0);
SamplerState WrapS:register(s1);
float sq(float x){return x*x;}
float pow4(float x){return sq(sq(x));}
float bell(float x){return exp2(-1.4427*x*x);}
float hash21(float2 p){
 float3 p3=frac(p.xyx*float3(.1031,.11369,.13787));
 p3+=dot(p3,p3.yzx+33.33);return frac((p3.x+p3.y)*p3.z);
}
float3 hash32(float2 p){
 float3 p3=frac(p.xyx*float3(.1031,.1030,.0973));
 p3+=dot(p3,p3.yxz+33.33);return frac((p3.xxy+p3.yzz)*p3.zyx);
}
float hash11(float v){v=frac(v*.1031);v*=v+33.33;v*=v+v;return frac(v);}
float2x2 rot(float a){float c=cos(a),s=sin(a);return float2x2(c,-s,s,c);}
float3 local(float3 p){return p.x*I.xyz+p.y*J.xyz+p.z*K.xyz;}
float3 world(float3 p){return At.xyz+local(p);}
float4 project(float3 p){
 float3 d=p-Eye.xyz;float z=dot(Forward.xyz,d);
 return float4(float2(dot(d,Right.xyz)*(Forward.w/Right.w),dot(d,Up.xyz)*Forward.w)+float2(Sub.w,SX.w)*(2*z/Pixels),NEAR,z);
}
float3 ray(float2 uv){
 float2 p=uv*float2(2,-2)+float2(-1,1)-float2(Sub.w,SX.w)*(2/Pixels);
 return normalize(Forward.xyz*Forward.w+Right.xyz*(p.x*Right.w)+Up.xyz*p.y);
}
float3 seaLight(float3 dir){
 float a=saturate(dir.y*.74+.51);
 float3 base=lerp(float3(.00033,.0014,.0036),float3(.0011,.013,.026),sq(a));
 float3 l=normalize(float3(-.44,.82,.328));
 float g=pow(saturate(dot(dir,l)),4.0);
 base+=float3(.002,.031,.044)*g;
 base*=1.02-.6*Dark;
 return base*Sea*.364+float3(.000038,.00012,.00062);
}
float3 mist(float3 col,float3 d,float density){
 float s=length(d);
 return lerp(seaLight(d/max(s,.001)),col,exp2(-s*density));
}
float3 beamColor(float3 p){
 float3 d=p-Sub.xyz;float t=dot(d,SX.xyz);float2 v=float2(dot(d,SY.xyz)+.47,abs(dot(d,SZ.xyz))-.75);
 float c=dot(v,v)/(sq(max(t,0)*.228)+.034);
 return float3(1.,.713,.386)*exp2(-1.61*c)*smoothstep(.8,1.18,t)*12*exp2(-.39*max(t,0))*Lights;
}
// A moving spherical front, a thin crest, and a slowly fading surveyed patch.
float3 spectral(float n){
   if(n<.5)return float3(.142,.424,1.56);
   if(n<1.5)return float3(.109,.78,1.42);
   if(n<2.5)return float3(.156,1.162,.83);
   if(n<3.5)return float3(.339,1.095,1.37);
   if(n<4.5)return float3(.569,.468,1.444);
   if(n<5.5)return float3(.986,.379,1.413);
   return float3(1.32,.271,.588);
}
float3 waterNote(){return SY.w<.5?COLD:spectral(SY.w-1);}
float4 echoes(float3 p){
 float4 result=0;
 [loop]for(int i=0;i<(int)Up.w;i++){
   float r=length(Ball[i].xyz-p);
   float x=Ball[i].w-r;
   float w=1.1+.014*r;
   float ring=exp2(-sq(x/(w*1.51)))*.61+exp2(-sq(x/(w*.25)))*2.68;
   float glow=smoothstep(-w*2,w*2,x)*exp2(-.016*max(x,0));
   float2 v=float2(glow,ring)*Attr[i].x*exp2(-r*.0041);
   result+=(Attr[i].z<.5||Attr[i].z>=1.5)?float4(v,0,0):float4(0,0,v);
 }
 result.xz=min(float2(2.55,2.55),result.xz);
 return result;
}
float3 tint(float4 q){return waterNote()*(.17*q.x+q.y)+FIRE*(.18*q.z+q.w);}
float3 bend(float3 p,float kind,float part,float u,float side){
 float a=saturate((p.x-25)/103);
 float swim=T*(1+.33*Param.y)+Param.y*4.39;
 float phase=swim*.652-p.x*.047;
 if(kind>5.5&&kind<6.5){
   float r=(.212*sin(swim*.367-.48*u+side*.38)+.067)*side;
   float3 c=float3(35,-4.2,-side*10.15);
   p.yz=c.yz+mul(rot(r),p.yz-c.yz);
   p.x+=sq(u)*3.38*sin(swim*.42-u);
 }
 float3 a0=p;
 p.y+=sin(phase)*(1.02+sq(a)*15.9)*smoothstep(4,78,p.x);
 p.z+=cos(phase*.818+.51)*(.46+a*a*9.2)*smoothstep(0,72,p.x);
 p.x-=2.84*sq(a)*sq(cos(phase));
 p.y+=sin(T*.482-.3)*.56;
 p.y+=.251*cos(T*.64+p.x*.04)*smoothstep(0,12,-a0.y);
 if(kind>6.5&&kind<7.5){
   p.y+=sq(u)*3.16*sin(phase+.87)+a0.z*.106*sin(phase*.82);
 }
 return p;
}
// Separated luminous samples with anisotropic line filtering at greater distances.
float silk(float coord,float width){
 float x=abs(frac(coord+.5)-.5);
 float f=max(fwidth(coord),.0005);
 float v=saturate((width+.53*f-x)/f)*min(1,2*width/f);
 return lerp(v,width*2,smoothstep(.45,1.3,f));
}
float beads(float2 x,float radius,float jitter){
 float3 h=hash32(floor(x));
 float2 q=frac(x)-.5+(h.xy-.5)*jitter;
 float2 fw=fwidth(x);
 float aa=clamp(max(fw.x,fw.y),.006,1);
 float m=radius*lerp(.61,1.32,h.z);
 float d=length(q);
 float a=saturate((m-d)/aa+.5)*min(1,2.25*m/aa);
 return lerp(a,PI*radius*radius,smoothstep(.58,1.57,aa));
}
float3 isophote(float3 a,float3 b,float t){return lerp(a,b,saturate(t));}
