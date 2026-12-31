#include "volume.hpp"
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <limits>

namespace {
using namespace fugu::volume;
using std::string;
using std::vector;
using std::to_string;
using List=vector<string>;

void word(string& dst,std::uint32_t n,int bytes=4) {
    for(int i=0;i<bytes;i++){ dst+=char(n&255);n>>=8; }
}
void scalar(string& dst,float n) {
    static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559);
    std::uint32_t u; std::memcpy(&u,&n,4); word(dst,u);
}
void vec(string& dst,V v){scalar(dst,v.x);scalar(dst,v.y);scalar(dst,v.z);}
void quat(string& dst,Q r){vec(dst,{r.x,r.y,r.z});scalar(dst,r.w);}
string arr(const List& l){
    string s="[";
    for(size_t i=0;i<l.size();++i){if(i)s+=",";s+=l[i];}
    return s+"]";
}
string xyz(V v){return arr({to_string(v.x),to_string(v.y),to_string(v.z)});}
string xyzw(Q v){return arr({to_string(v.x),to_string(v.y),to_string(v.z),to_string(v.w)});}
float linear(int byte) {
    float c=byte/255.f; return c<=.04045f?c/12.92f:std::pow((c+.055f)/1.055f,2.4f);
}

struct Gltf {
    List views,accessors,meshes,nodes,animations;
    string binary;
    // Single buffer, all views aligned to four bytes. Emit min/max for time and positions.
    string data(const string& raw,int count,string type,int component=5126,string fields={},int target=0){
        int idx=views.size();
        views.push_back("{\"buffer\":0,\"byteOffset\":"+to_string(binary.size())+
          ",\"byteLength\":"+to_string(raw.size())+(target?",\"target\":"+to_string(target):"")+"}");
        binary+=raw;
        while(binary.size()%4)binary+='\0';
        accessors.push_back("{\"bufferView\":"+to_string(idx)+",\"componentType\":"+to_string(component)+
            ",\"count\":"+to_string(count)+",\"type\":\""+type+"\""+fields+"}");
        return to_string(idx);
    }
    void add_mesh(const Mesh& mesh) {
        V lo{100,100,100},hi{-100,-100,-100};
        string positions,colors,indices;
        int n=0;
        for(auto& face:mesh) {
            for(auto v:{face.o,face.o+face.u,face.o+face.u+face.v,face.o+face.v}) {
                vec(positions,v);
                lo={std::min(lo.x,v.x),std::min(lo.y,v.y),std::min(lo.z,v.z)};
                hi={std::max(hi.x,v.x),std::max(hi.y,v.y),std::max(hi.z,v.z)};
                for(int bit:{16,8,0})colors+=char(std::lround(linear((face.color>>bit)&255)*255));
                colors+=char(255);
            }
            for(int offset:{0,1,2,0,2,3}) word(indices,n+offset,2);
            n+=4;
        }
        if(n>65535)throw std::runtime_error("mesh exceeds 16-bit index range");
        string p=data(positions,n,"VEC3",5126,",\"min\":"+xyz(lo)+",\"max\":"+xyz(hi),34962);
        string c=data(colors,n,"VEC4",5121,",\"normalized\":true",34962);
        string i=data(indices,n/4*6,"SCALAR",5123,"",34963);
        meshes.push_back("{\"primitives\":[{\"attributes\":{\"POSITION\":"+p+
            ",\"COLOR_0\":"+c+"},\"material\":0,\"indices\":"+i+"}]}");
    }
    void animate(Animation clip) {
        List samplers,channels;
        const int fps=24, size=int(clip.length*fps)+1;
        string times;
        vector<Pose> poses;
        for(int i=0;i<size;++i){
            scalar(times,float(i)/fps);
            poses.push_back(pose(clip.clip,i==size-1?0:float(i)/fps));
        }
        string input=data(times,size,"SCALAR",5126,",\"min\":[0],\"max\":["+to_string(clip.length)+"]");
        for(int part=0;part<Count;part++)for(string key:{"translation","scale","rotation"}) {
            if(part!=Body && !(key=="scale"&&(part==NearEye||part==FarEye)) &&
               !(key=="rotation"&&(part==Tail||part==NearFin||part==FarFin)))continue;
            string samples;
            Q last;
            for(auto& frame:poses) {
                auto& t=frame[part];
                if(key=="translation")vec(samples,t.p);
                if(key=="scale")vec(samples,t.s);
                if(key=="rotation") {
                    Q r=t.r;
                    if(last.x*r.x+last.y*r.y+last.z*r.z+last.w*r.w<0)r={-r.x,-r.y,-r.z,-r.w};
                    quat(samples,r);last=r;
                }
            }
            auto output=data(samples,size,key=="rotation"?"VEC4":"VEC3");
            channels.push_back("{\"sampler\":"+to_string(samplers.size())+",\"target\":{\"node\":"+
                to_string(part+1)+",\"path\":\""+key+"\"}}");
            samplers.push_back("{\"input\":"+input+",\"output\":"+output+"}");
        }
        animations.push_back("{\"name\":\""+string(clip.name)+"\",\"channels\":"+arr(channels)+
            ",\"samplers\":"+arr(samplers)+"}");
    }
    void write(const Model& fish,const string& path) {
        nodes.emplace_back(R"({"name":"FUGU","scale":[0.04,0.04,0.04],"children":[1]})");
        Pose base=pose(Clip::Swim,0);
        for(int p=0;p<Count;p++) {
            add_mesh(fish[p]);
            auto& t=base[p];
            nodes.push_back("{\"name\":\""+string(names[p])+"\",\"translation\":"+xyz(t.p)+
              ",\"rotation\":"+xyzw(t.r)+",\"mesh\":"+to_string(p)+(p==Body?",\"children\":[2,3,4,5,6,7]":"")+"}");
        }
        for(auto clip:clips)animate(clip);
        string json=R"({"asset":{"version":"2.0","generator":"fugu-model"},"scene":0,"scenes":[{"nodes":[0]}],)"
            R"("extensionsUsed":["KHR_materials_unlit"],"materials":[{"extensions":{"KHR_materials_unlit":{}},"pbrMetallicRoughness":{"metallicFactor":0}}],)"
            "\"nodes\":"+arr(nodes)+",\"meshes\":"+arr(meshes)+",\"animations\":"+arr(animations)+
            ",\"bufferViews\":"+arr(views)+",\"accessors\":"+arr(accessors)+
            ",\"buffers\":[{\"byteLength\":"+to_string(binary.size())+"}]}";
        while(json.size()%4)json+=' ';
        string file="glTF";word(file,2);word(file,28+json.size()+binary.size());
        word(file,json.size());file+="JSON"+json;
        word(file,binary.size());file+=string("BIN\0",4)+binary;
        std::ofstream out(path,std::ios::binary);out<<file;
        if(!out)throw std::runtime_error("GLB write failed");
    }
};
}
int main(){Gltf{}.write(make_model(),"public/v1/fugu.glb");}
