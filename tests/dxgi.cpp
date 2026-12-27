#include <windows.h>
#include <dxgi1_2.h>
#include <d3d11.h>
#include <cstdio>
int main(){
 ID3D11Device*d=nullptr;IDXGIDevice*g=nullptr;IDXGIAdapter*a=nullptr;
 if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d,nullptr,nullptr)))return 1;
 d->QueryInterface(IID_PPV_ARGS(&g));g->GetAdapter(&a);
 for(int i=0;;i++){
  IDXGIOutput*out=nullptr;if(FAILED(a->EnumOutputs(i,&out)))break;
  IDXGIOutput1*o=nullptr;out->QueryInterface(IID_PPV_ARGS(&o));
  IDXGIOutputDuplication*dup=nullptr;HRESULT h=o->DuplicateOutput(d,&dup);
  printf("Display %d, DuplicateOutput 0x%08lx\n",i,h);
  if(dup)dup->Release();
  o->Release();out->Release();
 }
 g->Release();a->Release();d->Release();
}
