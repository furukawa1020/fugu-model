#pragma once
#include "fugu.hpp"
#include <array>
#include <string>
#include <string_view>

namespace fugu::api {
using std::string;
struct Action { const char* name; Mode mode; };
struct Pace { const char* name; double value; };
inline constexpr Action actions[] = {
    {"pet",Mode::pet}, {"swim",Mode::swim}, {"puff",Mode::puff}, {"blink",Mode::blink},
    {"dash",Mode::dash}, {"sleep",Mode::sleep}, {"balloon",Mode::balloon}, {"still",Mode::still}
};
inline constexpr Pace paces[] = {{"slow",.5},{"normal",1},{"fast",2}};
inline constexpr const char* directions[] = {"left","right"};

inline Mode action(std::string_view name) {
    for(auto a:actions) if(name==a.name) return a.mode;
    throw std::invalid_argument("unknown mode");
}

inline string quote(const string& text) {
    const char* digits="0123456789abcdef";
    string s="\"";
    for(unsigned char ch:text) {
        if(ch<32) {
            s+="\\u00";s+=digits[ch>>4];s+=digits[ch&15];
        } else {
            if(ch=='"' || ch=='\\')s+='\\';
            s+=static_cast<char>(ch);
        }
    }
    return s+"\"";
}
inline string variant(Action a,Pace p,const string& direction){
    return string(a.name)+"/"+p.name+"/"+direction+".svg";
}

// 'base' is the project root, with a trailing slash. All emitted URLs are
// independent of the path of the caller's page or its working directory.
inline string metadata(const string& base,Action a){
    const string api=base+"api/v1/";
    string out="{\"version\":1,\"mode\":"+quote(a.name)+",\"url\":"+quote(api+a.name+".svg")+
               ",\"contentType\":\"image/svg+xml\",\"animated\":"+
               (a.mode==Mode::still?"false":"true")+",\"variants\":{";
    bool first=true;
    for(auto p:paces) {
        if(a.mode==Mode::still && p.value!=1)continue;
        if(!first)out+=",";
        first=false;
        out+="\n  "+quote(p.name)+":{\"speed\":"+std::to_string(p.value);
        for(auto d:directions)out+=","+quote(d)+":"+quote(api+variant(a,p,d));
        out+="}";
    }
    return out+"\n}}\n";
}
inline string index(const string& base) {
    const string api=base+"api/v1/";
    string out="{\n  \"version\":1,\n  \"base\":"+quote(api)+
        ",\n  \"model\":"+quote(api+"3d.json")+",\n  \"openapi\":"+quote(api+"openapi.json")+
        ",\n  \"actions\":{";
    bool first=true;
    for(auto a:actions){
        if(!first)out+=",";
        first=false;
        out+="\n    "+quote(a.name)+":{\"url\":"+quote(api+a.name+".svg")+
             ",\"metadata\":"+quote(api+a.name+".json")+"}";
    }
    return out+"\n  }\n}\n";
}
inline string model(const string& base) {
    const string assets=base+"v1/";
    return "{\n  \"version\":1,\n  \"url\":"+quote(assets+"fugu.glb")+
      ",\n  \"contentType\":\"model/gltf-binary\",\n  \"clips\":[\"Swim\",\"Puff\",\"Blink\",\"Sleep\",\"Turn\"],"
      "\n  \"previews\":{\"swim\":"+quote(assets+"3d.webp")+",\"puff\":"+quote(assets+"puff.webp")+
      ",\"turn\":"+quote(assets+"turn.webp")+"}\n}\n";
}
} // namespace fugu::api
