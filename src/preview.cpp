#include "raster.hpp"
#include <fstream>
#include <stdexcept>
#include <iostream>

// libwebp's stable, lossless C API. Each transparent frame replaces the
// previous one. The WebP animation container is a sequence of RIFF chunks.
extern "C" std::size_t WebPEncodeLosslessRGBA(const std::uint8_t*,int,int,int,std::uint8_t**);
extern "C" void WebPFree(void*);
namespace {
using namespace fugu::volume;
using std::string;
string le(unsigned n,int bytes=4){
    string out;
    for(int i=0;i<bytes;i++){out+=char(n&255);n>>=8;}
    return out;
}
string chunk(const string& tag,const string& data){
    return tag+le(data.size())+data+string(data.size()%2,'\0');
}
string frame(const Raster& image) {
    std::vector<std::uint8_t> rgba;
    rgba.reserve(image.w*image.w*4);
    for(auto rgb:image.pixels){
        for(int shift:{16,8,0})rgba.push_back(rgb>>shift);
        rgba.push_back(rgb?255:0);
    }
    std::uint8_t* raw=nullptr;
    auto len=WebPEncodeLosslessRGBA(rgba.data(),image.w,image.w,image.w*4,&raw);
    if(len<20)throw std::runtime_error("libwebp failed");
    string encoded(reinterpret_cast<char*>(raw),len);WebPFree(raw);
    return encoded;
}
void save(const string& name,string bytes) {
    std::ofstream out(name,std::ios::binary);
    out<<bytes;
    if(!out)throw std::runtime_error("write failed: "+name);
}
void animation(const Model& m,Animation clip,int side,int fps,const string& path) {
    Raster image(side);
    string dims=le(side-1,3)+le(side-1,3);
    string payload="WEBP"+chunk("VP8X",le(0x12)+dims)+chunk("ANIM",le(0,6));
    for(int i=0;i<clip.length*fps;++i) {
        image.draw(m,pose(clip.clip,float(i)/fps),36);
        const int ms=(i+1)*1000/fps-i*1000/fps;
        string encoded=frame(image);
        if(encoded.substr(12,4)!="VP8L")throw std::runtime_error("expected VP8L");
        payload+=chunk("ANMF",le(0,6)+dims+le(ms,3)+le(2,1)+encoded.substr(12));
    }
    save(path,"RIFF"+le(payload.size())+payload);
}
}
int main(){
    Model fish=make_model();
    animation(fish,clips[4],216,20,"public/v1/turn.webp");
    animation(fish,clips[0],216,20,"public/v1/3d.webp");
    animation(fish,clips[1],216,20,"public/v1/puff.webp");
    Raster image(288);
    for(int n=0;n<8;n++) {
        image.draw(fish,sample(0,0,0,.35f+n*tau/8),36);
        save("public/v1/view"+std::to_string(n)+".webp",frame(image));
    }
}
