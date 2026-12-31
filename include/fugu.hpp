#pragma once
// FUGU — standalone SVG sprite, C++17. All times in the score are seconds.
#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>
#include <locale>

namespace fugu {
enum class Mode { pet, swim, puff, sleep, still };
struct Options {
    Mode mode = Mode::pet;
    double speed = 1.0;
    bool mirror = false;
};
namespace detail {
using std::string;
struct Score {
    double speed;
    bool still, interactive;
    string sec(double n) const {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << n/speed << "s";
        return out.str();
    }
    string track(string attr, string values, double length, string times = {},
                 string trigger = {}, string interpolation = "linear") const {
        if (still) return {};
        bool transform = attr=="scale" || attr=="translate" || attr=="rotate";
        string tag = transform ? "animateTransform" : "animate";
        string s = "<"+tag+" attributeName=\""+(transform ? "transform\" type=\""+attr : attr)
            +"\" values=\""+values+"\" dur=\""+sec(length)+"\"";
        if(!times.empty()) s+=" keyTimes=\""+times+"\"";
        if(interpolation!="linear") s+=" calcMode=\""+interpolation+"\"";
        s+=trigger.empty() ? " repeatCount=\"indefinite\"" : " begin=\""+trigger+"\"";
        return s+"/>";
    }
    string layer(string attr,string values,double len,string times={},string trigger={}) const {
        return "<g>"+track(attr,values,len,times,trigger);
    }
    string fish(Mode mode) const {
        const bool nap=mode==Mode::sleep, puff=mode==Mode::puff;
        const string tap="pet.click;puff.click";
        const string snooze="nap.click";
        std::ostringstream o;
        // Local pivot is at the centre of mass. Separate movement, breath and buoyancy.
        o<<layer("translate","0 0;-1 -1.8;-1.6 -1.9;-1.9 -.5;0 1.5;.8 1.8;1 .9;0 0",nap?6.8:4.7)
         <<layer("rotate","0;3;1;-3;-2;0",nap?7.3:5.3);
        if(interactive) {
            o<<layer("translate","0 0;1 1;3 -1;-6 0;-8 1;-6 1;-3 0;0 0",1.65,"0;.12;.2;.36;.48;.6;.8;1","dash.click")
             <<layer("rotate","0;10;-8;-3;3;0",1.4,"0;.18;.28;.59;.76;1","dash.click")
             <<layer("rotate","0;-9;-12;-7;-10;0",4,{},snooze);
        }
        o<<layer("scale","1 1;.99 1.025;1 1;1.012 .981;1 1",nap?4.2:2.3);
        // An anticipatory squeeze, expansion, overshoot, hold and two rebounds.
        const string inflate="1 1;.96 .9;1.07 1.27;1.16 1.49;1.13 1.4;1.14 1.43;1.14 1.41;1.04 1.12;.98 .94;1.01 1.025;1 1";
        if(!nap) {
            o<<"<g>";
            if(puff) o<<track("scale",inflate+";1 1",4.1,"0;.04;.09;.15;.21;.26;.49;.59;.64;.72;.78;1");
            else o<<track("scale","1 1;"+inflate+";1 1",12.7,"0;.27;.287;.303;.32;.34;.36;.415;.447;.46;.484;.5;1");
            if(interactive) o<<track("scale",inflate,2.55,"0;.065;.15;.23;.3;.37;.59;.76;.83;.93;1",tap)
                             <<track("scale","1 1;.91 1.09;1.12 .86;1.05 .94;.99 1.02;1 1",1.45,"0;.18;.26;.61;.8;1","dash.click")
                             <<track("scale","1 1;1.01 .96;1 1;1.01 .96;1 1",4,{},snooze);
        }
        o<<R"_(<g transform="translate(-36 -23)">
<g transform="translate(49 24)">)_"
         <<layer("scale","1 1;.65 .91;.9 1;.71 1.08;1 1",nap?2.8:.86)
         <<layer("rotate","0;-8;0;9;0",nap?3.2:.86);
        if(interactive) o<<track("rotate","0;-17;17;-17;17;-15;15;-12;12;-8;8;0",1.22,{},"dash.click");
        o<<R"_(<g transform="translate(-49 -24)">
<path fill="#a66aff" d="M47 22h5v-2h3v-2h3v-2h4v5h-1v3h-1v3h2v5h-4v-2h-3v-2h-3v-2h-5z"/>
<path fill="#6534b4" d="M53 23h4v-2h3v2h-2v2h-4v1h-2v-3z"/></g></g></g></g>
<g>)_"<<track("rotate","0 34 11;10 34 11;-3 34 11;0 34 11",1.89)
         <<R"_(<path fill="#a66aff" d="M29 13V8h3V6h4V4h6v2h-1v3h-1v4z"/>
<path fill="#6534b4" d="M32 9h6v3h-6z"/></g><g>)_"
         <<track("rotate","0 37 34;-12 37 34;3 37 34;0 37 34",1.63)
         <<R"_(<path fill="#a66aff" d="M34 33v7h3v2h6v-3h-2v-6z"/>
<path fill="#6534b4" d="M35 36h5v3h-5z"/></g>
<path fill="#b7ff35" d="M15 21h1v-3h2v-3h3v-2h3v-2h5V9h10v1h4v2h3v2h2v3h2v3h2v8h-2v3h-2v2h-3v2h-4v2H27v-1h-4v-2h-3v-2h-2v-3h-2v-3h-2v-5zM19 17v-5h2v2h3zM25 13V7h2v2h2v3zM42 13l4-5v6zM47 17h5v1h-2v3zM46 30h6v2h-5zM42 33l4 5v-5zM29 34v6h-2v-2h-1v-4zM19 29h3v6h-2v-2h-1z"/>
<path fill="#85c929" d="M47 18h2v3h2v7h-2v3h-2v2h-4v1h-5v-4h5v-2h2v-4h2z"/>
<g>)_"<<track("translate","0 0;0 .55;0 0",nap?4.2:2.3)
         <<R"_(<path fill="#f7f5fa" d="M16 26h6v2h6v1h9v-1h5v-1h3v4h-2v2h-3v2h-5v1h-8v-1h-4v-2h-3v-2h-2v-2h-2z"/>
<path fill="#c8c1e0" d="M28 35h7v-1h5v-2h3v-2h2v2h-2v2h-3v1h-5v1h-7z"/></g>
<path fill="#09090e" d="M32 14h3v2h-3zM39 13h2v2h-2zM42 17h3v3h-3zM36 18h2v2h-2zM29 12h1v1h-1zM31 22h1v2h-1z"/>
<path fill="white" d="M24 13h2v1h-2zM21 15h2v1h-2z"/>
<path fill="#a66aff" d="M22 25h5v1h-5z"/>
<g transform="translate(24 21)"><g>)_";
        if(nap) o<<R"_(<path fill="#09090e" d="M-3 -1h1v1h4v-1h1v2H2v1h-4V1h-1z"/>)_";
        else {
            o<<track("scale","1 1;1 1;1 .13;1 .13;1 1;1 1;1 .14;1 1;1 1;1 .13;1 .13;1 1;1 1",
                8.7,"0;.152;.162;.177;.191;.62;.633;.647;.67;.68;.697;.713;1");
            if(interactive) o<<track("scale","1 1;1 .12;1 .12;1 1;1 1",2.55,"0;.04;.16;.21;1",tap)
                <<track("scale","1 1;1 .13;1 .13;1 1",4,"0;.052;.95;1",snooze);
            o<<R"_(<path fill="#09090e" d="M-3 -3h1v-1h4v1h1v5h-1v1h-4V2h-1z"/><path fill="white" d="M-2 -3h2v2h-2z">)_"
                <<track("translate","0 0;0 0;1.7 .8;1.7 .8;0 0;0 0",6.3,"0;.26;.29;.48;.53;1")<<"</path>";
        }
        o<<R"_(</g></g><path fill="#09090e" d="M16 24h3v1h-3zM19 23h1v1h-1z">)_";
        if(!nap) {
            const string smile="M16 24h3v1h-3zM19 23h1v1h-1z";
            const string oh="M16 23h3v3h-3zM19 24h1v1h-1z";
            o<<track("d",smile+";"+oh+";"+smile+";"+smile,puff?4.1:12.7,puff?"0;.05;.61;1":"0;.283;.45;1",{},"discrete");
            if(interactive) o<<track("d",oh+";"+smile,2.2,"0;.86",tap,"discrete");
        }
        o<<R"_(</path><g transform="translate(34 24)"><g>)_"
         <<track("rotate","-4;-26;3;25;-4",nap?3.4:1.19)
         <<layer("scale","1 1;.75 .8;1 1;1.07 .83;1 1",nap?3.4:1.19)
         <<R"_(<path fill="#a66aff" d="M0 -1h2v-1h5v1h2v2H7v2H2V2H0z"/>
<path fill="#7136be" d="M2 1h5v1H2z"/><path fill="#d1abff" d="M2 -1h4v1H2z"/></g></g></g></g>)_";
        if(!nap) o<<"</g>";
        o<<"</g>";
        if(interactive) o<<"</g></g></g>";
        o<<"</g></g>";
        return o.str();
    }

    string sprite(Mode mode) const {
        std::ostringstream o;
        const bool lane=mode==Mode::swim;
        if(lane) {
            o<<layer("translate","0 0;-58 2;-68 -2;-68 -2;-54 -4;0 0;58 3;68 1;68 1;54 -3;0 0",14,"0;.18;.22;.26;.3;.5;.68;.72;.76;.8;1")
             <<layer("scale","1 1;1 1;.2 1;-1 1;-1 1;-.2 1;1 1;1 1",14,"0;.222;.24;.258;.722;.74;.758;1");
        }
        if(mode!=Mode::still) for(int i=0;i<3;++i) {
            o<<"<g opacity=\"0\" fill=\"none\" stroke=\"#ad84ff\" stroke-width=\".65\">"
             <<"<animateTransform attributeName=\"transform\" type=\"translate\" values=\"-21 1;-24 -2;-26 -7;-25 -12;-29 -20\" dur=\""<<sec(3.9+i*.27)<<"\" begin=\"-"<<sec(.5+i*1.5)<<"\" repeatCount=\"indefinite\"/>"
             <<"<animate attributeName=\"opacity\" values=\"0;.8;.6;0;0\" keyTimes=\"0;.07;.33;.56;1\" dur=\""<<sec(3.9+i*.27)<<"\" begin=\"-"<<sec(.5+i*1.5)<<"\" repeatCount=\"indefinite\"/>"
             <<"<path d=\"M-1 -1h2v2h-2z\" transform=\"scale("<<(i==1?"1.5":".85")<<")\"/></g>";
        }
        o<<fish(mode);
        if(lane)o<<"</g></g>";
        return o.str();
    }
};
} // detail
inline std::string svg(Options options = {}) {
    if(!std::isfinite(options.speed)||options.speed<.1||options.speed>5.)
        throw std::invalid_argument("speed must be in [0.1,5]");
    bool lane=options.mode==Mode::swim;
    detail::Score score{options.speed,options.mode==Mode::still,false};
    std::string box=lane?"-108 -38 216 76":"-34 -34 68 68";
    return "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\""+box+
        "\" role=\"img\" shape-rendering=\"crispEdges\"><title>FUGU</title><g transform=\"scale("+
        (options.mirror?"-1":"1")+" 1)\">"+score.sprite(options.mode)+"</g></svg>\n";
}
} // fugu
