#include "api.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
namespace {
const fs::path root="public/api/v1";
void write(const fs::path& relative,const std::string& data) {
    const auto dest=root/relative;
    fs::create_directories(dest.parent_path());
    std::ofstream out(dest,std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out<<data;
    out.close();
}
}
int main(){
    using namespace fugu::api;
    using namespace fugu;
    const std::string base="https://furukawa1020.github.io/fugu-model/";
    write("index.json",index(base));
    write("3d.json",model(base));
    for(auto a:actions) {
        write(string(a.name)+".json",metadata(base,a));
        write(string(a.name)+".svg",svg({a.mode}));
        for(auto p:paces) {
            if(a.mode==Mode::still && p.value!=1)continue;
            for(auto d:directions)
                write(variant(a,p,d),svg({a.mode,p.value,std::string_view(d)=="right"}));
        }
    }
}
