#include "language.hpp"
#pragma once
#include "studio.hpp"
#include <condition_variable>
#include <deque>
#include <set>
namespace studio{
struct Result{
 Shot frame;
 bool editor=false,done=false;
 int saved=0,profile=0;std::vector<fs::path> outputs;
 fs::path file,source;
 wstring error;
};
class Library {
 struct Task {fs::path path;double second;bool editor;};
 std::mutex lock;
 std::condition_variable wake;
 bool quitting=false;
 std::thread thread;
 std::deque<Task> frames;
 std::deque<Result> finished;
 std::vector<Plan> batch;
 std::atomic<unsigned> generation{0};
 void run(){
  SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
  for(;;){
   std::unique_lock guard(lock);
   wake.wait(guard,[this]{return quitting||!batch.empty()||!frames.empty();});
   if(quitting)return;
   Result r;
   if(!batch.empty()){
    auto work=std::move(batch);batch.clear();guard.unlock();
    r.done=true;r.source=work.front().source;r.profile=work.front().profile;
    for(auto &plan:work){
     feedback.progress=0;
     try{
      if(feedback.cancel)throw std::runtime_error(ncLang::pick("Экспорт отменён","Export canceled"));
      r.file=save(plan,feedback);r.outputs.push_back(r.file);r.saved++;completed++;
     }catch(const std::exception&e){r.error=wide(e.what());break;}
    }
    guard.lock();busy=false;
   }else{
    auto t=frames.front();frames.pop_front();unsigned request=generation.load();guard.unlock();
    r.editor=t.editor;r.frame=preview(t.path,t.editor?std::max(0.,t.second):t.second,t.editor?896:352,
        t.editor?&generation:nullptr,request);
    guard.lock();
    if(t.editor&&request!=generation.load())continue;
   }
   finished.push_back(std::move(r));
  }
 }
 void start(){if(!thread.joinable())thread=std::thread([this]{run();});}
public:
 Feedback feedback;
 std::atomic<bool> busy{false};
 std::atomic<int> completed{0};
 int total=0;
 int percent(){return total?std::min(100,(completed*100+feedback.progress)/total):0;}
 void request(const fs::path&path,double when=-1,bool editor=false){
  std::lock_guard guard(lock);start();
  if(editor){generation++;std::erase_if(frames,[](auto&v){return v.editor;});frames.push_front({path,when,true});}
  else{
   for(auto&t:frames)if(t.path==path&&!t.editor)return;
   frames.push_back({path,when,false});
  }
  wake.notify_one();
 }
 void reset(){std::lock_guard guard(lock);std::erase_if(frames,[](auto&v){return !v.editor||v.second>=0;});}
 void submit(std::vector<Plan> jobs){
  std::lock_guard guard(lock);if(busy||jobs.empty())return;
  start();batch=std::move(jobs);total=int(batch.size());completed=0;
  feedback.progress=0;feedback.cancel=false;busy=true;wake.notify_one();
 }
 std::deque<Result> take(){
  std::lock_guard guard(lock);std::deque<Result> r;r.swap(finished);return r;
 }
 void close(){
  {std::lock_guard guard(lock);quitting=true;feedback.cancel=true;wake.notify_one();}
  if(thread.joinable())thread.join();
 }
 ~Library(){close();}
};
}
