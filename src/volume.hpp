#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

// Right-handed model coordinates: +Y up, the fish faces -X, left flank toward +Z.
namespace fugu::volume {
using RGB = std::uint32_t;
constexpr RGB lime=0xb7ff35, belly=0xfffcff, ink=0x0b0813, violet=0xa66aff,
              plum=0x703ac4, lilac=0xd7aeff, glint=0xffffff;
constexpr float tau=6.28318530718f;
struct V {
    float x=0, y=0, z=0;
    V operator+(V b) const {return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const {return {x-b.x,y-b.y,z-b.z};}
    V operator*(float s) const {return {x*s,y*s,z*s};}
    V mul(V b) const {return {x*b.x,y*b.y,z*b.z};}
};
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V axis(int i,float s=1) {return i==0?V{s,0,0}:i==1?V{0,s,0}:V{0,0,s};}
struct Q {
    float x=0,y=0,z=0,w=1;
    V apply(V p) const {
        V u{x,y,z}, t=cross(u,p)*2;
        return p+t*w+cross(u,t);
    }
    Q operator*(Q q) const {
        V a{x,y,z}, b{q.x,q.y,q.z}, v=cross(a,b)+a*q.w+b*w;
        return {v.x,v.y,v.z,w*q.w-x*q.x-y*q.y-z*q.z};
    }
};
inline Q rot(int i,float a){
    V v=axis(i,std::sin(.5f*a));return {v.x,v.y,v.z,std::cos(.5f*a)};
}
struct Transform {
    V p; Q r; V s{1,1,1};
    V apply(V v) const {return p+r.apply(s.mul(v));}
};
struct Face {V o,u,v; RGB color;};
using Mesh=std::vector<Face>;
enum Part {Body,Tail,NearFin,FarFin,NearEye,FarEye,Smile,Count};
using Model=std::array<Mesh,Count>;
using Pose=std::array<Transform,Count>;
constexpr const char* names[]={"Puffer","Tail","Fin.L","Fin.R","Eye.L","Eye.R","Smile"};
inline RGB shade(RGB rgb, float f) {
    RGB out=0;
    for(int bit:{16,8,0})out|=std::min(255,int(((rgb>>bit)&255)*f+.5f))<<bit;
    return out;
}
inline void box(Mesh& mesh,V c,V size,RGB color) {
    V h=size*.5f;
    V dx{size.x,0,0},dy{0,size.y,0},dz{0,0,size.z};
    V a=c-h;
    mesh.push_back({a+dx,dy,dz,shade(color,.78f)});
    mesh.push_back({a,dz,dy,shade(color,.96f)});
    mesh.push_back({a+dy,dz,dx,shade(color,1.12f)});
    mesh.push_back({a,dx,dz,shade(color,.83f)});
    mesh.push_back({a+dz,dx,dy,color});
    mesh.push_back({a,dy,dx,color});
}
inline RGB cell(int x,int y,int z) {
    float a=(x+.5f)/10.4f,b=(y+.5f)/8.1f,c=(z+.5f)/7.8f;
    if(a*a+b*b+c*c>1) return 0;
    int k=z<0?-z-1:z;
    if(y<=-3 || (y==-2 && (x<-6 || x>5))) return y<-6?0xeee9ff:belly;
    if((x==0 && y==5) || (x>=1&&x<=2&&y==4) || (x==4&&y==2) ||
       (x==1&&y==1) || (x==6&&y==4) || (x==-2&&y==2) ||
       (k==1&&y==7&&x==-2) || (k==3&&y==6&&x==3)) return ink;
    if(x<=-5 && ((y==5 && x==-6)||(y==6 && x==-4))) return glint;
    if(x>6) return 0x93d62a;
    return lime;
}
// Merge equal-colour surface runs. No internal faces in the body mesh.
inline Model make_model() {
    Model m;
    auto& shell=m[Body];
    for(int i=0;i<3;++i) for(int sign:{-1,1}) {
        int u=(i+1)%3,v=(i+2)%3;
        auto exposed=[&](int a,int b,int c){
            int p[3]={}; p[i]=a;p[u]=b;p[v]=c;
            RGB col=cell(p[0],p[1],p[2]);
            p[i]+=sign;
            return cell(p[0],p[1],p[2])?0u:col;
        };
        for(int a=-11;a<11;a++)for(int c=-11;c<11;c++)for(int b=-11;b<11;) {
            RGB col=exposed(a,b,c);if(!col){++b;continue;}
            int end=b+1;while(end<11&&exposed(a,end,c)==col)++end;
            V start=axis(i,a+(sign>0))+axis(u,b)+axis(v,c);
            V U=axis(u,end-b),W=axis(v);
            if(sign<0)std::swap(U,W);
            float light=i==0?(sign==1?.875f:.98f):i==1?(sign==1?1.08f:.89f):1.f;
            shell.push_back({start,U,W,shade(col,light)});
            b=end;
        }
    }
    // Short stepped spines; the fins have their own local attachment points.
    for(int s:{-1,1}) {
        box(shell,{-4.9f,7.3f*s,0},{1.55f,2.6f,1.45f},lime);
        box(shell,{6.3f,6.2f*s,0},{1.4f,3.2f,1.55f},lime);
        box(shell,{9.2f,3.5f*s,0},{2.6f,1.25f,1.3f},lime);
        box(shell,{.7f,7.7f*s,0},{5,2,1.7f},violet);
        box(shell,{2.2f,8.9f*s,0},{4,1.1f,1.4f},violet);
        box(shell,{3.1f,9.75f*s,0},{3,1,1.1f},violet);
        box(shell,{-6.2f,-1.0f,6.5f*s},{2.7f,.57f,1.0f},violet);
        auto& eye=m[s>0?NearEye:FarEye];
        box(eye,{0,0,0},{3.75f,3.43f,1.55f},ink);
        box(eye,{0,0,0},{2.67f,4.19f,1.38f},ink);
        box(eye,{-.6f,.79f,.83f*s},{1.18f,1.18f,.16f},glint);
        auto& fin=m[s>0?NearFin:FarFin];
        box(fin,{2,0,0},{4,1.5f,1.1f},violet);
        box(fin,{2,.89f,0},{2.9f,.63f,1},violet);
        box(fin,{2,-.92f,0},{2.9f,.83f,1},plum);
        box(fin,{1.7f,.42f,.6f*s},{2,.44f,.2f},lilac);
        box(m[Tail],{3.15f,1.25f*s,0},{3.6f,1.32f,1.33f},violet);
        box(m[Tail],{4.32f,2.24f*s,0},{2.5f,1.1f,1.15f},violet);
        box(m[Tail],{5.28f,3.19f*s,0},{1.9f,1.1f,1.12f},violet);
        box(m[Tail],{4.8f,1.4f*s,0},{1.3f,2,1.2f},violet);
        box(m[Smile],{.03f,.47f,1.68f*s},{.7f,.78f,.62f},ink);
    }
    box(m[Tail],{2,0,0},{5.8f,2.32f,1.48f},violet);
    box(m[Tail],{2.74f,0,0},{3.6f,.84f,1.51f},plum);
    box(m[Smile],{0,0,0},{.52f,.54f,3},ink);
    return m;
}
inline float ease(float x){
    x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);
}
inline float puff(float t) {
    if(t<0||t>2.5f)return 0;
    return -.2f*ease(t/.16f)+1.36f*ease((t-.16f)/.36f)-.16f*ease((t-.52f)/.24f)
        -1.12f*ease((t-1.42f)/.65f)+.12f*ease((t-2.07f)/.43f);
}
inline float blink(float t) {
    return ease(t/.082f)*(1-ease((t-.145f)/.092f));
}
inline Pose sample(float t,float swell,float shut,float yaw,float sleepy=0) {
    Pose out{};
    float beat=std::sin(tau*t*1.5f), drift=std::sin(tau*t*.5f);
    out[Body].s={1+.125f*swell,1+.39f*swell+.021f*drift,1+.37f*swell};
    out[Body].r=rot(0,.13f)*rot(1,yaw)*rot(2,.055f*drift-.12f*sleepy);
    out[Body].p={-1.2f*std::cos(yaw),.78f*drift,0};
    out[Tail].p={9,0,0};
    out[Tail].r=rot(1,.68f*beat*(1-.75f*sleepy))*rot(2,.14f*drift);
    out[Smile].p={-10.19f,-.72f,0};
    for(int s:{1,-1}){
        auto& eye=out[s==1?NearEye:FarEye];
        eye.p={-7.33f,1.51f,5.30f*s};eye.r=rot(1,-.79f*s);
        eye.s={1,std::max(.13f,1-.87f*shut),1};
        auto& fin=out[s==1?NearFin:FarFin];
        fin.p={.15f,-.48f,7.94f*s};
        fin.r=rot(1,s*(-.4f+.34f*beat))*rot(2,.39f*std::sin(tau*t)-.1f);
    }
    return out;
}
enum class Clip { Swim, Puff, Blink, Sleep, Turn };
struct Animation {const char* name; Clip clip; float length;};
constexpr Animation clips[]={{"Swim",Clip::Swim,8},{"Puff",Clip::Puff,4},
    {"Blink",Clip::Blink,2},{"Sleep",Clip::Sleep,4},{"Turn",Clip::Turn,8}};
inline Pose pose(Clip clip,float t) {
    float eyes=0, bloat=0, yaw=.25f+.105f*std::sin(tau*t*.5f), nap=0;
    if(clip==Clip::Swim||clip==Clip::Turn) {
        eyes=blink(t-.86f)+blink(t-5.4f)+blink(t-5.82f);
        bloat=puff(t-2.12f);
        eyes+=blink(t-2.16f);
    }
    if(clip==Clip::Puff){bloat=puff(t-.34f);eyes=blink(t-.36f);}
    if(clip==Clip::Blink)eyes=blink(t-.46f)+blink(t-.91f);
    if(clip==Clip::Sleep){eyes=nap=1;t*=.5f;}
    if(clip==Clip::Turn)yaw=.35f+tau*(t/8-.072f*std::sin(tau*t/4));
    return sample(t,bloat,eyes,yaw,nap);
}
} // namespace fugu::volume
