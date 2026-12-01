#include "tools/clash_service_client.hpp"
#include <iostream>
#include <stdexcept>
using namespace endfield::tools;
int main(int argc,char** argv) {
    try {
        const auto submit=[](std::function<void()> work,std::function<void(std::exception_ptr)> done){try{work();done(nullptr);}catch(...){done(std::current_exception());}return true;};
        const auto transport=argc>1?makeClashTransport(submit,argv[1]):makeClashTransport(submit);
        bool called=false;
        transport("GET","/api/clash/state",{},[&](bool ok,const std::string&,const ehud::data::Json& json){
            called=true;
            if(!ok||!json["ready"].isBool()||!json["ready"].boolean()||!json["groups"].isArray()||json["groups"].array().empty())throw std::runtime_error("Native transport did not read live controller groups");
            std::cout<<"PASS native WinHTTP state route and controller groups (values omitted)\n";
        });
        if(!called)throw std::runtime_error("Missing completion");
        if(argc>2){
            bool delay=false;
            transport("GET","/api/clash/proxies/delay?group=PROXY&name=Node%20One&timeout=1000",{},[&](bool ok,const std::string&,const ehud::data::Json& json){delay=ok&&json["delays"]["Node One"].isNumber();});
            if(!delay)throw std::runtime_error("Native URL query was lost");
            std::cout<<"PASS native WinHTTP preserves percent-encoded delay query\n";
        }
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
