#include "water.hlsli"
struct In{float3 p:POSITION;float3 n:NORMAL;float4 q:TEXCOORD;};
struct Sp{float4 h:SV_Position;float3 col:COLOR;float2 uv:TEXCOORD;};
Sp vsSpeck(In a,uint id:SV_VertexID){
 Sp o;
 float4 r=a.q; float3 p=a.p;
 float2 corner=float2(id&1,(id>>1)&1)*2-1;
 float size=0;
 float3 color=0;
 float aspect=1,angle=0;
 if(At.w==1){
    p=bend(p,0,0,0,0);
    float4 e=echoes(world(p));
    float energy=saturate(e.y*.81+e.w*.81+.44*e.z+.31*e.x);
    float isDust=smoothstep(.012,.41,r.x);
    float activity=.018+.38*energy+.32*abs(cos(r.y));
    float tide=sin(T*.73+r.z*23+p.x*.214);
    float height=r.x*(.205+.84*activity+.113*tide);
    float3 flow=float3(.71+.34*cos(p.x*.17+T*.37),.32+.31*sin(.49*T+p.x*.37+r.y*2),.23*cos(T*.477+p.x*.125+r.w*5));
    p+=height*(flow+a.n*.78);
    p+=.016*a.n;
    p=world(p);
    float rim=saturate(1-abs(dot(normalize(Eye.xyz-p),normalize(local(a.n)))));
    float warm=saturate((r.z-.87+.33*Param.y)*9+e.w+Gold+.93*e.z*isDust);
    float3 c=lerp(COLD,FIRE,warm);
    float speck=lerp(.089,.41,isDust)+.48*pow4(rim)+.67*isDust*energy;
    float lit=Life*speck*(.17+.72*pow4(r.w));
    color=(lit*c+tint(e)*(.18+.72*isDust))*(Param.y>.5?Param.x:Shown);
    size=.015+pow4(r.z)*.024+isDust*.0063;
    color*=.68+.19*sin(r.w*56+T*.71)+.15*sin(r.y*43+T*2);
    float loose=lerp(.036,.39,smoothstep(.018,.39,r.x));
    float emphasis=saturate((a.p.y+4)*.15+.24*rim);
    float clearEye=smoothstep(.9,3.76,length(a.p.xy-float2(24.45,-.48)));
    color*=loose*(.22+.78*emphasis)*(.4+.6*smoothstep(.021,8,a.p.x))*
          (.19+.81*clearEye)*smoothstep(1.41,8,length(Eye.xyz-p));
 }else if(At.w==8){
    // A stream leaves the little vessel. Each mote remembers the arc length
    // of the user's stroke and its own destination on the moving calf.
    float t=Param.x;
    float k=r.x,phase=r.y*TAU;
    float arrival=smoothstep(.58+2.92*k,2.41+2.52*k+.18*r.w,t);
    float depart=smoothstep(8.28+1.35*k+.54*r.z,11.26+1.1*k+.65*r.w,t);
    float sweep=4*arrival*(1-arrival);
    float tide=4*depart*(1-depart);
    float3 light=Sub.xyz+SX.xyz*1.2;
    float3 ink=a.p;
    float spread=.04+r.w*r.w*.44;
    ink+=float3(cos(phase+t*1.63),sin(phase+t*1.35),cos(phase+t*1.02))*spread;
    ink.y+=.104*sin(t*.88+.37*ink.x);
    ink.z+=.63*sin(t*.83+k*9);
    float3 flight=lerp(light,ink,arrival);
    float twist=t*3.1+phase+arrival*5;
    flight+=sweep*float3(-2.8+1.8*sin(twist),7+3.6*cos(twist)*r.w,3.8*sin(twist)*r.w+2);
    float3 skin=world(bend(a.n,0,0,0,0));
    p=lerp(flight,skin,depart);
    float a0=TAU*(r.x*3.1+r.z*.32)+t*1.71;
    p+=tide*float3(2.16*sin(a0+2)+3.2*cos(phase),4.8*sin(a0)+2.4*sin(phase)+3,5*cos(a0)+6*sin(phase));
    float hue=smoothstep(.1,.49,.45*cos(9*k+.75*t)+.48*r.z+.73*depart+1.42*smoothstep(5.21,6.94,t));
    float3 c=lerp(float3(.114,.78,1.52),lerp(FIRE,IVORY,.49*r.y),hue);
    float spark=.046+.32*pow4(r.z)+.43*pow4(sin(phase*6+4*t))*r.y;
    float amp=smoothstep(.08,.52,arrival)*(1-smoothstep(12.48,15.97,t));
    amp*=1-.52*depart+.31*tide;
    size=(.029+.064*pow4(r.y)+.029*pow4(r.z))*(.66+.45*r.w+.28*tide);
    color=c*spark*amp*(.39+1.75*sweep+.91*tide);
 }else if(At.w==7){
    // Harmonic traces on an expanding spherical wave. Each component is a
    // separate spatial curve, so the score can be explored from any angle.
    float radius=Param.x;
    float tone=Param.y;
    float phi=TAU*r.x;
    float band=floor(r.y*6)-2.5;
    float phi0=phi+band*.036;
    float modes=2+tone;
    float latitude=.187*sin(modes*phi0-.93*Param.z)
       +.151*cos((modes+1)*phi0+1.31*Param.z)
       +band*(.077+.061*cos(3*phi0+.54*Param.z));
    latitude+=(r.z-.5)*(.006+.031*r.w);
    float azimuth=phi+.34*Param.z+tone*.27;
    float3 dir=float3(cos(azimuth)*cos(latitude),sin(latitude),sin(azimuth)*cos(latitude));
    float3 q=dir*(radius+.096*r.z);
    q.xy=mul(rot((tone-3)*.114),q.xy);
    p=world(q);
    float3 tint=Param.w>.5?FIRE:spectral(tone);
    float gain=(.016+.66*pow4(r.w))*(.37+.7*pow4(sin(phi0*5+T*.71)));
    gain*=smoothstep(.97,3.51,radius)*(1-smoothstep(17,58,radius));
    size=.011+.00091*radius+.016*pow4(r.z);
    color=tint*gain*lerp(1.34,.77,Sea);
 }else if(At.w==2){
    // Shed, spiral and lift. Near the propeller the vortices are narrow and fast.
    float age=frac(r.x+T*(.166+.04*r.w));
    float dist=.08+age*(8+6*r.w);
    float phi=r.w*TAU+T*.62-5.3*age;
    float rad=(.057+.44*r.z)*(1+2.81*age);
    float2 shift=float2(sin(phi),cos(phi))*rad;
    float q=dist*1.35+T*1.27;
    float y=shift.x+age*age*(4.1*r.z+.63)+sin(q*.38)*age;
    float z=shift.y+sin(T*.43-dist*.43)*age*1.82+cos(q*.35)*age*.411;
    p=world(float3(-2.045-dist,y,z));
    float4 e=echoes(p);
    float scatter=1-smoothstep(0,.9,age);
    color=(COLD*(.212+.47*r.z)+tint(e)*.54+float3(.245,.33,.38))*.21*pow4(r.y);
    color*=scatter*(1-Sight*.83)*(.37+Sea*.63);
    size=.0052+.021*pow4(r.y);
 }else{
    float width=Param.x;
    p+=float3(sin(p.z*.24+T*.31)*.25+T*.142,-T*(.074+.131*r.z),sin(p.x*.313+T*.243)*.69);
    p=Eye.xyz+width*(frac((p-Eye.xyz)/width+.5)-.5);
    float d=length(p-Eye.xyz);
    float att=smoothstep(1,4,d)*(1-smoothstep(width*.296,width*.496,d));
    float w=pow4(r.y);
    float pulse=saturate(.51+.46*sin(T*(.477+r.w*.84)+r.y*82));
    float4 e=echoes(p);
    color=lerp(float3(.192,.59,.76),float3(.948,.714,.47),pow4(r.x))*
             ((.235+.89*w)*(.081+.86*pulse)*.52*Sea);
    color+=beamColor(p)*1.63;
    color+=tint(e)*(.24+.91*r.z);
    color*=att*Snow;
    size=(.012+.028*w)*width/112;
    if(d<5.5){size+=.071*saturate(1-d/5.5);color*=.128;}
 }
 o.h=project(p);
 float z=max(.07,o.h.w);
 float rr=size*Forward.w*.5*Pixels.y/z;
 float rmin=clamp(Pixels.y/980,1.04,2.91);
 float px=clamp(rr+.66,rmin,14*Pixels.y/1080);
 float intensity=saturate(rr/(rmin*.79));
 o.h.xy+=corner*px*(2/Pixels)*z;
 o.col=color*intensity*(1.06+1.53*intensity)*exp2(-z*.0058);
 o.uv=corner;
 if(dot(o.col,1)<.008)o.h.w=-1;
 return o;
}
float4 psSpeck(Sp i):SV_Target{return float4(i.col*pow(saturate(1-dot(i.uv,i.uv)),1.86),0);}
