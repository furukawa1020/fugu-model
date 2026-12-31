#include <array>
#include "fugu.hpp"
#include <fstream>
#include <random>
#include <string>

namespace {
using namespace fugu;
using std::string;
using std::to_string;
using std::ostringstream;
constexpr auto lime="#b7ff35";
constexpr auto violet="#a66aff";
constexpr auto white="#faf8ff";
constexpr auto repo="https://github.com/furukawa1020/fugu-model";
void write(const string& name,const string& data){
    std::ofstream f("public/"+name);f<<data;
    if(!f)throw std::runtime_error("could not write "+name);
}
string star(int x,int y,double scale,const char* color,int i) {
    ostringstream s;
    s<<"<g transform=\"translate("<<x<<" "<<y<<") scale("<<scale<<")\"><path fill=\""<<color
     <<"\" d=\"M-2.5 -.5h2v-2h1v2h2v1h-2v2h-1v-2h-2z\"><animate attributeName=\"opacity\" values=\"1;.99;.16;.35;1\" dur=\""
     <<2.2+.47*i<<"s\" repeatCount=\"indefinite\"/></path></g>";
    return s.str();
}
string scenery() {
    std::minstd_rand rng(1020);
    ostringstream s;
    s<<R"_(<defs>
<radialGradient id="water" cx="50%" cy="45%" r="68%"><stop stop-color="#16102b"/><stop offset=".68" stop-color="#0b0916"/><stop offset="1" stop-color="#07070d"/></radialGradient>
<pattern id="dust" width="83" height="77" patternUnits="userSpaceOnUse"><path fill="#655495" d="M7 43h1v1H7zM53 11h1v1h-1z"/></pattern>
<path id="coral" d="M0 0v-22h-6v-3h-4v-13h4v10h6v-18h4v9h5v-9h4v12h-3v2H4v16h5v-5h4v-7h4v11h-3v5H4V0z"/>
<path id="kelp" d="M0 0v-11h4v-8h-4v-6h-3v-9h4v-6h5v9H3v5h4v6h3v9H6V0z"/>
<path id="minnow" d="M0 0h2v-2h6v1h2v2h-2v1H2V0H0M0 0l-3 -2v4z"/>
</defs>
<rect width="100%" height="100%" fill="url(#water)"/>
<rect width="100%" height="100%" fill="url(#dust)" opacity=".35"/>)_";
    for(int i=0;i<30;i++){
        int x=rng()%98+1,y=rng()%76+12;
        if(x>24&&x<76&&y>22&&y<75)continue;
        int size=rng()%4+2;
        s<<"<rect x=\""<<x<<"%\" y=\""<<y<<"%\" width=\""<<size<<""
         <<"\" height=\""<<size<<"\" stroke=\"#a783ff\" stroke-width=\"1.5\" opacity=\".5\" fill=\"none\">"
         <<"<animate attributeName=\"y\" values=\""<<y<<"%;"<<y-14<<"%\" dur=\""<<7+i%6<<"s\" begin=\"-"<<i*.69<<"s\" repeatCount=\"indefinite\"/>"
         <<"<animate attributeName=\"opacity\" values=\"0;.48;0\" dur=\""<<7+i%6<<"s\" begin=\"-"<<i*.69<<"s\" repeatCount=\"indefinite\"/></rect>\n";
    }
    for(int side=0;side<2;side++) {
        // Each reef is anchored to a bottom corner independent of viewport ratio.
        s<<"<svg x=\""<<side*50<<"%\" y=\"46%\" width=\"50%\" height=\"54%\" viewBox=\"0 0 160 160\" preserveAspectRatio=\""
         <<(side?"xMax":"xMin")<<"YMax meet\"><g "<<(side?"transform=\"translate(160 0) scale(-1 1)\"":"")<<">";
        s<<R"_(<g fill="#292143"><use href="#minnow" x="14" y="28"/><use href="#minnow" x="32" y="31"/><use href="#minnow" x="23" y="38"/>
<animateTransform attributeName="transform" type="translate" values="-4 1;6 -2;12 0;6 2;-4 1" dur="15s" repeatCount="indefinite"/></g>)_";
        for(int i=0;i<3;i++){
            int height=46-i*13+(side?5:0);
            string color=std::array<string,3>{"#1b1533","#2d2051","#493177"}[i];
            s<<"<g fill=\""<<color<<"\"><path d=\"M0 160";
            for(int k=0;k<20;k++){
                int h=std::max(0,height-int(k*4)+int(rng()%7));
                s<<"V"<<160-h<<"h8";
            }
            s<<"V160Z\"/>";
            for(int j=0;j<4;j++){
                int x=int(rng()%50)+2;
                s<<"<use href=\"#"<<(j%2?"coral":"kelp")<<"\" transform=\"translate("<<x<<" "
                 <<160-std::max(2,height-x/2)+5<<") scale("<<.32+(rng()%65)/100.<<")\"/>";
            }
            s<<"</g>";
        }
        s<<"</g></svg>\n";
    }
    return s.str();
}
string header(bool volume) {
    ostringstream s;
    s<<R"_(<svg width="49%" height="13%" viewBox="0 0 194 60" preserveAspectRatio="xMinYMid meet">
<a href=")_"
     <<repo<<R"_(" aria-label="FUGU on GitHub"><title>GitHub ・ 使い方</title>
<g transform="translate(18 17) scale(3)">
<path fill="#faf8ff" d="M0 0h6v2H2v1h3v2H2v3H0zM7 0h2v6h3V0h2v7h-1v1H8V7H7zM16 0h6v2h-5v4h3V5h-2V3h4v4h-1v1h-5V7h-1V1h1zM23 0h2v6h3V0h2v7h-1v1h-5V7h-1z"/>
<path fill="#b7ff35" d="M31 6h2v2h-2z"/></g></a></svg>
<svg x="51%" width="49%" height="13%" viewBox="0 0 194 60" preserveAspectRatio="xMaxYMid meet">)_";
    for(int n=0;n<2;n++) {
        bool selected=(n==int(volume));
        s<<"<a href=\""<<(n?"3d.svg":"demo.svg")<<"\" aria-label=\""<<n+2<<"D\"><g transform=\"translate("<<33+n*49<<" 9)\"><rect width=\"43\" height=\"42\" fill=\"#09090e\" fill-opacity=\"0\"/>"
         <<"<text x=\"21.5\" y=\"27\" font-size=\"17\" text-anchor=\"middle\" fill=\""<<(selected?lime:"#c3bcd4")<<"\" font-weight=\"bold\">"<<n+2<<"D</text>";
        if(selected)s<<R"_(<path fill="#b7ff35" d="M9 34h25v3H9z"/>)_";
        s<<"</g></a>";
    }
    s<<"<a href=\""<<repo<<R"_(" aria-label="GitHub"><title>GitHub ・ 使い方</title><g transform="translate(134 9)"><rect width="43" height="42" fill="#09090e" fill-opacity="0"/>
<path fill="#a66aff" d="M16 11h15v15h-4V18L14 31l-3 -3 13 -13h-8z"/></g></a></svg>)_";
    return s.str();
}
// Pixel-edged keys with independent hit areas and tactile downstrokes.
string button(int x,string id,string label,string icon,bool primary=false,string link={}) {
    ostringstream s;
    if(!link.empty())s<<"<a href=\""<<link<<"\">";
    s<<"<g transform=\"translate("<<x<<" 6)\"><g id=\""<<id<<"\" cursor=\"pointer\" role=\"button\" aria-label=\""<<label<<"\" tabindex=\"0\">"
     <<"<rect width=\"106\" height=\"48\" fill=\"#09090e\" fill-opacity=\"0\"/>"
     <<"<path fill=\""<<(primary?"#729f29":"#503384")<<"\" d=\"M0 6h106v36h-5v5H5v-5H0z\"/><g>"
     <<R"_(<animateTransform attributeName="transform" type="translate" values="0 0;0 4;0 4;0 0" dur=".21s" begin="click"/> )_"
     <<"<path fill=\""<<(primary?lime:"#221a38")<<"\" stroke=\""<<(primary?lime:"#9364de")<<"\" stroke-width=\"1.5\" d=\"M1 6h5V1h94v5h5v31h-5v5H6v-5H1z\"/>"
     <<"<g fill=\""<<(primary?"#100f17":white)<<"\"><path transform=\"translate(12 13)\" d=\""<<icon<<"\"/>"
     <<"<text x=\"65\" y=\"27\" text-anchor=\"middle\" font-size=\"14\" font-weight=\"bold\" font-family=\"sans-serif\">"<<label<<"</text></g></g></g></g>";
    if(!link.empty())s<<"</a>";
    return s.str();
}
string controls(bool volume) {
    ostringstream s;
    s<<R"_(<svg y="82%" width="100%" height="15%" viewBox="0 0 374 60">)_";
    const string puff="M6 0h6v3h3v3h3v6h-3v3h-3v3H6v-3H3v-3H0V6h3V3h3zM6 6v3h3V6z";
    if(volume) {
        s<<button(18,"play","およぐ","M2 0v18l15-9z",true)
         <<button(134,"spin","まわる","M3 2h9V0l6 5-6 5V7H5v6h9v4H1V5h2z")
         <<button(250,"glb","GLB","M7 0h4v8h5l-7 7-7-7h5zM1 16h16v2H1z",false,"v1/fugu.glb");
    } else {
        s<<button(18,"puff","ふくらむ",puff,true)
         <<button(134,"dash","ダッシュ","M0 2h5l6 7-6 7H0l6-7zM8 2h5l6 7-6 7H8l6-7z")
         <<button(250,"nap","ねむる","M6 0h4v3H7v8h4v3h7v2h-4v2H5v-3H2v-3H0V5h3V2h3z");
    }
    return s.str()+"</svg>";
}
string pet() {
    detail::Score sc{1,false,true};
    ostringstream s;
    s<<R"_(<svg x="-10%" y="13%" width="120%" height="68%" viewBox="-54 -45 108 90" overflow="visible">
<animate attributeName="x" values="-10%;-19%;-20%;-20%;-16%;-4%;1%;1%;0%;-10%" keyTimes="0;.17;.21;.24;.33;.52;.68;.72;.78;1" dur="19s" repeatCount="indefinite"/>
<g id="pet" role="button" aria-label="フグをふくらませる" tabindex="0" cursor="pointer">
<rect x="-24" y="-20" width="49" height="40" fill="#09090e" fill-opacity="0"/>)_";
    s<<sc.turn(false)<<sc.sprite(Mode::pet)<<"</g></g>"
     <<star(-28,-17,1.05,lime,1)<<star(22,-21,.7,violet,2)<<star(26,18,.86,lime,3)
     <<R"_(<g pointer-events="none" opacity="0">
<animate attributeName="opacity" values="0;1;1;0" keyTimes="0;.09;.68;1" begin="pet.click;puff.click" dur="1.6s"/>
<animateTransform attributeName="transform" type="translate" values="-4 -24;-6 -31;-4 -35;-2 -38" dur="1.6s" begin="pet.click;puff.click"/>
<path fill="#a66aff" d="M-4 0h3v1h2v-1h3v1h1v3H4v1H3v1H2v1H1v1h-2V7h-1V6h-1V5h-1V4h-1V1h1z"/>
<path fill="white" d="M-3 1h2v1h-2z"/></g>
<g opacity="0" pointer-events="none" fill="#c4a6ff"><animate attributeName="opacity" values="0;1;1;0" dur="4s" keyTimes="0;.1;.8;1" begin="nap.click"/>
<animateTransform attributeName="transform" type="translate" values="0 -6;2 -9;3 -12;7 -16" dur="4s" begin="nap.click"/>
<path d="M-25 -10h6v1.5l-3.5 3h3.5V-4h-6v-1.5l3.5 -3h-3.5zM-19 -20h8v2l-5 4h5v2h-8v-2l5 -4h-5z"/></g>
</svg>)_";
    return s.str();
}
string sculpture() {
    ostringstream s;
    s<<R"_(<svg x="-10%" y="13%" width="120%" height="65%" viewBox="-54 -45 108 90">
<g cursor="pointer" id="voxel" aria-label="立体のフグ">)_"
     <<R"_(<animateTransform attributeName="transform" type="rotate" values="0;-9;12;-4;0" dur=".72s" begin="click"/>)_";
    string manual;
    for(int i=0;i<8;++i) manual+=";angle"+to_string(i)+".click";
    for(int i=-2;i<8;i++) {
        string trigger=i==-2?"play.click":i==-1?"spin.click":"angle"+to_string(i)+".click";
        string path=i==-2?"3d":i==-1?"turn":"view"+to_string(i);
        string end="play.click;spin.click"+manual;
        auto pos=end.find(trigger);
        if(pos>0)end.erase(pos-1,trigger.size()+1);else end.erase(0,trigger.size()+1);
        s<<"<g display=\"none\"><set attributeName=\"display\" to=\"inline\" begin=\""
         <<(i==-1?"0s;":"")<<trigger<<"\" end=\""<<end<<"\"/>"
         <<"<image x=\"-36\" y=\"-36\" width=\"72\" height=\"72\" image-rendering=\"pixelated\" href=\"v1/"
         <<path<<".webp\"/></g>";
    }
    s<<"</g>"<<star(-28,-17,1.05,lime,1)<<star(22,-21,.7,violet,2)<<star(26,18,.86,lime,3)<<"</svg>";
    s<<R"_(<svg y="72%" width="100%" height="10%" viewBox="0 0 310 41">)_";
    for(int i=0;i<8;i++) {
        s<<"<g transform=\"translate("<<i*38+3<<" 0)\" id=\"angle"<<i<<"\" cursor=\"pointer\" tabindex=\"0\" role=\"button\" aria-label=\""
         <<i*45<<"度\"><rect width=\"38\" height=\"41\" fill=\"#09090e\" fill-opacity=\"0\"/><rect x=\"9\" y=\"18\" width=\"20\" height=\"5\" fill=\"#7850ae\">";
        s<<"<set attributeName=\"fill\" to=\"#b7ff35\" begin=\"angle"<<i<<".click\" end=\"play.click;spin.click";
        for(int j=0;j<8;j++)if(i!=j)s<<";angle"<<j<<".click";
        s<<"\"/></rect></g>";
    }
    return s.str()+"</svg>";
}
string page(bool volume) {
    return string(R"_(<svg xmlns="http://www.w3.org/2000/svg" width="100%" height="100%" font-family="monospace" shape-rendering="crispEdges" overflow="hidden">
<title>FUGU · )_")+(volume?"3D":"2D")+"</title><desc>"+
        (volume?"まわる、または目盛りを押して角度を選ぶ。GLBで立体モデルを保存。":"フグを押すとふくらみます。下のボタンでダッシュしたり、眠ったりします。")+
        "</desc>"+scenery()+header(volume)+(volume?sculpture():pet())+controls(volume)+"</svg>\n";
}
}
int main(){
    write("demo.svg",page(false));
    write("3d.svg",page(true));
    write("v1/fugu.svg",svg());
    write("v1/swim.svg",svg({Mode::swim}));
    write("v1/puff.svg",svg({Mode::puff}));
    write("v1/sleep.svg",svg({Mode::sleep}));
    write("v1/still.svg",svg({Mode::still}));
    write("v1/balloon.svg",svg({Mode::balloon}));
}
