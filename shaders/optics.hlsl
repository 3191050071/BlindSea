#include "water.hlsli"
struct Pixel{float4 pos:SV_Position;float2 uv:TEXCOORD;};
Pixel vsScreen(uint id:SV_VertexID){
 Pixel p;p.uv=float2((id<<1)&2,id&2);p.pos=float4(p.uv*float2(2,-2)+float2(-1,1),0,1);return p;
}
float4 psSea(Pixel i):SV_Target{
 float3 dir=ray(i.uv);
 float3 c=seaLight(dir);
 float2 xz=dir.xz/(abs(dir.y+.31)+.58);
 float2 p=xz*.364+Eye.xz*.00096;
 float3 n=Detail.Sample(WrapS,p+T*.00071).xyz;
 float shafts=Detail.Sample(WrapS,p*float2(1.44,.31)+n.yz*.03+float2(-T*.002,T*.0008)).x;
 c*=.683+.48*n.y+.35*pow(abs(shafts),2.2);
 c+=Sea*float3(.002,.021,.043)*pow(shafts,3)*saturate(dir.y+.4)*(1-Dark);
 return float4(c,1);
}
// Integrate a finite light cone along a viewing ray. Local sample spacing follows its waist.
float3 cast(float3 dir,float maxT,float side){
 float3 pos=Sub.xyz+SX.xyz*1.076-SY.xyz*.467+SZ.xyz*(.754*side);
 float3 p=pos-Eye.xyz;float t=dot(p,dir);float3 nd=normalize(SX.xyz+SZ.xyz*side*.057+SY.xyz*.016);
 float3 q=p-dir*t;
 float cd=dot(nd,dir);
 float dist=length(q);
 float e=dot(p,nd),k=dot(q,nd);
 float best=clamp(-k/max(.001,1-cd*cd),.001,19.0);
 float mid=t+cd*best;
 float radius=.164+best*.206;
 float l2=max(0,dot(q,q)+best*(2*k+best*(1-cd*cd)));
 float energy=exp2(-3.3*l2/(radius*radius));
 float a=1-smoothstep(maxT-.38,maxT+radius*1.6,mid);
 float alpha=energy*(.43+.85*pow(saturate(-cd),4))*saturate((mid-.08)*7)*a*
             exp2(-best*.219)*smoothstep(.0,.63,best)*(1-smoothstep(14,19,best));
 float lens=exp2(-dist*dist*7)*saturate(t)*smoothstep(t-.31,t+.13,maxT)*saturate(.8-cd);
 return float3(1.48,.831,.354)*(alpha*.169+.23*lens)*Lights*(1-Sight);
}
float3 lamp(float3 dir,float maxT,float3 c,float3 pos,float size){
 float3 delta=pos-Eye.xyz;
 float t=dot(dir,delta);
 float d2=dot(delta-dir*t,delta-dir*t);
 float v=saturate((maxT-t+.18)*7)*saturate(t)*exp2(-.009*t);
 return c*v*(exp2(-d2/sq(size))*.9+exp2(-d2/sq(size*4))*.106);
}
float4 psLight(Pixel i):SV_Target{
 float3 d=ray(i.uv);
 float z=Dist.Load(int3(i.pos.xy,0));
 float t=NEAR/max(1e-6,z*dot(d,Forward.xyz));
 float3 col=Tex.Load(int3(i.pos.xy,0)).xyz;
 // Attenuated light columns. Integrate the intervening water only up to the first echo.
 float3 toSun=normalize(float3(-.285,.924,.354));
 float sun=saturate(dot(d,toSun)*.66+.34);
 float2 drift=float2(T*.0015,T*.00046);
 float2 entry=(Eye.xz-Eye.y*toSun.xz/toSun.y)*.0046;
 float2 axis=(d.xz-d.y*toSun.xz/toSun.y)*.0046;
 float maxD=min(t,159);
 float turb=0;
 [unroll] for(int j=0;j<7;j++){
   float f=(j+.4)/7;
   float z0=f*maxD;
   float2 q=entry+axis*z0;
   float2 cl=Detail.SampleLevel(WrapS,q+drift,.46+f*2.31).xz;
   float w=saturate(1.61*cl.x+.69*cl.y-.69);
   turb+=w*w*exp2(-z0*.013);
 }
 float scatter=turb*maxD/473.0;
 float g=saturate((d.y+.47)*1.39);
 float3 mist=lerp(float3(.00035,.004,.011),float3(.0025,.037,.064),g);
 col+=mist*(.39+4.39*pow4(sun))*scatter*(1-.91*Dark)*Sea;
 float fwd=pow(saturate(dot(d,toSun)),16);
 col+=Sea*float3(.047,.214,.27)*fwd*(1-exp2(-t*.019))*(1-.8*Dark);
 col+=cast(d,t,-1)+cast(d,t,1);
 col+=lamp(d,t,FIRE*(.23+.24*pow(saturate(sin(T*3.82)),14)),Sub.xyz-.73*SX.xyz+1.338*SY.xyz,.176);
 col+=lamp(d,t,COLD*.135,Sub.xyz-1.74*SX.xyz,.51);
 [loop]for(int k=0;k<(int)Up.w;k++){
   float3 source=Ball[k].xyz-Eye.xyz;
   float r=Ball[k].w;
   float center=dot(source,d);
   float3 v=source-center*d;
   float h=length(v);
   float delta=h-r;
   float width=.077+.0041*r;
   float b=smoothstep(0,width*4,min(center,t-center+sqrt(max(0,r*r-h*h))));
   float fine=exp2(-abs(delta)/(width*.26));
   float spread=exp2(-abs(delta+width*5.3)/(width*.51));
   float echo=exp2(-abs(delta+width*12.4)/(width*.41));
   float j=exp2(-abs(delta)/width);
   float edge=b*(j*.163+.23*fine+.068*spread+.025*echo+exp2(-abs(delta)/(width*4))*.044);
   float side=smoothstep(-width,width,r-h);
   float l=sqrt(max(0,r*r-h*h));
   float fog=(.073+.22*exp2(-l/(.088*r+1)))*side;
   fog*=smoothstep(0,1,center+l)*smoothstep(-1,0,t-center+l);
   float3 c=Attr[k].z>=1.5?spectral(Attr[k].y):Attr[k].z<.5?COLD:FIRE;
   float angular=.221+.71*sq(dot(normalize(v+1e-5),float3(.67,-.64,.38)));
   col+=c*(edge+.058*fog)*angular*Attr[k].x*smoothstep(.52,2.48,r)*exp2(-r*.044);
 }
 return float4(clamp(col,0,42),1);
}
float4 psDown(Pixel i):SV_Target{
 float2 u=i.uv,px=Param.xy*.56;
 float4 a=Tex.Sample(ClampS,u+px);
 float4 b=Tex.Sample(ClampS,u+float2(-px.x,px.y));
 float4 c=Tex.Sample(ClampS,u+float2(px.x,-px.y));
 float4 d=Tex.Sample(ClampS,u-px);
 float3 g=(a.rgb+b.rgb+c.rgb+d.rgb)*.25;
 if(Param.z>.5){float m=max(g.r,max(g.b,g.g));g*=saturate((m-.027)/max(.19,m));}
 return float4(min(g,12),1);
}
float4 psUp(Pixel i):SV_Target{
 float2 u=i.uv,s=Param.xy*.85;
 float3 a=0;
 [unroll]for(int y=-1;y<=1;y++)[unroll]for(int x=-1;x<=1;x++){
    float w=(x==0?2:1)*(y==0?2:1);
    a+=Tex.Sample(ClampS,u+float2(x,y)*s).xyz*w;
 }
 return float4(a/16*.73,0);
}
float3 film(float3 x){
 float3 y=x*(2.51*x+.03)/(x*(2.43*x+.59)+.14);
 float3 low=x*(.64/(1+x));
 return saturate(lerp(low,y,smoothstep(.0007,.101,x)));
}
float4 psFinal(Pixel i):SV_Target{
 float2 u=i.uv;
 float2 v=u-.5;
 float3 raw=Tex.Sample(ClampS,u).rgb;
 float3 glow=Glow.Sample(ClampS,u).rgb;
 float3 col=(raw+.071*glow)*Expose;
 float r2=dot(v,v);
 col*=1-.65*r2;
 col=pow(film(max(0,col)),1/2.2);
 float grain=(hash21(i.pos.xy+frac(T)*12)-.5);
 col=col*float3(.988,1.004,1.012)+float3(.0004,.001,.004)+Grain*grain*.018;
 col*=Fade;
 if(min(u.y,1-u.y)<Mask)col=0;
 return float4(col,1);
}

float4 psAdd(Pixel i):SV_Target{
 float3 c=Tex.Load(int3(i.pos.xy,0)).rgb;
 return float4(min(c,20)*Param.x,1);
}
