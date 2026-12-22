#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wrl/client.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <d3dcompiler.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <shlobj.h>
#include <algorithm>
#include <string>
#include <vector>
#include <array>
#include <utility>
#include <memory>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <functional>
#include <stdexcept>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <format>
#include <chrono>
#include <unordered_map>
#include <numbers>
#include <optional>
#include <cassert>
#include <thread>
#include <mutex>
#include <atomic>
#include <deque>
#include <condition_variable>
#include <span>
using Microsoft::WRL::ComPtr;
namespace fs=std::filesystem;
using std::vector;
using std::array;
using std::string;
using std::wstring;
using std::min;
using std::max;
using std::clamp;
using std::abs;
using std::sqrt;
using uint=uint32_t;

constexpr float pi=std::numbers::pi_v<float>,tau=pi*2;
inline float sat(float x){return clamp(x,0.f,1.f);}
inline float frac(float x){return x-floorf(x);}
inline float smooth(float x){x=sat(x);return x*x*(3-2*x);}
inline float ease(float a,float b,float t){return smooth((t-a)/(b-a));}
inline float ramp(float a,float b,float t){return sat((t-a)/(b-a));}
inline float sq(float x){return x*x;}
inline float bell(float x){return expf(-x*x);}
inline float rad(float x){return x*pi/180;}
template<typename T> inline T mix(T a,T b,float t){return a+(b-a)*t;}
template<typename T> inline T cat(T a,T b,T c,T d,float x){
  return b+((c-a)+((a*2-b*5+c*4-d)+(b*3-a-c*3+d)*x)*x)*(.5f*x);
}
struct V {
  float x=0,y=0,z=0;
  constexpr V()=default;
  constexpr V(float x_,float y_,float z_):x(x_),y(y_),z(z_){}
  V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
  V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
  V operator-()const{return {-x,-y,-z};}
  V operator*(float a)const{return {x*a,y*a,z*a};}
  V operator/(float a)const{return *this*(1/a);}
  V operator*(V a)const{return {x*a.x,y*a.y,z*a.z};}
  V& operator+=(V a){return *this=*this+a;}
  V& operator-=(V a){return *this=*this-a;}
  V& operator*=(float a){return *this=*this*a;}
};
inline V operator*(float s,V a){return a*s;}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len2(V v){return dot(v,v);}
inline float len(V v){return sqrtf(len2(v));}
inline V unit(V v){return v*(1/sqrtf(max(len2(v),1.e-20f)));}
inline V side(V dir){return unit(cross(abs(dir.y)<.92f? V{0,1,0}:V{1,0,0},dir));}
inline V rotate(V p,V a,float r){return p*cosf(r)+cross(a,p)*sinf(r)+a*dot(p,a)*(1-cosf(r));}
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
struct F {
 float x=0,y=0,z=0,w=0;
 constexpr F()=default;
 constexpr F(float x1,float y1,float z1,float w1=0):x(x1),y(y1),z(z1),w(w1){}
 constexpr F(V a,float b=0):x(a.x),y(a.y),z(a.z),w(b){}
 V v()const{return {x,y,z};}
};
struct Rng{
 uint n=771;
 explicit Rng(uint a=771):n(a){}
 uint next(){n^=n<<13;n^=n>>17;n^=n<<5;return n;}
 float f(){return (next()>>8)*(1.f/16777216.f);}
 float s(){return f()*2-1;}
 float r(float a,float b){return mix(a,b,f());}
 V sv(){return {s(),s(),s()};}
 V dir(){V a;do{a=sv();}while(len2(a)>1||len2(a)<1.e-4f); return unit(a);}
 int i(int count){return next()%count;}
};
inline uint hashU(uint x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
inline float hashGrid(int x,int y){return (hashU(x*26699u+y*97777u)>>8)*(1.f/16777216.f);}
inline float noise(float x,float y){
 int i=int(floorf(x)),j=int(floorf(y));float u=smooth(x-i),v=smooth(y-j);
 return mix(mix(hashGrid(i,j),hashGrid(i+1,j),u),mix(hashGrid(i,j+1),hashGrid(i+1,j+1),u),v);
}
struct Basis{
 V i=X,j=Y,k=Z,p={};
 V mul(V a)const{return i*a.x+j*a.y+k*a.z;}
 V pos(V a)const{return p+mul(a);}
 V inv(V a)const{return {dot(i,a),dot(j,a),dot(k,a)};}
 static Basis from(V center,float yaw=0,float pitch=0,float roll=0,float scale=1){
    V x={cosf(yaw)*cosf(pitch),sinf(pitch),sinf(yaw)*cosf(pitch)},z={-sinf(yaw),0,cosf(yaw)},y=cross(z,x);
    return {x*scale,(y*cosf(roll)+z*sinf(roll))*scale,(z*cosf(roll)-y*sinf(roll))*scale,center};
 }
};
inline Basis compose(Basis a,Basis b){return {a.mul(b.i),a.mul(b.j),a.mul(b.k),a.pos(b.p)};}
struct Camera{
 V eye{0,0,-10},at{};float fov=46,roll=0;
 V front()const{return unit(at-eye);}
 V right()const{return rotate(unit(cross(Y,front())),front(),roll);}
 V up()const{return cross(front(),right());}
 float focal()const{return 1/tanf(rad(fov)*.5f);}
};
inline Camera mix(Camera a,Camera b,float t){
 return {mix(a.eye,b.eye,t),mix(a.at,b.at,t),mix(a.fov,b.fov,t),mix(a.roll,b.roll,t)};
}
double seconds(){
 using S=std::chrono::steady_clock;static auto start=S::now();
 return std::chrono::duration<double>(S::now()-start).count();
}
inline void check(HRESULT hr,const char* what="DirectX"){
 if(FAILED(hr))throw std::runtime_error(std::format("{} (0x{:08X})",what,(uint)hr));
}
inline string utf8(const wstring& s){
 int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,nullptr,0,nullptr,nullptr);
 string r(n,'\0');WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,r.data(),n,nullptr,nullptr);r.pop_back();return r;
}
inline wstring wide(const string& s){
 int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
 wstring r(n,L'\0');MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,r.data(),n);r.pop_back();return r;
}
struct Bytes{const void* data;size_t size;};
Bytes resource(int id){
 auto key=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
 if(!key)throw std::runtime_error("Resource missing "+std::to_string(id));
 return {LockResource(LoadResource(nullptr,key)),SizeofResource(nullptr,key)};
}
inline vector<uint8_t> readFile(fs::path p){
 std::ifstream f(p,std::ios::ate|std::ios::binary);if(!f)throw std::runtime_error("Missing "+p.string());
 vector<uint8_t> b((size_t)f.tellg());f.seekg(0);f.read((char*)b.data(),b.size());return b;
}
