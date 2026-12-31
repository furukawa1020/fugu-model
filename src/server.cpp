#include "api.hpp"
#include <httplib.h>
#include <charconv>
#include <iostream>
#include <map>

namespace {
using namespace fugu;
using namespace fugu::api;
using httplib::Request;
using httplib::Response;
using Params=std::map<string,string>;
constexpr auto image="image/svg+xml";
constexpr auto json="application/json; charset=utf-8";

void error(Response& res,int status,const string& message) {
    res.status=status;
    res.set_content("{\"error\":"+quote(message)+"}\n",json);
}

// Work from the original query so even identical repeated keys are rejected.
Params parameters(const string& target) {
    Params out;
    auto q=target.find('?');
    if(q==string::npos||q+1==target.size())return out;
    if(target.size()>2048)throw std::invalid_argument("request URI too long");
    auto decode=[](const string& raw){
        for(size_t i=0;i<raw.size();++i)if(raw[i]=='%'){
            if(i+2>=raw.size()||!std::isxdigit((unsigned char)raw[i+1])||
               !std::isxdigit((unsigned char)raw[i+2]))
                throw std::invalid_argument("invalid percent encoding");
            i+=2;
        }
        return httplib::decode_query_component(raw);
    };
    for(size_t i=q+1;i<target.size();) {
        auto end=target.find('&',i);
        auto field=target.substr(i,end-i);
        auto eq=field.find('=');
        if(eq==string::npos)throw std::invalid_argument("expected key=value");
        auto key=decode(field.substr(0,eq));
        if(key!="mode"&&key!="speed"&&key!="direction"&&key!="text")
            throw std::invalid_argument("unknown query parameter");
        if(!out.emplace(key,decode(field.substr(eq+1))).second)
            throw std::invalid_argument("duplicate query parameter");
        if(end==string::npos)break;
        i=end+1;
    }
    return out;
}

void render(const Request& req,Response& res) {
    try {
        auto args=parameters(req.target);
        auto get=[&](const string& key,string fallback){
            auto it=args.find(key);
            return it==args.end()?fallback:it->second;
        };
        const string name=get("mode",args.count("text")?"balloon":"pet");
        const Mode mode=action(name);
        const auto direction=get("direction","left");
        if(direction!="left"&&direction!="right")
            throw std::invalid_argument("direction must be left or right");
        const auto rate=get("speed","1");
        double speed=0;
        auto parsed=std::from_chars(rate.data(),rate.data()+rate.size(),speed);
        if(parsed.ec!=std::errc{}||parsed.ptr!=rate.data()+rate.size()||
           !std::isfinite(speed)||speed<.1||speed>5)
            throw std::invalid_argument("speed must be between 0.1 and 5");
        const auto caption=get("text","");
        if(args.count("text")&&mode!=Mode::balloon)
            throw std::invalid_argument("text requires mode=balloon");
        if(!httplib::ws::impl::is_valid_utf8(caption)||
           caption.find("\xef\xbf\xbe")!=string::npos||caption.find("\xef\xbf\xbf")!=string::npos)
            throw std::invalid_argument("expected valid UTF-8 XML text");
        const bool mirror=direction=="right";
        auto art=mode==Mode::balloon ? balloon(caption,speed,mirror) : svg({mode,speed,mirror});
        res.set_header("Cache-Control","no-store");
        if(req.path=="/api/v1/render.svg")res.set_content(art,image);
        else res.set_content("{\"mode\":"+quote(name)+",\"direction\":"+quote(direction)+
            ",\"speed\":"+std::to_string(speed)+",\"contentType\":\"image/svg+xml\",\"svg\":"+quote(art)+"}\n",json);
    } catch(const std::invalid_argument& e) { error(res,400,e.what()); }
}
} // namespace

int main(int argc,char** argv) {
    const string port_string=argc>1?argv[1]:"8787";
    unsigned port=0;
    auto result=std::from_chars(port_string.data(),port_string.data()+port_string.size(),port);
    if(argc>2||result.ec!=std::errc{}||result.ptr!=port_string.data()+port_string.size()||
       port<1||port>65535) {
        std::cerr<<"usage: server [port 1..65535]\n";return 2;
    }
    const string base="http://127.0.0.1:"+std::to_string(port)+"/";
    httplib::Server http;
    http.new_task_queue=[](){return new httplib::ThreadPool(2,4,64);};
    http.set_default_headers({{"Access-Control-Allow-Origin","*"},
        {"X-Content-Type-Options","nosniff"},{"Content-Security-Policy","default-src 'none'"}});
    http.set_payload_max_length(4096);
    http.set_read_timeout(5);
    http.set_write_timeout(5);
    http.set_error_handler([](const Request&,Response& res){
        if(res.body.empty()) error(res,res.status,res.status==404?"not found":"request rejected");
    });
    http.Options("/api/v1/.*",[](const Request&,Response& res){
        res.status=204;
        res.set_header("Access-Control-Allow-Methods","GET, HEAD, OPTIONS");
    });
    http.Get("/api/v1/render\\.(svg|json)",render);
    http.Get("/api/v1/index\\.json",[&](const Request&,Response& res){res.set_content(index(base),json);});
    http.Get("/api/v1/3d\\.json",[&](const Request&,Response& res){res.set_content(model(base),json);});
    http.Get("/api/v1/openapi\\.json",[](const Request&,Response& res){
        res.set_file_content("public/api/v1/openapi.json",json);
    });
    http.Get("/api/v1/([a-z]+)\\.json",[&](const Request& req,Response& res){
        for(auto a:actions)if(req.matches[1].str()==a.name){
            res.set_content(metadata(base,a),json);return;
        }
        error(res,404,"unknown mode");
    });
    http.Get("/api/v1/([a-z]+)(?:/(slow|normal|fast)/(left|right))?\\.svg",
        [](const Request& req,Response& res){
            for(auto a:actions)if(req.matches[1].str()==a.name){
                const string pace=req.matches[2].matched?req.matches[2].str():"normal";
                for(auto p:paces)if(pace==p.name && (a.mode!=Mode::still || p.value==1)){
                    res.set_content(svg({a.mode,p.value,req.matches[3].str()=="right"}),image);
                    return;
                }
            }
            error(res,404,"unknown variant");
        });
    http.Get("/v1/(3d|puff|turn)\\.webp",[](const Request& req,Response& res){
        res.set_file_content("public/v1/"+req.matches[1].str()+".webp","image/webp");
    });
    http.Get("/v1/fugu\\.glb",[](const Request&,Response& res){
        res.set_file_content("public/v1/fugu.glb","model/gltf-binary");
    });
    std::cout<<"FUGU API · "<<base<<"api/v1/index.json"<<std::endl;
    if(!http.listen("127.0.0.1",int(port))){
        std::cerr<<"Failed to bind to the loopback address on port "<<port<<"\n";return 1;
    }
}
