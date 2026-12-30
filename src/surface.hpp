#pragma once
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <unordered_map>
#include <map>
#include <tuple>
using Microsoft::WRL::ComPtr;
inline double preciseMs(){return duration<double,std::milli>(steady_clock::now().time_since_epoch()).count();}
struct Surface {
 ComPtr<ID2D1Factory> factory;
 ComPtr<IDWriteFactory> write;
 ComPtr<ID2D1HwndRenderTarget> windowTarget;
 ComPtr<ID2D1RenderTarget> rt;
 ComPtr<ID2D1SolidColorBrush> brush;
 ComPtr<IDWriteInlineObject> ellipsis;
 ComPtr<ID2D1PathGeometry> studioMark;
 ComPtr<ID2D1LinearGradientBrush> wordBrush;
 DWORD wordAccent=0;
 ComPtr<ID2D1StrokeStyle> round;
 std::map<int,ComPtr<IDWriteTextFormat>> fonts;
 std::map<std::tuple<int,int,wstring>,ComPtr<IDWriteTextLayout>> labels;
 struct Texture {std::weak_ptr<std::vector<unsigned char>> pixels;ComPtr<ID2D1Bitmap> image;};
 std::map<const void*,Texture> textures;
 // Brushes belong to this render target. Change geometry and opacity without
 // allocating another gradient on every hover frame or VU update.
 std::unordered_map<unsigned long long,ComPtr<ID2D1LinearGradientBrush>> gradients;
 std::unordered_map<DWORD,ComPtr<ID2D1RadialGradientBrush>> halos;
 void discard(){wordBrush.Reset();gradients.clear();halos.clear();textures.clear();brush.Reset();rt.Reset();windowTarget.Reset();}
 bool start(HWND window,int w,int h,IWICBitmap*bitmap=nullptr){
  if(!factory&&FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf())))return false;
  if(!write&&FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(write.GetAddressOf()))))return false;
  if(!round)factory->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND,D2D1_CAP_STYLE_ROUND,D2D1_CAP_STYLE_ROUND,D2D1_LINE_JOIN_ROUND),nullptr,0,round.GetAddressOf());
  auto size=D2D1::SizeU(w,h);
  if(!rt){
   auto prop=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
   if(bitmap){
    if(FAILED(factory->CreateWicBitmapRenderTarget(bitmap,prop,rt.GetAddressOf())))return false;
   }else{
    if(FAILED(factory->CreateHwndRenderTarget(prop,D2D1::HwndRenderTargetProperties(window,size,D2D1_PRESENT_OPTIONS_IMMEDIATELY),windowTarget.GetAddressOf())))return false;
    rt=windowTarget;
   }
   if(FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(0),brush.GetAddressOf()))){discard();return false;}
   rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
  }else if(rt->GetPixelSize().width!=UINT(w)||rt->GetPixelSize().height!=UINT(h)){
   if(!windowTarget||FAILED(windowTarget->Resize(&size))){discard();return false;}
  }
  if(labels.size()>420)labels.clear();
  if(gradients.size()>160)gradients.clear();
  if(halos.size()>48)halos.clear();
  std::erase_if(textures,[](auto&it){return it.second.pixels.expired();});
  rt->BeginDraw();rt->SetTransform(D2D1::Matrix3x2F::Identity());return true;
 }
 bool end(){if(SUCCEEDED(rt->EndDraw()))return true;discard();return false;}
 D2D1_COLOR_F color(DWORD c){return D2D1::ColorF(c&0xffffff,(c>>24)/255.f);}
 ID2D1SolidColorBrush* ink(DWORD c){brush->SetColor(color(c));return brush.Get();}
 void txt(const wstring &s,float x,float y,float w,float h,float size,DWORD c,int align,bool strong,const wchar_t*family,bool wrap=false,ID2D1Brush*fill=nullptr){
  if(s.empty()||w<=0||h<=0)return;
  bool signature=family&&!wcscmp(family,L"Arial Black");
  int key=int(signature)*1000000+int(size*10)*100+align*10+int(strong)+int(family!=nullptr)*2+int(wrap)*4;
  auto &font=fonts[key];
  if(!font){
   if(FAILED(write->CreateTextFormat(family?family:L"Segoe UI",nullptr,strong?(size>=28?DWRITE_FONT_WEIGHT_BOLD:DWRITE_FONT_WEIGHT_SEMI_BOLD):DWRITE_FONT_WEIGHT_NORMAL,signature?DWRITE_FONT_STYLE_ITALIC:DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"ru-RU",font.GetAddressOf())))return;
   font->SetWordWrapping(wrap?DWRITE_WORD_WRAPPING_WRAP:DWRITE_WORD_WRAPPING_NO_WRAP);font->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
   font->SetTextAlignment(align==1?DWRITE_TEXT_ALIGNMENT_CENTER:align==2?DWRITE_TEXT_ALIGNMENT_TRAILING:DWRITE_TEXT_ALIGNMENT_LEADING);
   if(!ellipsis)write->CreateEllipsisTrimmingSign(font.Get(),ellipsis.GetAddressOf());
   DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_CHARACTER,0,0};font->SetTrimming(&trim,ellipsis.Get());
  }
  auto &layout=labels[{key,int(w+.5f)*4096+int(h+.5f),s}];
  if(!layout&&FAILED(write->CreateTextLayout(s.data(),UINT(s.size()),font.Get(),w,h,layout.GetAddressOf())))return;
  rt->DrawTextLayout({x,y},layout.Get(),fill?fill:ink(c),D2D1_DRAW_TEXT_OPTIONS_CLIP);
 }
 void fade(float x,float y,float w,float h,float r,DWORD a,DWORD b,float degrees){
  float t=degrees*.017453293f,u=cosf(t),v=sinf(t),length=(std::abs(w*u)+std::abs(h*v))*.5f;
  float cx=x+w*.5f,cy=y+h*.5f;
  auto &gradient=gradients[(uint64_t(a)<<32)|b];
  D2D1_POINT_2F start{cx-u*length,cy-v*length},end{cx+u*length,cy+v*length};
  if(!gradient){
   D2D1_GRADIENT_STOP stops[]={{0,color(a)},{1,color(b)}};
   ComPtr<ID2D1GradientStopCollection> collection;
   if(FAILED(rt->CreateGradientStopCollection(stops,2,collection.GetAddressOf())))return;
   if(FAILED(rt->CreateLinearGradientBrush({start,end},collection.Get(),gradient.GetAddressOf())))return;
  }else{gradient->SetStartPoint(start);gradient->SetEndPoint(end);}
  rt->FillRoundedRectangle({{x,y,x+w,y+h},r,r},gradient.Get());
 }
 void halo(float x,float y,float rx,float ry,DWORD ink,float strength){
  ink|=0xff000000;auto &brush=halos[ink];
  if(!brush){
   auto base=color(ink);auto c=[&](float a){auto v=base;v.a=a;return v;};
   D2D1_GRADIENT_STOP stops[]={{0,base},{.38f,c(.57f)},{.72f,c(.13f)},{1,c(0)}};
   ComPtr<ID2D1GradientStopCollection> collection;
   if(FAILED(rt->CreateGradientStopCollection(stops,4,collection.GetAddressOf())))return;
   if(FAILED(rt->CreateRadialGradientBrush({{x,y},{0,0},rx,ry},collection.Get(),brush.GetAddressOf())))return;
  }else{brush->SetCenter({x,y});brush->SetRadiusX(rx);brush->SetRadiusY(ry);}
  brush->SetOpacity(strength);rt->FillEllipse({{x,y},rx,ry},brush.Get());
 }
 void arc(float x,float y,float r,float a,float sweep,DWORD c,float t){
  if(sweep>=359.8f){rt->DrawEllipse({{x,y},r,r},ink(c),t);return;}
  auto point=[&](float k){return D2D1::Point2F(x+r*cosf(k*.017453293f),y+r*sinf(k*.017453293f));};
  ComPtr<ID2D1PathGeometry> path;ComPtr<ID2D1GeometrySink> sink;
  if(FAILED(factory->CreatePathGeometry(path.GetAddressOf()))||FAILED(path->Open(sink.GetAddressOf())))return;
  sink->BeginFigure(point(a),D2D1_FIGURE_BEGIN_HOLLOW);
  sink->AddArc({point(a+sweep),{r,r},0,D2D1_SWEEP_DIRECTION_CLOCKWISE,sweep>180?D2D1_ARC_SIZE_LARGE:D2D1_ARC_SIZE_SMALL});
  sink->EndFigure(D2D1_FIGURE_END_OPEN);sink->Close();rt->DrawGeometry(path.Get(),ink(c),t,round.Get());
 }
 void image(const std::shared_ptr<std::vector<unsigned char>>&pixels,int w,int h,float x,float y,float dw,float dh,float left=0,float top=0,float fractionX=1,float fractionY=1,bool alpha=false,float alphaScale=1.f){
  auto &tex=textures[pixels.get()];
  if(!tex.image||tex.pixels.lock()!=pixels){
   tex.pixels=pixels;
   auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,alpha?D2D1_ALPHA_MODE_PREMULTIPLIED:D2D1_ALPHA_MODE_IGNORE));
   if(FAILED(rt->CreateBitmap({UINT(w),UINT(h)},pixels->data(),w*4,props,tex.image.ReleaseAndGetAddressOf())))return;
  }
  rt->DrawBitmap(tex.image.Get(),{x,y,x+dw,y+dh},alphaScale,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,{w*left,h*top,w*(left+fractionX),h*(top+fractionY)});
 }
};
