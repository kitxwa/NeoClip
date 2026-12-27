#include "../src/recycle.hpp"
int main(){
 OleInitialize(nullptr);
 auto root=(home()/L"../../../build/test").lexically_normal()/("trash-test-"+std::to_string(GetTickCount64()));
 if(!fs::create_directories(root))return 1;
 auto file=root/L"Clip_fixture.mp4";
 std::ofstream(file)<<"only disposable test bytes";
 bool ok=recycle::send(file);
 std::cout<<"Recycled "<<ok<<" exists="<<fs::exists(file)<<" folder="<<recycle::send(root)<<std::endl;
 OleUninitialize();return ok?0:2;
}