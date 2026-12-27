#include "language.hpp"
#pragma once
#include "media.hpp"
#include <cmath>

// Only the public prefixes of FFmpeg 7's AV* objects, all allocated by FFmpeg.
// Never open a codec here. The replay output keeps running throughout the copy.
namespace interval {
struct Rate {int n,d;};
using Opaque=void*;
struct Stream {
 Opaque klass;int index,id;Opaque codec,priv;Rate tb;
 int64_t start,duration,frames;int disposition;
};
struct Context {
 Opaque klass,demuxer,muxer,priv,io;int flags;unsigned count;Stream** streams;
};
struct Packet {
 Opaque buf;int64_t pts,dts;uint8_t *data;int size,index,flags;
 Opaque side;int sidecount;int64_t duration,pos;
};
struct Entry {int64_t pos,time;uint32_t flagsAndSize;int distance;};
static_assert(offsetof(Stream,tb)==32&&offsetof(Context,streams)==48&&offsetof(Packet,pos)==72);
using C=const char*;
struct Api {
 #define FORMAT(X) \
 X(unsigned,avformat_version) X(int,avformat_find_stream_info,Context*,Opaque) X(int,avformat_open_input,Context**,C,Opaque,Opaque) X(void,avformat_close_input,Context**) \
 X(int,avformat_index_get_entries_count,Stream*) X(const Entry*,avformat_index_get_entry,Stream*,int) \
 X(int,avformat_alloc_output_context2,Context**,Opaque,C,C) X(void,avformat_free_context,Context*) \
 X(Stream*,avformat_new_stream,Context*,Opaque) X(int,avio_open,Opaque*,C,int) X(int,avio_closep,Opaque*) \
 X(int,avformat_write_header,Context*,Opaque) X(int,av_write_trailer,Context*) X(int,av_read_frame,Context*,Packet*) \
 X(int,av_seek_frame,Context*,int,int64_t,int) X(int,av_interleaved_write_frame,Context*,Packet*)
 #define CODEC(X) \
 X(unsigned,avcodec_version) X(int,avcodec_parameters_copy,Opaque,Opaque) X(Packet*,av_packet_alloc) \
 X(void,av_packet_unref,Packet*) X(void,av_packet_rescale_ts,Packet*,Rate,Rate) X(void,av_packet_free,Packet**)
 #define FIELD(r,n,...) r(*n)(__VA_ARGS__)=nullptr;
 FORMAT(FIELD) CODEC(FIELD)
 #undef FIELD
 Api(){
  auto lib=GetModuleHandleW(L"avformat-61.dll");
  #define RESOLVE(r,n,...) n=reinterpret_cast<decltype(n)>(GetProcAddress(lib,#n));check(n!=nullptr,#n);
  check(lib,ncLang::pick("Нет библиотеки avformat-61","Missing avformat-61"));FORMAT(RESOLVE)
  lib=GetModuleHandleW(L"avcodec-61.dll");check(lib,ncLang::pick("Нет библиотеки avcodec-61","Missing avcodec-61"));CODEC(RESOLVE)
  #undef RESOLVE
  #undef FORMAT
  #undef CODEC
  check((avformat_version()>>16)==61&&(avcodec_version()>>16)==61,ncLang::pick("Нужен FFmpeg 7","FFmpeg 7 required"));
 }
};
using AudioEnds=std::vector<std::vector<uint8_t>>;
struct Movie {
 Api api;
 Context *in=nullptr,*out=nullptr;
 Packet* p=nullptr;
 Stream* video=nullptr;
 int frames=0;
 std::ifstream bytes;
 void open(const fs::path&path){
  check(api.avformat_open_input(&in,path8(path).c_str(),nullptr,nullptr)>=0,ncLang::pick("Не удалось открыть повтор","Could not open replay"));
  check(in->count>=2&&in->count<=7,ncLang::pick("Неожиданный формат MP4","Unexpected MP4 format"));
  bytes.open(path,std::ios::binary);
  check(bool(bytes),ncLang::pick("Не удалось прочитать данные повтора","Could not read replay data"));
  video=in->streams[0];
  frames=api.avformat_index_get_entries_count(video);
  check(frames>0&&frames<=150000&&video->tb.n>0&&video->tb.d>0&&video->duration>0,ncLang::pick("Нет индекса кадров","Missing frame index"));
 }
 const Entry& at(int i){
  auto *e=api.avformat_index_get_entry(video,i);check(e,ncLang::pick("Нет кадра в индексе","Frame missing from index"));return *e;
 }
 std::vector<char> packetEnd(int i){
  auto&entry=at(i);
  unsigned size=entry.flagsAndSize>>2;
  size_t len=std::min<unsigned>(size,256);
  std::vector<char> part(len);
  check(size&&entry.pos>=0,ncLang::pick("Нет данных кадра","Missing frame data"));
  bytes.seekg(entry.pos+size-len);
  check(bool(bytes.read(part.data(),len)),ncLang::pick("Не удалось проверить границу кадров","Could not check frame boundary"));
  return part;
 }
 AudioEnds audioEnds(){
  AudioEnds ends(in->count);
  for(unsigned i=1;i<in->count;i++){
   auto stream=in->streams[i];
   int n=api.avformat_index_get_entries_count(stream);
   if(n<1)continue;
   auto e=api.avformat_index_get_entry(stream,n-1);
   if(!e||e->pos<0)continue;
   auto size=e->flagsAndSize>>2;
   if(!size||size>16384)continue;
   ends[i].resize(size);
   bytes.seekg(e->pos);
   check(bool(bytes.read((char*)ends[i].data(),size)),ncLang::pick("Не удалось проверить стык звука","Could not verify audio alignment"));
  }
  return ends;
 }
 ~Movie(){
  if(p)api.av_packet_free(&p);
  if(out){if(out->io)api.avio_closep(&out->io);api.avformat_free_context(out);}
  if(in)api.avformat_close_input(&in);
 }
 // Keep the preceding keyframe for decoding only. Negative timestamps make the
 // MP4 muxer write an edit list so the visible clip starts at the boundary.
 void tail(const fs::path& target,int first,const AudioEnds& previous){
  check(api.avformat_find_stream_info(in,nullptr)>=0,ncLang::pick("Не удалось проверить дорожки","Could not verify tracks"));
  auto filename=path8(target);
  check(api.avformat_alloc_output_context2(&out,nullptr,"mp4",filename.c_str())>=0&&out,ncLang::pick("Не удалось создать MP4","Could not create MP4"));
  for(unsigned i=0;i<in->count;++i){
   auto a=in->streams[i],b=api.avformat_new_stream(out,nullptr);
   check(b&&api.avcodec_parameters_copy(b->codec,a->codec)>=0,ncLang::pick("Ошибка копирования дорожек","Could not copy tracks"));
   b->tb=a->tb;b->disposition=a->disposition;
  }
  int64_t cut=at(first).time;
  check(api.av_seek_frame(in,0,cut,1)>=0,ncLang::pick("Не найдена граница повтора","Replay boundary not found"));
  check(api.avio_open(&out->io,filename.c_str(),2)>=0&&api.avformat_write_header(out,nullptr)>=0,ncLang::pick("Не удалось записать MP4","Could not write MP4"));
  p=api.av_packet_alloc();check(p,ncLang::pick("Нет памяти для MP4","Low memory for MP4"));
  int status=0,videoCount=0;
  bool seen[7]={};
  int64_t shift[7]={};
  while((status=api.av_read_frame(in,p))>=0){
   check(unsigned(p->index)<in->count,ncLang::pick("Неверная дорожка","Invalid track"));
   auto from=in->streams[p->index]->tb,to=out->streams[p->index]->tb;
   auto offset=std::llround(double(cut)*video->tb.n*from.d/(double(video->tb.d)*from.n));
   p->pts-=offset;p->dts-=offset;p->pos=-1;
   if(p->index&&p->pts+p->duration<=0){api.av_packet_unref(p);continue;}
   if(p->index==0)++videoCount;
   else{
    // AAC packets straddle a video cut. Keep an overlapping packet only
    // when the previous clip didn't already contain it, independently per track.
    unsigned i=unsigned(p->index);
    if(!seen[i]){
     if(p->pts<0&&i<previous.size()&&p->size>0&&size_t(p->size)==previous[i].size()&&
         std::equal(previous[i].begin(),previous[i].end(),p->data)){
      api.av_packet_unref(p);continue;
     }
     if(std::abs(p->pts)<=p->duration)shift[i]=p->pts;
     seen[i]=true;
    }
    p->pts-=shift[i];p->dts-=shift[i];
   }
   api.av_packet_rescale_ts(p,from,to);
   check(api.av_interleaved_write_frame(out,p)>=0,ncLang::pick("Ошибка записи повтора","Replay write error"));
  }
  check(status==-541478725&&videoCount>=frames-first,ncLang::pick("Не удалось прочитать все кадры повтора","Could not read all replay frames"));
  check(api.av_write_trailer(out)>=0&&api.avio_closep(&out->io)>=0,ncLang::pick("Ошибка завершения MP4","Could not finalize MP4"));
 }
};

// mvhd may be zero for fragmented recordings, or include a trailing AAC
// packet. Read the actual video timeline without opening a decoder.
inline double videoDuration(const fs::path&path,double fallback){
 try{
  Movie file;
  if(file.api.avformat_open_input(&file.in,path8(path).c_str(),nullptr,nullptr)<0||!file.in->count)return fallback;
  auto v=file.in->streams[0];
  if(v->duration<=0)file.api.avformat_find_stream_info(file.in,nullptr);
  if(v->duration>0&&v->tb.d>0&&v->tb.n>0){
   auto length=double(v->duration)*v->tb.n/v->tb.d;
   if(length>0&&length<864000)return length;
  }
 }catch(const std::exception&){}
 return fallback;
}

// Locate the same compressed frames in two snapshots of the rolling buffer.
// This also works when the oldest keyframes have already rolled out.
struct Boundary {
 std::vector<uint32_t> samples;
 std::vector<char> endBytes;
 AudioEnds audio;
 int64_t counter=0;
 void reset(){samples.clear();endBytes.clear();audio.clear();counter=0;}
 int locate(Movie&m,int64_t count){
  int n=int(samples.size());
  if(!n||count-counter>m.frames+90)return 0;
  int wanted=std::clamp<int64_t>(m.frames-(count-counter),0,m.frames);
  int result=0,error=INT_MAX;
  for(int end=std::min(m.frames-1,wanted+90);end>=std::max(1,wanted-90);--end){
   int k=std::min(n,end);
   if(abs(wanted-end)>=error)continue;
   bool same=true;
   for(int j=1;j<=k;++j)if((m.at(end-j).flagsAndSize>>2)!=samples[n-j]){same=false;break;}
   if(same&&endBytes==m.packetEnd(end-1)){result=end;error=abs(wanted-end);}
  }
  check(result||wanted<=4,ncLang::pick("Не найдена граница предыдущего клипа.","Previous clip boundary not found."));
  return result;
 }
 void read(Movie&m,int64_t count){
  reset();counter=count;endBytes=m.packetEnd(m.frames-1);audio=m.audioEnds();
  for(int j=std::max(0,m.frames-32);j<m.frames;j++)samples.push_back(m.at(j).flagsAndSize>>2);
 }
};
inline Media finish(const fs::path&fresh,Media original,Boundary&last,int64_t frames,int span=0){
 const auto tmp=fresh.wstring()+L".neoclip-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".part";
 Boundary next;int first=0;double seconds=0;
 bool own=false;
 try{
  {
   Movie m;m.open(fresh);
   original.seconds=double(m.video->duration)*m.video->tb.n/m.video->tb.d;
   first=last.locate(m,frames);
   if(span>0){
    int64_t threshold=m.video->duration-std::llround(double(span)*m.video->tb.d/m.video->tb.n);
    int lo=0,hi=m.frames-1;
    while(lo<hi){int mid=(lo+hi)/2;if(m.at(mid).time<threshold)lo=mid+1;else hi=mid;}
    first=std::max(lo,first);
   }
   next.read(m,frames);
   if(!first){last=std::move(next);return original;}
   seconds=double(m.video->duration-m.at(first).time)*m.video->tb.n/m.video->tb.d;
   HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
   check(file!=INVALID_HANDLE_VALUE,ncLang::pick("Не удалось создать временный файл повтора","Could not create temporary replay file"));
   CloseHandle(file);own=true;
   m.tail(tmp,first,last.audio);
  }
  auto info=verifyMp4(tmp,original.audio);
  info.seconds=videoDuration(tmp,info.seconds);
  check(info.seconds>0&&std::abs(info.seconds-seconds)<.15,ncLang::pick("Ошибка проверки длины повтора","Could not verify replay length"));
  check(MoveFileExW(tmp.c_str(),fresh.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH),ncLang::pick("Не удалось завершить сохранение повтора","Could not finish saving replay"));
  last=std::move(next);return info;
 }catch(...){if(own)DeleteFileW(tmp.c_str());throw;}
}
}
