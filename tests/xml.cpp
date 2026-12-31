#include <expat.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc,char** argv) {
    for(int i=1;i<argc;i++) {
        std::ifstream f(argv[i]);
        std::string doc((std::istreambuf_iterator<char>(f)),{});
        auto parser=XML_ParserCreate(nullptr);
        if(!XML_Parse(parser,doc.c_str(),doc.size(),true)) {
            std::cerr<<argv[i]<<": "<<XML_ErrorString(XML_GetErrorCode(parser))<<'\n';
            XML_ParserFree(parser);
            return 1;
        }
        XML_ParserFree(parser);
    }
}
