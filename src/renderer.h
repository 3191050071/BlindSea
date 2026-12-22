#pragma once
#include "leviathan.h"
#include "craft.h"
#include "abyss.h"
#include "shoal.h"
#include "clearance.h"
extern "C" { __declspec(dllexport) DWORD NvOptimusEnablement=1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance=1; }
struct Target {
 ComPtr<ID3D11Texture2D> tex;
 ComPtr<ID3D11RenderTargetView> rtv;
 ComPtr<ID3D11ShaderResourceView> view;
 ComPtr<ID3D11DepthStencilView> dep;
 int w=0,h=0;
 void create(ID3D11Device* dev,int x,int y,bool depth=false,bool final=false) {
    *this={};w=x;h=y;
    D3D11_TEXTURE2D_DESC td{};
    td.Width=x;td.Height=y;td.MipLevels=td.ArraySize=td.SampleDesc.Count=1;
    td.Format=depth?DXGI_FORMAT_R32_TYPELESS:final?DXGI_FORMAT_B8G8R8A8_UNORM:DXGI_FORMAT_R16G16B16A16_FLOAT;
    td.BindFlags=D3D11_BIND_SHADER_RESOURCE|(depth?D3D11_BIND_DEPTH_STENCIL:D3D11_BIND_RENDER_TARGET);
    check(dev->CreateTexture2D(&td,nullptr,&tex),"Allocate target");
    if(!depth){
      check(dev->CreateRenderTargetView(tex.Get(),nullptr,&rtv));
      check(dev->CreateShaderResourceView(tex.Get(),nullptr,&view));
    }else{
      D3D11_DEPTH_STENCIL_VIEW_DESC dd{};dd.Format=DXGI_FORMAT_D32_FLOAT;dd.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
      check(dev->CreateDepthStencilView(tex.Get(),&dd,&dep));
      D3D11_SHADER_RESOURCE_VIEW_DESC sd{};sd.Format=DXGI_FORMAT_R32_FLOAT;sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sd.Texture2D.MipLevels=1;
      check(dev->CreateShaderResourceView(tex.Get(),&sd,&view));
    }
 }
};
struct Model{
 ComPtr<ID3D11Buffer> vb,ib;uint count=0;
};
struct Renderer{
 ComPtr<ID3D11Device> dev;
 ComPtr<ID3D11DeviceContext> dc;
 ComPtr<IDXGISwapChain1> swap;
 ComPtr<ID3D11Texture2D> swapBuffer,staging;
 ComPtr<ID3D11InputLayout> formInput,pointInput;
 ComPtr<ID3D11VertexShader> vsForm,vsScreen,vsSpeck;
 ComPtr<ID3D11PixelShader> psForm,psSea,psLight,psDown,psUp,psFinal,psSpeck,psAdd;
 ComPtr<ID3D11Buffer> frameCB,modelCB;
 ComPtr<ID3D11DepthStencilState> dWrite,dRead,dNone;
 ComPtr<ID3D11BlendState> add,alpha;
 ComPtr<ID3D11RasterizerState> raster;
 ComPtr<ID3D11SamplerState> sampler[2];
 ComPtr<ID3D11ShaderResourceView> noiseView;
 Target hdr,depth,bloom[6],lit,output,accum;
 int W=0,H=0; bool soft=false;
 wstring gpuName;
 Model whale,boat,fleck,snow;
 int tier=2;
 uint64_t tris=0;
 void gpu(HWND hwnd,int w,int h){
    ComPtr<IDXGIFactory2> factory;
    check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
    ComPtr<IDXGIAdapter1> picked;
    DXGI_ADAPTER_DESC1 best{};size_t high=0;
    for(uint i=0;;i++){
       ComPtr<IDXGIAdapter1> a;
       if(FAILED(factory->EnumAdapters1(i,&a)))break;
       DXGI_ADAPTER_DESC1 desc{};
       a->GetDesc1(&desc);
       if(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)continue;
       if(desc.DedicatedVideoMemory>=high){high=desc.DedicatedVideoMemory;picked=a;best=desc;}
    }
    D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
    auto open=[&](IDXGIAdapter* a,D3D_DRIVER_TYPE driver){
       return D3D11CreateDevice(a,driver,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,&level,1,D3D11_SDK_VERSION,&dev,nullptr,&dc);};
    if(picked&&SUCCEEDED(open(picked.Get(),D3D_DRIVER_TYPE_UNKNOWN)))gpuName=best.Description;
    else if(SUCCEEDED(open(nullptr,D3D_DRIVER_TYPE_HARDWARE)))gpuName=L"Direct3D";
    else{soft=true;check(open(nullptr,D3D_DRIVER_TYPE_WARP),"Direct3D 11");gpuName=L"WARP";}
    if(hwnd){
      DXGI_SWAP_CHAIN_DESC1 d{};
      d.Width=w;d.Height=h;d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;d.SampleDesc.Count=1;
      d.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;d.BufferCount=2;
      d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.Scaling=DXGI_SCALING_STRETCH;
      check(factory->CreateSwapChainForHwnd(dev.Get(),hwnd,&d,nullptr,nullptr,&swap),"SwapChain");
      factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
      ComPtr<IDXGIDevice1> gd; if(SUCCEEDED(dev.As(&gd)))gd->SetMaximumFrameLatency(1);
    }
 }
 void resize(int w,int h){
    dc->ClearState();
    W=w;H=h;accum={};staging.Reset();swapBuffer.Reset();
    if(swap){
      check(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"Resize");
      check(swap->GetBuffer(0,IID_PPV_ARGS(&swapBuffer)));
    }
    depth.create(dev.Get(),w,h,true);
    hdr.create(dev.Get(),w,h);
    lit.create(dev.Get(),w,h);
    output.create(dev.Get(),w,h,false,true);
    for(auto& b:bloom){w=max(1,w/2);h=max(1,h/2);b.create(dev.Get(),w,h);}
 }
 void init(HWND win,int w,int h){
    gpu(win,w,h);
    auto vs=[&](int id,ComPtr<ID3D11VertexShader>& shader){
       auto b=resource(id);check(dev->CreateVertexShader(b.data,b.size,nullptr,&shader),"Vertex shader");
    };
    auto ps=[&](int id,ComPtr<ID3D11PixelShader>& shader){
       auto b=resource(id);check(dev->CreatePixelShader(b.data,b.size,nullptr,&shader),"Pixel shader");
    };
    vs(100,vsForm);ps(101,psForm);vs(102,vsSpeck);ps(103,psSpeck);vs(104,vsScreen);
    ps(105,psSea);ps(106,psLight);ps(107,psDown);ps(108,psUp);ps(109,psFinal);ps(110,psAdd);
    for(int pass=0;pass<2;pass++){
      D3D11_INPUT_ELEMENT_DESC el[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0},{"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12},{"TEXCOORD",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24}};
      if(pass)for(auto& e:el){e.InputSlotClass=D3D11_INPUT_PER_INSTANCE_DATA;e.InstanceDataStepRate=1;}
      auto b=resource(pass?102:100);
      check(dev->CreateInputLayout(el,3,b.data,b.size,pass?pointInput.GetAddressOf():formInput.GetAddressOf()),"Layout");
    }
    auto state=[&](bool r,bool w,ComPtr<ID3D11DepthStencilState>& st){
       D3D11_DEPTH_STENCIL_DESC d{};d.DepthEnable=r;d.DepthWriteMask=w?D3D11_DEPTH_WRITE_MASK_ALL:D3D11_DEPTH_WRITE_MASK_ZERO;d.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;
       check(dev->CreateDepthStencilState(&d,&st));
    };state(true,true,dWrite);state(true,false,dRead);state(false,false,dNone);
    D3D11_BLEND_DESC bd{};auto& b=bd.RenderTarget[0];b.BlendEnable=true;b.SrcBlend=D3D11_BLEND_ONE;b.DestBlend=D3D11_BLEND_ONE;
    b.BlendOp=b.BlendOpAlpha=D3D11_BLEND_OP_ADD;b.SrcBlendAlpha=D3D11_BLEND_ONE;b.DestBlendAlpha=D3D11_BLEND_ZERO;b.RenderTargetWriteMask=15;
    check(dev->CreateBlendState(&bd,&add));
    b.SrcBlend=D3D11_BLEND_SRC_ALPHA;b.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;check(dev->CreateBlendState(&bd,&alpha));
    D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    check(dev->CreateRasterizerState(&rd,&raster));
    for(int i=0;i<2;i++){
       D3D11_SAMPLER_DESC d{};d.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;d.AddressU=d.AddressV=d.AddressW=i?D3D11_TEXTURE_ADDRESS_WRAP:D3D11_TEXTURE_ADDRESS_CLAMP;d.MaxLOD=FLT_MAX;
       check(dev->CreateSamplerState(&d,&sampler[i]));
    }
    frameCB=buffer(nullptr,sizeof(Params),D3D11_BIND_CONSTANT_BUFFER);
    modelCB=buffer(nullptr,sizeof(ObjectCB),D3D11_BIND_CONSTANT_BUFFER);
    noiseMap();resize(w,h);
 }
 ComPtr<ID3D11Buffer> buffer(const void* p,uint size,uint mode){
    D3D11_BUFFER_DESC d{}; d.ByteWidth=size;d.Usage=p?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DEFAULT;d.BindFlags=mode;
    D3D11_SUBRESOURCE_DATA s{p};
    ComPtr<ID3D11Buffer> buf;check(dev->CreateBuffer(&d,p?&s:nullptr,&buf),"GPU buffer");return buf;
 }
 void noiseMap(){
    const int n=512;
    vector<uint> pixels(n*n);
    Rng r;
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
       float weights[]={.57f,.26f,.14f,.071f,.044f,.022f};
       uint p=0;
       for(int k=0;k<3;k++){
         float val=0;
         for(int l=0;l<6;l++){
           int cell=(4<<k)<<l;
           float a=x*float(cell)/n,b=y*float(cell)/n;
           int i=int(a),j=int(b);float dx=smooth(a-i),dy=smooth(b-j);
           auto h=[&](int q,int v){return hashGrid(q%cell+(k+67*l)*712,v%cell);};
           val+=weights[l]*mix(mix(h(i,j),h(i+1,j),dx),mix(h(i,j+1),h(i+1,j+1),dx),dy);
         }
         p|=uint(sat((val-.55f)*1.38f+.49f)*255)<<(k*8);
       } pixels[y*n+x]=p|(r.next()&0xff000000);
    }
    D3D11_TEXTURE2D_DESC d{};d.Width=d.Height=n;d.ArraySize=d.SampleDesc.Count=1;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
    ComPtr<ID3D11Texture2D> t;
    check(dev->CreateTexture2D(&d,nullptr,&t));dc->UpdateSubresource(t.Get(),0,nullptr,pixels.data(),n*4,0);
    check(dev->CreateShaderResourceView(t.Get(),nullptr,&noiseView));dc->GenerateMips(noiseView.Get());
 }
 template<class Func> Model model(Func fill){
    Surface m;fill(m);Model b;
    if(m.v.empty())return b;
    b.vb=buffer(m.v.data(),m.v.size()*sizeof(Vertex),D3D11_BIND_VERTEX_BUFFER);
    if(!m.f.empty()){b.ib=buffer(m.f.data(),m.f.size()*sizeof(uint),D3D11_BIND_INDEX_BUFFER);b.count=(uint)m.f.size();}
    else b.count=(uint)m.v.size();
    tris+=m.f.size()/3;
    return b;
 }
 void load(){
    whale=model(animal::loft);boat=model(vessel::build);
    fleck=model([](Surface& m){animal::dust(m,149000);});
    snow=model([](Surface& m){
       Rng r(955);
       for(int i=0;i<55000;i++) m.v.push_back({r.sv()*64,{},F(r.f(),r.f(),r.f(),r.f())});
    });
    loadWorld();
 }
 space::Index boundaries;
 Model bed,cliffs,bones,fans,fish,medusa,lantern,writing;
 Constellation inscription;
 vector<life::Jelly> jellies;
 void loadWorld(){
    bed=model(abyss::terrain);
    cliffs=model([this](Surface& m){abyss::pillars(m);if(swap)boundaries.read(m);});
    bones=model([this](Surface& m){abyss::grave(m);if(swap)boundaries.read(m);});
    fans=model(abyss::fans);
    fish=model(life::school);
    medusa=model([](Surface& m){life::bellShape(m,true);});
    lantern=model([](Surface& m){life::bellShape(m,false);});
    jellies=life::swarm();
 }
 void drawWorld(const Scene& s){
    draw(fish,{},6);
    draw(bones,{},4);
    draw(fans,{},5);
    draw(cliffs);draw(bed);
    if(s.lanterns<.001f)return;
    blend(add.Get());dc->OMSetDepthStencilState(dRead.Get(),0);
    V front=s.cam.front();
    for(auto& j:jellies){
       auto b=j.pose(s.t);
       V d=b.p-s.cam.eye;
       float l=len(d);
       if(l>144||dot(d,front)<.39f*l-6*j.size)continue;
       float fade=ease(144,72,l)*ease(.32f,1.68f,l/j.size);
       const auto& mesh=l/j.size<(tier>0?15:8)?medusa:lantern;
       draw(mesh,b,3,F(j.phase,j.kind,fade,0));
    }
 }
 void params(const Scene& s){
    auto& c=s.cam;
    Params d{};
    int j=0;
    for(auto u:s.waves){
       float a=s.t-u.born,rad=a*u.speed;if(a<0||rad>758||u.power<.001f)continue;
       d.pulse[j]=F(u.p,rad);
       d.extra[j++]=F(u.power*ease(758,472,rad),u.tone,u.type,a);
    }
    d.eye=F(c.eye,s.t);d.forward=F(c.front(),c.focal());d.right=F(c.right(),float(W)/H);d.up=F(c.up(),float(j));
    d.sub=F(s.sub.p,s.jitterX);d.subx=F(s.sub.i,s.jitterY);d.suby=F(s.sub.j);d.subz=F(s.sub.k);
    if(s.musical>.5f){
      int recent=-1;
      for(int k=0;k<j;k++)if(d.extra[k].z>=1.5f&&(recent<0||d.extra[k].w<d.extra[recent].w))recent=k;
      if(recent>=0&&d.extra[recent].w<5.2f)d.suby.w=d.extra[recent].y+1;
    }
    d.whale=F(s.whale.p);d.wx=F(s.whale.i);d.wy=F(s.whale.j);d.wz=F(s.whale.k);
    d.tone=F(s.exposure,s.whaleLight,s.visible,s.blue);
    d.water=F(s.gold,s.abyss,s.lanterns,s.snow);
    d.style=F(s.view,s.beams,s.bars,s.fade);d.lens=F(float(W),float(H),s.grain,s.musical>.5f?len(c.eye-c.at):0.f);
    dc->UpdateSubresource(frameCB.Get(),0,nullptr,&d,0,0);
    ID3D11Buffer* bufs[]={frameCB.Get(),modelCB.Get()};
    dc->VSSetConstantBuffers(0,2,bufs);dc->PSSetConstantBuffers(0,2,bufs);
    ID3D11SamplerState* samplers[]={sampler[0].Get(),sampler[1].Get()};
    dc->PSSetSamplers(0,2,samplers);dc->VSSetSamplers(0,2,samplers);
    dc->PSSetShaderResources(3,1,noiseView.GetAddressOf());
    dc->RSSetState(raster.Get());
 }
 void item(Basis b={},float kind=0,F extra={}){
    ObjectCB o{F(b.i),F(b.j),F(b.k),F(b.p,kind),extra};
    dc->UpdateSubresource(modelCB.Get(),0,nullptr,&o,0,0);
 }
 void target(Target& t,bool test=false){
    ID3D11ShaderResourceView* empty[3]{};dc->PSSetShaderResources(0,3,empty);
    dc->OMSetRenderTargets(1,t.rtv.GetAddressOf(),test?depth.dep.Get():nullptr);
    D3D11_VIEWPORT v{0,0,float(t.w),float(t.h),0,1};
    dc->RSSetViewports(1,&v);
 }
 void blend(ID3D11BlendState* b=nullptr){dc->OMSetBlendState(b,nullptr,0xffffffff);}
 void screen(Target& t,ID3D11PixelShader* ps,Target* tex=nullptr,Target* z=nullptr,Target* glow=nullptr,bool plus=false){
    target(t);blend(plus?add.Get():nullptr);
    dc->OMSetDepthStencilState(dNone.Get(),0);
    dc->IASetInputLayout(nullptr);dc->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    dc->VSSetShader(vsScreen.Get(),nullptr,0);dc->PSSetShader(ps,nullptr,0);
    ID3D11ShaderResourceView* views[]={tex?tex->view.Get():nullptr,z?z->view.Get():nullptr,glow?glow->view.Get():nullptr};
    dc->PSSetShaderResources(0,3,views);dc->Draw(3,0);
 }
 void opaque(){
    blend();dc->OMSetDepthStencilState(dWrite.Get(),0);
    dc->IASetInputLayout(formInput.Get());dc->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    dc->VSSetShader(vsForm.Get(),nullptr,0);dc->PSSetShader(psForm.Get(),nullptr,0);
 }
 void scatter(){
    blend(add.Get());dc->OMSetDepthStencilState(dRead.Get(),0);
    dc->IASetInputLayout(pointInput.Get());
    dc->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    dc->VSSetShader(vsSpeck.Get(),nullptr,0);dc->PSSetShader(psSpeck.Get(),nullptr,0);
 }
 void draw(const Model& m,Basis b={},float kind=0,F data={},float fraction=1){
    if(!m.count)return;item(b,kind,data);
    uint stride=sizeof(Vertex),offset=0;
    dc->IASetVertexBuffers(0,1,m.vb.GetAddressOf(),&stride,&offset);
    if(m.ib){
       dc->IASetIndexBuffer(m.ib.Get(),DXGI_FORMAT_R32_UINT,0);
       dc->DrawIndexed(m.count,0,0);
    }else dc->DrawInstanced(4,uint(m.count*fraction),0,0);
 }
 void traceFrame(const Scene& s){
    params(s);
    screen(hdr,psSea.Get());
    target(hdr,true);
    dc->ClearDepthStencilView(depth.dep.Get(),D3D11_CLEAR_DEPTH,0,0);
    opaque();
    draw(boat,s.sub,2);
    if(s.visible>.0001f)draw(whale,s.whale,1);
    if(s.young>.001f)draw(whale,s.calf,1,{s.young,1,0,0});
    drawWorld(s);
    scatter();
    if(s.visible>.0001f)draw(fleck,s.whale,1,{},tier==0?.38f:1.f);
    if(s.young>.001f)draw(fleck,s.calf,1,{s.young,1,0,0},.57f);
    if(s.ink){
       if(s.ink!=inscription){
          inscription=s.ink;
          writing.vb=buffer(s.ink->data(),uint(sizeof(Vertex)*s.ink->size()),D3D11_BIND_VERTEX_BUFFER);
          writing.count=uint(s.ink->size());
       }
       draw(writing,s.calf,8,F(s.inkAge,1,0,0));
    }
    draw(snow,{},0,F(128,0,0,0),tier==0?.54f:1.f);
    draw(snow,s.sub,2,{},.046f);
    if(s.musical>.5f){
       for(auto& w:s.waves){
          float age=s.t-w.born;if(age<0||age*w.speed>58)continue;
          float gold=w.type>.5f&&w.type<1.5f?1.f:0.f;
          draw(snow,Basis::from(w.p),7,{age*w.speed,w.tone,age,gold},tier==0?.091f:.202f);
       }
    }
    screen(lit,psLight.Get(),&hdr,&depth);
 }
 void grade(Target& source){
    Target* last=&source;
    for(auto& b:bloom){
       item({},0,{1.f/last->w,1.f/last->h,last==&source?1.f:0.f,0});
       screen(b,psDown.Get(),last);last=&b;
    }
    for(int j=4;j>=0;j--){
       item({},0,{1.f/last->w,1.f/last->h,0,0});
       screen(bloom[j],psUp.Get(),last,nullptr,nullptr,true);last=&bloom[j];
    }
    screen(output,psFinal.Get(),&source,nullptr,&bloom[0]);
    dc->OMSetRenderTargets(0,nullptr,nullptr);
 }
 void render(const Scene& s){traceFrame(s);grade(lit);}
 template<class Sample> void integrate(int n,Sample sample){
    if(n<=1){render(sample(0.f));return;}
    if(accum.w!=W||accum.h!=H)accum.create(dev.Get(),W,H);
    n=min(n,8);
    constexpr float sx[]={-.375f,.125f,.375f,-.125f,-.0625f,.4375f,-.4375f,.0625f};
    constexpr float sy[]={-.125f,-.375f,.125f,.375f,-.4375f,-.0625f,.0625f,.4375f};
    for(int i=0;i<n;i++){
       Scene s=sample((i+.5f)/n-.5f);
       s.jitterX=n==2?(i?.25f:-.25f):sx[i];
       s.jitterY=n==2?(i?-.25f:.25f):sy[i];
       traceFrame(s);
       item({},0,{1.f/n,0,0,0});
       screen(accum,psAdd.Get(),&lit,nullptr,nullptr,i>0);
    }
    grade(accum);
 }
 void present(bool vsync=true){
    if(swap){
       dc->CopyResource(swapBuffer.Get(),output.tex.Get());check(swap->Present(vsync?1:0,0),"Present");
    }
 }
 void copyPixels(vector<uint8_t>& bytes){
    if(!staging){
       D3D11_TEXTURE2D_DESC t{};output.tex->GetDesc(&t);t.BindFlags=0;t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;t.Usage=D3D11_USAGE_STAGING;
       check(dev->CreateTexture2D(&t,nullptr,&staging));
    }
    dc->CopyResource(staging.Get(),output.tex.Get());
    D3D11_MAPPED_SUBRESOURCE p{};
    check(dc->Map(staging.Get(),0,D3D11_MAP_READ,0,&p),"Read pixels");
    bytes.resize(size_t(W)*H*4);
    for(int y=0;y<H;y++)memcpy(bytes.data()+size_t(y)*W*4,(uint8_t*)p.pData+size_t(p.RowPitch)*y,W*4);
    dc->Unmap(staging.Get(),0);
 }
 void save(fs::path name){
    vector<uint8_t> v;copyPixels(v);
    for(size_t i=3;i<v.size();i+=4)v[i]=255;
    ComPtr<IWICImagingFactory> wf;
    check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wf)));
    ComPtr<IWICStream> s;check(wf->CreateStream(&s));check(s->InitializeFromFilename(name.c_str(),GENERIC_WRITE),"Screenshot");
    ComPtr<IWICBitmapEncoder> e;check(wf->CreateEncoder(GUID_ContainerFormatPng,nullptr,&e));check(e->Initialize(s.Get(),WICBitmapEncoderNoCache));
    ComPtr<IWICBitmapFrameEncode> f;check(e->CreateNewFrame(&f,nullptr));check(f->Initialize(nullptr));check(f->SetSize(W,H));
    auto fmt=GUID_WICPixelFormat32bppBGRA;check(f->SetPixelFormat(&fmt));
    check(f->WritePixels(H,W*4,uint(v.size()),v.data()));check(f->Commit());check(e->Commit());
 }
};
