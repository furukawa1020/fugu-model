#pragma once
#include "volume.hpp"

namespace fugu::volume {
// Orthographic software renderer shared by the turntable and the terminal.
// Test the pixel centre against both edges of a projected quad, then z-buffer it.
struct Raster {
    int w;
    std::vector<RGB> pixels;
    std::vector<float> depth;
    explicit Raster(int side):w(side),pixels(w*w),depth(w*w){}
    void quad(V a,V u,V v,RGB color) {
        float det=u.x*v.y-u.y*v.x;
        if(det>=-.00001f)return;
        int left=std::max(0,int(std::floor(a.x+std::min(u.x,0.f)+std::min(v.x,0.f))));
        int right=std::min(w-1,int(a.x+std::max(u.x,0.f)+std::max(v.x,0.f)));
        int top=std::max(0,int(std::floor(a.y+std::min(u.y,0.f)+std::min(v.y,0.f))));
        int bottom=std::min(w-1,int(a.y+std::max(u.y,0.f)+std::max(v.y,0.f)));
        for(int y=top;y<=bottom;y++)for(int x=left;x<=right;x++){
            float dx=x+.5f-a.x, dy=y+.5f-a.y;
            float i=(dx*v.y-dy*v.x)/det,j=(u.x*dy-u.y*dx)/det;
            if(i<-.00005f||i>1.00005f||j<-.00005f||j>1.00005f) continue;
            float z=a.z+u.z*i+v.z*j;
            int pos=y*w+x;
            if(z>depth[pos]){pixels[pos]=color;depth[pos]=z;}
        }
    }
    void draw(const Model& m,const Pose& pose,float span=34) {
        std::fill(pixels.begin(),pixels.end(),0);
        std::fill(depth.begin(),depth.end(),-1000);
        for(int n=0;n<Count;n++){
            auto project=[&](V p){
                if(n!=Body)p=pose[n].apply(p);
                p=pose[Body].apply(p);
                return V{w*(.5f+p.x/span),w*(.5f-p.y/span),p.z};
            };
            for(const auto& f:m[n]){
                V a=project(f.o);quad(a,project(f.o+f.u)-a,project(f.o+f.v)-a,f.color);
            }
        }
    }
};
} // namespace fugu::volume
