#include "fugu.hpp"
#include "raster.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <regex>
#include <set>
#include <iterator>

using namespace fugu;
using std::string;
string read(const string& name){
    std::ifstream f("public/"+name,std::ios::binary);
    assert(f.good());
    return string(std::istreambuf_iterator<char>(f),{});
}
void verify(const string& doc) {
    assert(doc.rfind("<svg ",0)==0);
    for(auto s:{"<script","<style"," style=","<foreignObject","javascript:","onclick="})
        assert(doc.find(s)==string::npos);
    std::set<string> ids;
    std::regex id(" id=\"([^\"]+)\""), events("([[:alnum:]]+)\\.click"),
        timed("values=\"([^\"]+)\"[^>]*keyTimes=\"([^\"]+)\"");
    const std::sregex_iterator end;
    for(std::sregex_iterator it(doc.begin(),doc.end(),id);it!=end;++it)
        assert(ids.insert((*it)[1].str()).second);
    for(std::sregex_iterator it(doc.begin(),doc.end(),events);it!=end;++it)
        assert(ids.count((*it)[1].str()));
    for(std::sregex_iterator it(doc.begin(),doc.end(),timed);it!=end;++it) {
        auto values=(*it)[1].str(), times=(*it)[2].str();
        assert(std::count(values.begin(),values.end(),';')==std::count(times.begin(),times.end(),';'));
        std::istringstream stream(times);
        string entry;double prev=-1;
        while(std::getline(stream,entry,';')){
            double t=std::stod(entry);
            assert(t>=0&&t<=1&&t>prev);prev=t;
        }
    }
}
int main(){
    for(auto m:{Mode::pet,Mode::swim,Mode::puff,Mode::sleep,Mode::still,Mode::balloon,Mode::dash,Mode::blink}) {
        string a=svg({m});
        verify(a);verify(svg({m,.45,true}));
        assert((a.find("<animate")==string::npos)==(m==Mode::still));
    }
    for(double bad:{0.,-1.,6.,std::numeric_limits<double>::quiet_NaN()}) {
        try{svg({Mode::pet,bad});assert(false);}catch(const std::invalid_argument&){}
    }
    verify(read("demo.svg"));verify(read("3d.svg"));
    auto message=balloon("あ<&>");
    verify(message);
    assert(message.find("あ&lt;&amp;&gt;")!=string::npos);
    assert(balloon()==svg({Mode::balloon}));
    try{balloon("1234567890123");assert(false);}catch(const std::invalid_argument&){}
    assert(read("v1/fugu.svg")==svg());
    assert(svg({Mode::dash})!=svg({Mode::swim}));
    assert(svg({Mode::blink})!=svg({Mode::pet}));
    assert(svg({Mode::blink}).find("1.16 1.49")==string::npos);
    assert(read("v1/fugu.glb").substr(0,4)=="glTF");
    using namespace fugu::volume;
    Model model=make_model();
    for(auto& mesh:model)assert(!mesh.empty());
    assert(pose(Clip::Blink,.56)[NearEye].s.y<.2);
    assert(pose(Clip::Puff,.86)[Body].s.y>1.35);
    Raster image(128);
    for(auto clip:clips) {
        for(int i=0;i<clip.length*30;++i) {
            auto frame=pose(clip.clip,i/30.f);
            for(auto& part:frame){
                Q q=part.r;
                assert(std::abs(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<.0001);
            }
            image.draw(model,frame,36);
            assert(std::count(image.pixels.begin(),image.pixels.end(),0u)<15000);
            for(int j=0;j<128;j++){
                assert(!image.pixels[j]&&!image.pixels[127*128+j]);
                assert(!image.pixels[128*j]&&!image.pixels[128*j+127]);
            }
        }
    }
    std::cout<<"OK: SVG, event references, timing, poses, quaternions and frame bounds\n";
}
