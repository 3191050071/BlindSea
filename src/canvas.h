#pragma once
#include "renderer.h"
#include <dwrite_1.h>
using namespace D2D1;
using Color=D2D1_COLOR_F;
using Pt=D2D1_POINT_2F;
constexpr uint paper=0xE8F1F4,dim=0x98AFBE,teal=0x7CD9F9,glint=0xFFD298,copper=0xF2B879,baseInk=0x020A14;
enum Typeface:int{Sans,Serif,Mono,Latin,Song};
enum Side:int {Left,Centre,End};
inline Color ink(uint i,float a=1){return ColorF(i&0xffffff,sat(a));}
inline D2D1_RECT_F rect(float x,float y,float w,float h){return RectF(x,y,x+w,y+h);}
struct Hot{
 D2D1_RECT_F area;int action;
 bool has(float x,float y)const{return x>=area.left&&x<area.right&&y>=area.top&&y<area.bottom;}
};
struct Canvas{
 ComPtr<ID2D1Factory> d2;
 ComPtr<IDWriteFactory> dw;
 ComPtr<ID2D1RenderTarget> r;
 ComPtr<ID2D1SolidColorBrush> brush;
 std::unordered_map<uint,ComPtr<IDWriteTextFormat>> formats;
 float scale=1,W=1600,H=900,mx=-200,my=-200,alpha=1;
 float xcursor=0,ycursor=0;
 vector<Hot> areas;
 void init(){
    check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,d2.ReleaseAndGetAddressOf()),"Direct2D");
    check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)dw.ReleaseAndGetAddressOf()),"DirectWrite");
 }
 void release(){brush.Reset();r.Reset();}
 void setup(Renderer& g){
    release();if(!d2)init();
    ComPtr<IDXGISurface> surf;
    check(g.output.tex.As(&surf));
    auto props=RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
    check(d2->CreateDxgiSurfaceRenderTarget(surf.Get(),props,&r),"Direct2D target");
    check(r->CreateSolidColorBrush(ink(paper),&brush));
    r->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    scale=min(g.W/1440.f,g.H/900.f);W=g.W/scale;H=g.H/scale;
 }
 void mouse(float x,float y){mx=x/scale;my=y/scale;}
 int hit()const{for(auto i=areas.rbegin();i!=areas.rend();i++)if(i->has(mx,my))return i->action;return 0;}
 bool zone(int action,float x,float y,float w,float h){areas.push_back({rect(x,y,w,h),action});return areas.back().has(mx,my);}
 void begin(){areas.clear();alpha=1;r->BeginDraw();r->SetTransform(Matrix3x2F::Scale(scale,scale));}
 void finish(){check(r->EndDraw(),"Draw interface");}
 ID2D1SolidColorBrush* paint(uint color,float a=1){brush->SetColor(ink(color,alpha*a));return brush.Get();}
 void box(float x,float y,float w,float h,uint color,float a=1,float radius=0){
    if(a<=0||w<=0||h<=0)return;
    if(radius<=0)r->FillRectangle(rect(x,y,w,h),paint(color,a));
    else r->FillRoundedRectangle({rect(x,y,w,h),radius,radius},paint(color,a));
 }
 void outline(float x,float y,float w,float h,uint color,float a=1,float radius=0,float size=1){
    r->DrawRoundedRectangle({rect(x,y,w,h),radius,radius},paint(color,a),size);
 }
 void line(float x,float y,float u,float v,uint c,float a=1,float size=1){
    r->DrawLine({x,y},{u,v},paint(c,a),size);
 }
 void disc(float x,float y,float radius,uint c,float a=1){
    if(radius>0&&a>0)r->FillEllipse({{x,y},radius,radius},paint(c,a));
 }
 void ring(float x,float y,float radius,uint c,float a=1,float size=1){
    if(radius>0&&a>0)r->DrawEllipse({{x,y},radius,radius},paint(c,a),size);
 }
 void curve(Pt p,Pt a,Pt b,Pt c,uint col,float fade=1,float thickness=1){
    ComPtr<ID2D1PathGeometry> path;d2->CreatePathGeometry(&path);
    ComPtr<ID2D1GeometrySink> s;path->Open(&s);s->BeginFigure(p,D2D1_FIGURE_BEGIN_HOLLOW);
    s->AddBezier({a,b,c});s->EndFigure(D2D1_FIGURE_END_OPEN);s->Close();
    r->DrawGeometry(path.Get(),paint(col,fade),thickness);
 }
 void grad(float x,float y,float w,float h,uint c,float a,float b,bool alongX=false){
    if(w<=0||h<=0)return;
    D2D1_GRADIENT_STOP stops[]={{0,ink(c,alpha*a)},{1,ink(c,alpha*b)}};
    ComPtr<ID2D1GradientStopCollection> set;
    check(r->CreateGradientStopCollection(stops,2,&set));
    ComPtr<ID2D1LinearGradientBrush> br;
    check(r->CreateLinearGradientBrush(LinearGradientBrushProperties({x,y},{x+(alongX?w:0),y+(alongX?0:h)}),set.Get(),&br));
    r->FillRectangle(rect(x,y,w,h),br.Get());
 }
 IDWriteTextFormat* font(float size,int family,int weight){
    uint key=(uint(size*10)<<14)|(family<<10)|weight;
    if(formats.contains(key))return formats[key].Get();
    const wchar_t* faces[]={L"Microsoft YaHei UI",L"Noto Serif SC",L"Consolas",L"Bahnschrift",L"SimSun"};
    ComPtr<IDWriteTextFormat> f;
    check(dw->CreateTextFormat(faces[family],nullptr,(DWRITE_FONT_WEIGHT)weight,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"zh-cn",&f));
    f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    formats[key]=f;return f.Get();
 }
 float text(wstring content,float x,float y,float size,uint col=paper,float a=1,int family=Sans,int align=Left,float spacing=0,int weight=400){
    if(content.empty()||a*alpha<.002f)return 0;
    ComPtr<IDWriteTextLayout> l;
    check(dw->CreateTextLayout(content.c_str(),(uint)content.size(),font(size,family,weight),W*2,3*size,&l));
    if(abs(spacing)>.01f&&content.size()>1){
       ComPtr<IDWriteTextLayout1> l1;
       if(SUCCEEDED(l.As(&l1)))l1->SetCharacterSpacing(0,spacing,0,{0,(uint)content.size()-1});
    }
    DWRITE_TEXT_METRICS m{};l->GetMetrics(&m);
    float left=x-(align==Centre?m.width*.5f:align==End?m.width:0);
    r->DrawTextLayout({left-m.left,y-m.height*.5f-m.top},l.Get(),paint(col,a));
    return m.width;
 }
 void keycap(float x,float y,const wstring& t,float width=39,float a=1,uint color=paper){
    outline(x-width*.5f,y-15,width,30,color,a*.51f,5,1.16f);
    text(t,x,y-1,15,color,a,Latin,Centre,1.06f);
 }
 void soundLines(float x,float y,float radius,float t,uint c,float a,bool off=false){
    for(int j=-2;j<3;j++){
       float h=off?.08f:.14f+.74f*sq(cosf(.56f*j+2.3f*t+.31f*cosf(j*1.6f+t*4)));
       h*=radius;
       line(x+j*radius*.42f,y-h,x+j*radius*.42f,y+h,c,a,1.9f);
    }
    if(off)line(x-radius,y+radius,x+radius,y-radius,c,a,1.7f);
 }
 void arrow(float x,float y,int dir,uint c,float a,float width=20){
    line(x-width*.51f*dir,y,x+width*.51f*dir,y,c,a,1.47f);
    for(float s:{-1.f,1.f})line(x+.51f*width*dir,y,x+.18f*width*dir,y+s*.32f*width,c,a,1.47f);
 }
 void sigil(float x,float y,float s,float time,uint c=glint,float opacity=1){
    for(int dir:{-1,1})for(int i=0;i<7;i++){
       float f=i/6.f,k=dir*s;
       float t=sinf(1.21f*time+f*2+dir*.38f);
       curve({x+dir*s*(.02f+.14f*f),y+s*(.48f-f*.14f)},
        {x+k*(.04f+f*.16f),y-s*(.61f-.51f*f)},
        {x+k*.81f,y-s*(.23f-.24f*f)},
        {x+k*(1-.37f*f),y-s*(.48f-.42f*f+.035f*t)},c,opacity*(.97f-.089f*i),max(s*.021f,1.11f));
    }
 }
};
