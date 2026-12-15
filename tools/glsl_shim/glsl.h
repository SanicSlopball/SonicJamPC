/* Minimal GLSL-on-CPU shim: lets runner/shaders/vdp2.comp be translated to C++ and run per pixel
 * against a saved state, to check its LOGIC against the software compositor. It does NOT check
 * GLSL's stricter typing rules; only a real glslc run does that. */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
typedef unsigned uint;
template<class T> struct V2 { T x,y; V2():x(0),y(0){} V2(T a):x(a),y(a){} V2(T a,T b):x(a),y(b){}
  template<class U> explicit V2(const V2<U>&o):x((T)o.x),y((T)o.y){} };
template<class T> struct V3 { union{struct{T x,y,z;};struct{T r,g,b;};}; V3():x(0),y(0),z(0){} V3(T a):x(a),y(a),z(a){} V3(T a,T b,T c):x(a),y(b),z(c){}
  template<class U> explicit V3(const V3<U>&o):x((T)o.x),y((T)o.y),z((T)o.z){} };
template<class T> struct V4 { T x,y,z,w; V4():x(0),y(0),z(0),w(0){} V4(V3<T> v,T a):x(v.x),y(v.y),z(v.z),w(a){} };
typedef V2<float> vec2; typedef V3<float> vec3; typedef V4<float> vec4;
typedef V3<uint> uvec3; typedef V2<int> ivec2; typedef V3<int> ivec3; typedef V2<uint> uvec2;
#define OPV2(op) template<class T> V2<T> operator op(V2<T> a,V2<T> b){return V2<T>(a.x op b.x,a.y op b.y);} \
 template<class T,class S> V2<T> operator op(V2<T> a,S b){return V2<T>(a.x op (T)b,a.y op (T)b);} \
 template<class T,class S> V2<T> operator op(S a,V2<T> b){return V2<T>((T)a op b.x,(T)a op b.y);}
OPV2(+) OPV2(-) OPV2(*) OPV2(/) OPV2(%)
#define OPV3(op) template<class T> V3<T> operator op(V3<T> a,V3<T> b){return V3<T>(a.x op b.x,a.y op b.y,a.z op b.z);} \
 template<class T> V3<T> operator op(V3<T> a,double b){return V3<T>(a.x op (T)b,a.y op (T)b,a.z op (T)b);} \
 template<class T> V3<T> operator op(double a,V3<T> b){return V3<T>((T)a op b.x,(T)a op b.y,(T)a op b.z);}
OPV3(+) OPV3(-) OPV3(*) OPV3(/)
template<class T> V3<T> operator-(V3<T> a){return V3<T>(-a.x,-a.y,-a.z);}
template<class T> V3<T>& operator+=(V3<T>&a,V3<T> b){a=a+b;return a;}
template<class T> V2<T>& operator-=(V2<T>&a,V2<T> b){a=a-b;return a;}
template<class T> V2<T>& operator+=(V2<T>&a,V2<T> b){a=a+b;return a;}
template<class T> V2<T>& operator>>=(V2<T>&a,int b){a.x>>=b;a.y>>=b;return a;}
inline float fl(float a){return std::floor(a);}
template<class T> inline T min(T a,T b){return a<b?a:b;}
template<class T> inline T max(T a,T b){return a>b?a:b;}
template<class T> inline T clamp(T v,T lo,T hi){return v<lo?lo:(v>hi?hi:v);}
template<class T> inline V3<T> clamp(V3<T> v,V3<T> lo,V3<T> hi){return V3<T>(clamp(v.x,lo.x,hi.x),clamp(v.y,lo.y,hi.y),clamp(v.z,lo.z,hi.z));}
inline vec3 min(vec3 a,vec3 b){return vec3(min(a.x,b.x),min(a.y,b.y),min(a.z,b.z));}
inline vec3 clamp(vec3 v,vec3 lo,vec3 hi){return vec3(clamp(v.x,lo.x,hi.x),clamp(v.y,lo.y,hi.y),clamp(v.z,lo.z,hi.z));}
inline vec2 clamp(vec2 v,vec2 lo,vec2 hi){return vec2(clamp(v.x,lo.x,hi.x),clamp(v.y,lo.y,hi.y));}
inline float clamp(float v,double lo,double hi){return v<(float)lo?(float)lo:(v>(float)hi?(float)hi:v);}
inline float floor(float a){return std::floor(a);}
inline vec3 floor(vec3 a){return vec3(std::floor(a.x),std::floor(a.y),std::floor(a.z));}
inline vec2 floor(vec2 a){return vec2(std::floor(a.x),std::floor(a.y));}
inline vec2 abs(vec2 a){return vec2(std::fabs(a.x),std::fabs(a.y));}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline vec2 mix(vec2 a,vec2 b,float t){return a+(b-a)*t;}
inline vec3 mix(vec3 a,vec3 b,float t){return a+(b-a)*(double)t;}
inline V2<bool> lessThan(vec2 a,vec2 b){V2<bool> r;r.x=a.x<b.x;r.y=a.y<b.y;return r;}
inline bool all(V2<bool> a){return a.x&&a.y;}
inline float uintBitsToFloat(uint u){float f;memcpy(&f,&u,4);return f;}
struct uvec3g { uint x,y,z; uvec2 xy; };
struct Image { uint32_t *px; int w; };
inline void imageStore(Image&i,ivec2 p,vec4 c){
  auto q=[](float v){int a=(int)std::floor(v*255.0f+0.5f);return (uint32_t)(a<0?0:a>255?255:a);};
  i.px[p.y*i.w+p.x]=0xff000000u|(q(c.x)<<16)|(q(c.y)<<8)|q(c.z);}

inline float dot(vec2 a,vec2 b){return a.x*b.x+a.y*b.y;}
inline V2<bool> equal(vec2 a,vec2 b){V2<bool> r;r.x=a.x==b.x;r.y=a.y==b.y;return r;}
inline float fract(float a){return a-std::floor(a);}
inline vec2 fract(vec2 a){return vec2(fract(a.x),fract(a.y));}
inline float abs(float a){return std::fabs(a);}
inline float max(float a,double b){return a>(float)b?a:(float)b;}
inline float min(float a,double b){return a<(float)b?a:(float)b;}
inline float sqrt(float a){return std::sqrt(a);}
inline vec2 uintBitsToFloat(uvec2 u){return vec2(uintBitsToFloat(u.x),uintBitsToFloat(u.y));}
