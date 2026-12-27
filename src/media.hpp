#include "language.hpp"
#pragma once
#include "runtime.hpp"
// Read only the ISO BMFF index. Never decode the user's recordings here.
struct Media {
 int video=0,audio=0;
 double seconds=0;
 bool content=false;
 bool ready()const{return video==1&&content&&audio>0;}
};
namespace index_mp4 {
constexpr uint32_t tag(const char*s){return (uint32_t(s[0])<<24)|(uint32_t(s[1])<<16)|(uint32_t(s[2])<<8)|uint32_t(s[3]);}
struct Reader {
 std::ifstream f;
 Media data;
 unsigned budget=8192;
 uint64_t value(uint64_t at,int bytes){
  uint8_t a[8]{};f.seekg((std::streamoff)at);
  if(!f.read((char*)a,bytes))return 0;
  uint64_t n=0;for(int i=0;i<bytes;i++)n=(n<<8)|a[i];return n;
 }
 void parse(uint64_t pos,uint64_t end,int depth=0){
  while(f&&budget&&end-pos>=8){
   --budget;
   auto size=value(pos,4);auto id=value(pos+4,4);uint64_t head=8;
   if(size==1){if(end-pos<16)return;head=16;size=value(pos+8,8);}
   if(!size)size=end-pos;
   if(size<head||size>end-pos)return;
   auto begin=pos+head,room=size-head;
   if((depth==0&&id==tag("moov"))||(depth==1&&id==tag("trak"))||(depth==2&&id==tag("mdia")))parse(begin,pos+size,depth+1);
   if(depth==3&&id==tag("hdlr")&&room>=12){
    auto type=value(begin+8,4);data.audio+=type==tag("soun");data.video+=type==tag("vide");
   }
   if(depth==0&&id==tag("mdat")&&room>0)data.content=true;
   if(depth==1&&id==tag("mvhd")&&room>=20){
    bool v1=value(begin,1)==1;auto off=v1?20:12;
    if(!v1||room>=32){
     auto scale=value(begin+off,4);auto ticks=value(begin+off+4,v1?8:4);
     if(scale&&ticks/scale<864000)data.seconds=double(ticks)/scale;
    }
   }
   pos+=size;
  }
 }
 explicit Reader(const fs::path&path):f(path,std::ios::binary|std::ios::ate){if(f){auto n=f.tellg();if(n>0)parse(0,uint64_t(n));}}
};
}
inline Media inspectMp4(const fs::path& path){return index_mp4::Reader(path).data;}
inline Media verifyMp4(const fs::path& path,int expected){
 Media info{};
 for(int attempt=0;attempt<12;attempt++){
  info=inspectMp4(path);if(info.ready())break;Sleep(60);
 }
 check(info.ready(),ncLang::pick("Не удалось подтвердить запись MP4. Проверьте файл в папке клипов.","Could not verify MP4. Check the clips folder."));
 check(info.audio==expected,ncLang::pick("В MP4 найдено дорожек: ","Tracks found in MP4: ")+std::to_string(info.audio)+ncLang::pick(" из "," of ")+std::to_string(expected)+ncLang::pick(". Файл сохранён для проверки.",". File saved for review."));
 return info;
}
