#include "pack_tests.hpp"

namespace checks {
using namespace dt::discovery;
inline void patterns(){
    uint8_t data[4096]={};
    Image im{};
    assert(!im.init(data,0,1) && !im.init(data,sizeof data,1));
    im.bytes=data;im.size=sizeof data;im.text={8,40};
    uint8_t code[]={1,2,3,4,5,6,7,8};
    memcpy(data+32,code,8);
    assert(im.find(im.text,"01020304|....0708")==36);
    assert(!im.find(im.text,"010203040506070809"));
    assert(!im.find({8,39},"0102030405060708"));
    assert(!im.find(im.text,"01zz") && !im.find(im.text,"01a"));
    memcpy(data+8,code,8);
    data[12]=50;
    assert(!im.find(im.text,"01020304|....0708"));
    assert(im.find(im.text,"0102030405060708")==32);
    assert(im.u32(4094)==0 && !im.target(38));
    puts("PASS. Wildcards, ambiguous signatures and scan boundaries.");
}
inline bool probe(const char* path){
    // build.py maps the sections at their virtual addresses in a private
    // temporary file. Never launch the game or change its files.
    FILE* file=fopen(path,"rb");
    if(!file)return false;
    fseek(file,0,SEEK_END);
    auto length=ftell(file);
    if(length<4096 || length>0x40000000){fclose(file);return false;}
    std::vector<uint8_t> data(static_cast<size_t>(length));
    rewind(file);
    auto count=fread(data.data(),1,data.size(),file);
    fclose(file);
    if(count!=data.size())return false;
    uint32_t pe=0;
    memcpy(&pe,data.data()+60,4);
    if(pe>data.size()-264)return false;
    uint64_t base=0;
    memcpy(&base,data.data()+pe+48,8);
    Image im{};
    if(!im.init(data.data(),data.size(),base))return false;
    packing::probe(im,data);
    terrain::probe(im,data);
    return true;
}
}

int main(int argc,char** argv){
    checks::patterns();
    if(argc==1){
        checks::packing::run();
        checks::terrain::run();
        checks::terrain::checkRest({},{});
    }else if(argc!=2 || !checks::probe(argv[1])){
        fputs("Expected one mapped Dirt Town executable.\n",stderr);
        return 1;
    }
    return 0;
}
