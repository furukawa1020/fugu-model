#include "raster.hpp"
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <conio.h>
#include <io.h>
#else
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>
#endif

namespace {
using namespace fugu::volume;
using std::string;
volatile std::sig_atomic_t stopped=0;
void stop(int){stopped=1;}

// Restore the cursor, alternate screen and input even after a signal.
class Terminal {
#ifdef _WIN32
    HANDLE handle=GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode=0; UINT cp=GetConsoleOutputCP();
#else
    termios old{};
    bool changed=false;
#endif
public:
    bool active=false;
    int cols=80,rows=24;
    Terminal(bool animate) {
#ifdef _WIN32
        active=animate&&_isatty(1)&&_isatty(0);
        if(GetConsoleMode(handle,&mode)) {
            SetConsoleOutputCP(CP_UTF8);
            SetConsoleMode(handle,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
#else
        active=animate&&isatty(1)&&isatty(0);
        if(active&&tcgetattr(0,&old)==0) {
            termios raw=old;
            raw.c_lflag&=~(ICANON|ECHO);raw.c_cc[VMIN]=0;raw.c_cc[VTIME]=0;
            changed=tcsetattr(0,TCSANOW,&raw)==0;
            active=changed;
        } else active=false;
#endif
        if(active)std::cout<<"\033[?1049h\033[?25l\033[2J";
        resize();
    }
    void resize(){
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO b{};
        if(GetConsoleScreenBufferInfo(handle,&b)){
            cols=b.srWindow.Right-b.srWindow.Left+1;rows=b.srWindow.Bottom-b.srWindow.Top+1;
        }
#else
        winsize size{};
        if(ioctl(1,TIOCGWINSZ,&size)==0&&size.ws_row&&size.ws_col) {
            cols=size.ws_col; rows=size.ws_row;
        }
#endif
        cols=std::clamp(cols,1,420);rows=std::clamp(rows,1,140);
    }
    int key(){
        if(!active)return -1;
#ifdef _WIN32
        if(!_kbhit())return -1;
        int c=_getch();
        if(c==224||c==0){int k=_getch();return k==75?'a':k==77?'d':0;}
        return c;
#else
        unsigned char ch;
        return read(0,&ch,1)==1?ch:-1;
#endif
    }
    ~Terminal(){
        if(active)std::cout<<"\033[0m\033[?25h\033[?1049l"<<std::flush;
#ifdef _WIN32
        if(mode)SetConsoleMode(handle,mode);
        SetConsoleOutputCP(cp);
#else
        if(changed)tcsetattr(0,TCSANOW,&old);
#endif
    }
};
string color(RGB c,bool bg) {
    return string(bg?"\033[48;2;":"\033[38;2;")+std::to_string(c>>16)+";"+
        std::to_string((c>>8)&255)+";"+std::to_string(c&255)+"m";
}
string canvas(const Raster& r,int w,int h,int left,int top,float t,bool plain) {
    auto pixel=[&](int x,int y)->RGB {
        int i=x-left,j=y-top;
        if(i>=0&&i<r.w&&j>=0&&j<r.w&&r.pixels[j*r.w+i])return r.pixels[j*r.w+i];
        for(int k=1;k<15;++k){
            int by=h-1-(int(t*(k%4+1)+k*113)%h);
            int bx=(k*97+int(2*std::sin(t+k))+w*2)%w;
            if(y==by&&x==bx)return k%4?0x593e88:violet;
        }
        return 0x09090e;
    };
    string out;
    for(int y=0;y<h;y+=2) {
        RGB fg=~0u,bg=~0u;
        for(int x=0;x<w;x++) {
            auto a=pixel(x,y),b=pixel(x,y+1);
            if(plain) {
                auto c=a==0x09090e?b:a;
                out+=c==0x09090e?' ':c==0x593e88?'.':(c>>16)<35?'@':
                    ((c>>8)&255)>202?((c&255)>170?'o':'#'):'*';
            } else {
                if(a!=fg){out+=color(a,false);fg=a;}
                if(b!=bg){out+=color(b,true);bg=b;}
                out+="▀";
            }
        }
        if(!plain)out+="\033[0m";
        out+="\r\n";
    }
    return out;
}
}

int main(int argc,char** argv) {
    bool plain=std::getenv("NO_COLOR")!=nullptr;
    int frames=0;
    for(int i=1;i<argc;i++) {
        string opt=argv[i];
        if(opt=="--once")frames=1;
        else if(opt=="--plain")plain=true;
        else if(opt=="--frames"&&i+1<argc&&(frames=std::atoi(argv[++i]))>0){}
        else {
            std::cerr<<"fugu [--once | --frames N] [--plain]\n"
                "Space: puff, Z: sleep/wake, A/D or arrows: turn, R: spin, Q: quit\n";
            return opt=="--help"?0:2;
        }
    }
    std::signal(SIGINT,stop);std::signal(SIGTERM,stop);
#ifndef _WIN32
    std::signal(SIGHUP,stop);
#endif
    Terminal term(frames!=1);
    if(!term.active&&!frames)frames=1;
    auto model=make_model();
    float pos=.5f, direction=-1, yaw=.3f, lastPuff=-10, spin=-10;
    bool nap=false;
    constexpr int fps=20;
    auto next=std::chrono::steady_clock::now();
    for(int frame=0;!stopped&&(!frames||frame<frames);++frame) {
        float t=float(frame)/fps;
        int key;
        while((key=term.key())>=0) {
            if(key=='q'||key=='Q')return 0;
            if(key==' ') {lastPuff=t;nap=false;}
            if(key=='z'||key=='Z')nap=!nap;
            if(key=='d'||key=='C'){direction=1;nap=false;}
            if(key=='a'||key=='D'){direction=-1;nap=false;}
            if(key=='r'||key=='R')spin=t;
        }
        term.resize();
        int w=std::max(1,term.cols-1),h=std::max(2,term.rows*2-4);
        int side=std::max(2,std::min({h,w,std::max(28,w/2)}));
        if(!nap)pos+=direction*.0068f;
        if(pos<=0||pos>=1){pos=std::clamp(pos,0.f,1.f);direction=-direction;}
        yaw+=((direction>0?tau/2-.3f:.3f)-yaw)*.19f;
        float swell=puff(t-lastPuff<3?t-lastPuff:std::fmod(t,11.f)-4.f);
        float shut=nap?1:std::max({blink(std::fmod(t,4.7f)-1),blink(t-lastPuff),blink(std::fmod(t,11.f)-4)});
        float angle=yaw+tau*ease((t-spin)/1.8f);
        Raster r(side);r.draw(model,sample(nap?t*.35f:t,nap?0:swell,shut,angle,nap),36);
        int top=int((h-side)*(.5f+.36f*std::sin(t*.87f)));
        if(term.active)std::cout<<"\033[H";
        std::cout<<canvas(r,w,h,int((w-side)*pos),top,t,plain);
        if(term.active){
            string help=" FUGU   [Space] puff   [Z] sleep   [A/D] turn   [R] spin   [Q] exit";
            if(w<65)help=" Q exit   Space puff   Z sleep   R spin";
            std::cout<<help.substr(0,w)<<"\033[J"<<std::flush;
            next+=std::chrono::milliseconds(1000/fps);std::this_thread::sleep_until(next);
        }
    }
}
