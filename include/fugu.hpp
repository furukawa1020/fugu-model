#pragma once
// FUGU — standalone SVG sprite, C++17. All times in the score are seconds.
#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>
#include <locale>

namespace fugu {
enum class Mode { pet, swim, puff, sleep, still, balloon, blink, dash };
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
        const bool dash=mode==Mode::dash;
        const bool inflate_body=!nap && mode!=Mode::blink && !dash;
        const double eyelid_cycle=mode==Mode::blink ? 3.8 : 8.7;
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
        if(dash)o<<layer("scale","1 1;1.1 .87;1 1;.96 1.06;1 1",1.4);
        else o<<layer("scale","1 1;.99 1.025;1 1;1.012 .981;1 1",nap?4.2:2.3);
        // An anticipatory squeeze, expansion, overshoot, hold and two rebounds.
        const string inflate="1 1;.96 .9;1.07 1.27;1.16 1.49;1.13 1.4;1.14 1.43;1.14 1.41;1.04 1.12;.98 .94;1.01 1.025;1 1";
        if(inflate_body) {
            o<<"<g>";
            if(puff) o<<track("scale",inflate+";1 1",4.1,"0;.04;.09;.15;.21;.26;.49;.59;.64;.72;.78;1");
            else o<<track("scale","1 1;"+inflate+";1 1",12.7,"0;.27;.287;.303;.32;.34;.36;.415;.447;.46;.484;.5;1");
            if(interactive) o<<track("scale",inflate,2.55,"0;.065;.15;.23;.3;.37;.59;.76;.83;.93;1",tap)
                             <<track("scale","1 1;.91 1.09;1.12 .86;1.05 .94;.99 1.02;1 1",1.45,"0;.18;.26;.61;.8;1","dash.click")
                             <<track("scale","1 1;1.01 .96;1 1;1.01 .96;1 1",4,{},snooze);
        }
        o<<R"_(<g transform="translate(-36 -23)">
<g transform="translate(49 24)">)_"
         <<layer("scale","1 1;.65 .91;.9 1;.71 1.08;1 1",nap?2.8:dash?.39:.86)
         <<layer("rotate","0;-8;0;9;0",nap?3.2:dash?.39:.86);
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
                eyelid_cycle,"0;.152;.162;.177;.191;.62;.633;.647;.67;.68;.697;.713;1");
            o<<"<g>";
            if(inflate_body)o<<track("scale","1 1;1 1;1 .14;1 .14;1 1;1 1",puff?4.1:12.7,puff?"0;.02;.04;.08;.11;1":"0;.277;.283;.297;.307;1");
            if(interactive) o<<track("scale","1 1;1 .12;1 .12;1 1;1 1",2.55,"0;.04;.16;.21;1",tap)
                <<track("scale","1 1;1 .13;1 .13;1 1",4,"0;.052;.95;1",snooze);
            o<<R"_(<path fill="#09090e" d="M-3 -3h1v-1h4v1h1v5h-1v1h-4V2h-1z"/><g>)_"
             <<track("opacity","1;0;1;0;1;0;1;1",eyelid_cycle,"0;.159;.186;.628;.642;.675;.71;1",{},"discrete")
             <<R"_(<path fill="white" d="M-2 -3h2v2h-2z">)_";
            if(inflate_body)o<<track("opacity","1;0;1;1",puff?4.1:12.7,puff?"0;.03;.09;1":"0;.28;.307;1",{},"discrete");
            o<<track("translate","0 0;0 0;1.7 .8;1.7 .8;0 0;0 0",6.3,"0;.26;.29;.48;.53;1");
            if(interactive)o<<track("opacity","0;1",.46,"0;.92",tap,"discrete")
                            <<track("opacity","0;1",4,"0;.99",snooze,"discrete");
            o<<"</path></g></g>";
        }
        o<<R"_(</g></g><path fill="#09090e" d="M16 24h3v1h-3zM19 23h1v1h-1z">)_";
        if(inflate_body) {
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
        if(inflate_body) o<<"</g>";
        o<<"</g>";
        if(interactive) o<<"</g></g></g>";
        o<<"</g></g>";
        return o.str();
    }

    // Turn via a front-facing drawing. Flipping only while the profile is
    // invisible avoids a one-pixel silhouette when the fish changes direction.
    string turn(bool lane, double lane_cycle=14) const {
        const double cycle=lane?lane_cycle:19;
        const string times=lane?"0;.224;.256;.724;.756;1":"0;.211;.239;.687;.715;1";
        std::ostringstream o;
        o<<"<g opacity=\"0\">"<<track("opacity","0;1;0;1;0;0",cycle,times,{},"discrete")
         <<layer("translate","0 -1;0 1;0 -1",2.3)
         <<R"_(<path fill="#a66aff" d="M-3 -13v-5h2v-2h4v7z"/>
<path fill="#b7ff35" d="M-5 -15H5v1h4v2h3v3h2v4h2V5h-2v4h-3v3H7v2H-7v-2h-4V9h-3V5h-2V-5h2v-4h2v-3h3v-2h4zM-10 -11v-4h1v2h2zM7 -13h2v-2h1v4z"/>
<path fill="#faf8ff" d="M-14 4h5v1H9V4h5v4h-3v3H7v2H-7v-2h-4V8h-3zM-8 -11h3v1h-3z"/>
<path fill="#09090e" d="M-2 1h4v1h-4zM-3 0h1v1h-1zM2 0h1v1H2zM-1 -11h2v2h-2zM3 -9h1v1H3z"/>
<g>)_";
        if(interactive)o<<track("scale","1 1;1 .14;1 .14;1 1",4,"0;.052;.95;1","nap.click");
        for(int x:{-8,8}) {
            o<<"<g transform=\"translate("<<x<<" -2)\">"
             <<R"_(<path fill="#09090e" d="M-3 -3h1v-1h4v1h1v5h-1v1h-4V2h-1z"/><path fill="#fff" d="M-2 -3h2v2h-2z"/></g>)_";
        }
        o<<R"_(</g><path fill="#a66aff" d="M-11 2h5v1h-5zM6 2h5v1H6z"/>)_";
        for(int side:{-1,1})o<<"<g transform=\"scale("<<side<<" 1)\"><g>"
            <<track("rotate","-12 14 2;18 14 2;-12 14 2",.48)
            <<R"_(<path fill="#a66aff" d="M14 0h5v1h2v3h-2v1h-5z"/><path fill="#7136be" d="M15 3h4v1h-4z"/></g></g>)_";
        o<<"</g></g><g>"<<track("opacity","1;0;1;0;1;1",cycle,times,{},"discrete")
         <<track("scale","1 1;-1 1;1 1;1 1",cycle,lane?"0;.24;.74;1":"0;.225;.701;1",{},"discrete");
        return o.str();
    }

    string sprite(Mode mode) const {
        std::ostringstream o;
        const bool lane=mode==Mode::swim||mode==Mode::dash;
        if(mode==Mode::balloon) {
            o<<R"_(<path fill="#a66aff" d="M-46 -20H-4v2h2v2h2v17h2v2h3v2h4v2H3V6H0V5h-2v1h-44V4h-2V2h-2v-18h2v-2h2z"/>
<path fill="#fff" d="M-46 -21H-4v2h2v2h2V0h2v2h3v2h4v2H3V5H0V4h-2v1h-44V3h-2V1h-2v-18h2v-2h2z"/>
<path fill="#b7ff35" d="M9 -20h1v2h2v1h-2v2H9v-2H7v-1h2zM52 11h1v2h2v1h-2v2h-1v-2h-2v-1h2z"><animate attributeName="opacity" values="1;.3;1" dur=")_"<<sec(2.6)<<R"_(" repeatCount="indefinite"/></path>
<path fill="#a66aff" d="M51 -19h1v1h1v1h-1v1h-1v-1h-1v-1h1z"><animate attributeName="opacity" values=".5;1;.5" dur=")_"<<sec(2)<<R"_(" repeatCount="indefinite"/></path>
<g transform="translate(33 1)"><g transform="scale(.88)">)_";
        }
        if(mode==Mode::dash) {
            o<<layer("translate","0 0;-64 -4;-68 -3;-68 -3;-58 1;0 1;64 4;68 3;68 3;58 0;0 0",
                     5.6,"0;.115;.22;.26;.395;.5;.615;.72;.76;.895;1")<<turn(true,5.6);
        } else if(lane) {
            o<<layer("translate","0 0;-58 2;-68 -2;-68 -2;-54 -4;0 0;58 3;68 1;68 1;54 -3;0 0",14,"0;.18;.22;.26;.3;.5;.68;.72;.76;.8;1")
             <<turn(true);
        }
        if(mode!=Mode::still&&mode!=Mode::balloon) for(int i=0;i<3;++i) {
            o<<"<g opacity=\"0\" fill=\"none\" stroke=\"#ad84ff\" stroke-width=\".65\">"
             <<"<animateTransform attributeName=\"transform\" type=\"translate\" values=\"-21 1;-24 -2;-26 -7;-25 -12;-29 -20\" dur=\""<<sec(3.9+i*.27)<<"\" begin=\"-"<<sec(.5+i*1.5)<<"\" repeatCount=\"indefinite\"/>"
             <<"<animate attributeName=\"opacity\" values=\"0;.8;.6;0;0\" keyTimes=\"0;.07;.33;.56;1\" dur=\""<<sec(3.9+i*.27)<<"\" begin=\"-"<<sec(.5+i*1.5)<<"\" repeatCount=\"indefinite\"/>"
             <<"<path d=\"M-1 -1h2v2h-2z\" transform=\"scale("<<(i==1?"1.5":".85")<<")\"/></g>";
        }
        o<<fish(mode);
        if(lane||mode==Mode::balloon)o<<"</g></g>";
        return o.str();
    }
};
} // detail
inline std::string svg(Options options = {}) {
    if(!std::isfinite(options.speed)||options.speed<.1||options.speed>5.)
        throw std::invalid_argument("speed must be in [0.1,5]");
    bool lane=options.mode==Mode::swim||options.mode==Mode::dash;
    detail::Score score{options.speed,options.mode==Mode::still,false};
    std::string box=lane?"-108 -38 216 76":options.mode==Mode::balloon?
        (options.mirror?"-64 -31 122 62":"-58 -31 122 62"):"-34 -34 68 68";
    return "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\""+box+
        "\" role=\"img\" shape-rendering=\"crispEdges\"><title>FUGU</title><g transform=\"scale("+
        (options.mirror?"-1":"1")+" 1)\">"+score.sprite(options.mode)+"</g></svg>\n";
}

// A short, single-line UTF-8 caption. Keep the speech balloon empty by default.
inline std::string balloon(const std::string& caption = {}, double speed = 1, bool mirror = false) {
    auto art = svg({Mode::balloon,speed,mirror});
    if(caption.empty())return art;
    std::string escaped;
    unsigned count=0;
    for(unsigned char ch:caption){
        if(ch<32)throw std::invalid_argument("caption must be a single line");
        if((ch&0xc0)!=0x80)++count;
        if(ch=='&')escaped+="&amp;";
        else if(ch=='<')escaped+="&lt;";
        else if(ch=='>')escaped+="&gt;";
        else escaped+=static_cast<char>(ch);
    }
    if(count>12)throw std::invalid_argument("caption must fit in 12 characters");
    int size=count<=5?7:count<=6?6:count<=8?5:count<=10?4:3;
    art.insert(art.rfind("</svg>"),
        std::string("<text x=\"")+(mirror?"25":"-25")+"\" y=\"-8\" text-anchor=\"middle\" dominant-baseline=\"central\" "
        "font-weight=\"bold\" font-family=\"sans-serif\" fill=\"#09090e\" font-size=\""+
        std::to_string(size)+"\">"+escaped+"</text>");
    return art;
}
} // fugu
