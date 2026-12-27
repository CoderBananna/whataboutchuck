// PNG loading stays outside the emulation path. Flight Deck, GPL-2.0-or-later.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincodec.h>
#include <filesystem>
#include <vector>
#include <cstdint>
#include <string>
namespace {
template<class T> struct Ref {
 T* p=nullptr;
 ~Ref(){if(p)p->Release();}
 T* operator->(){return p;}
};
struct Imaging {
 HRESULT init;
 Ref<IWICImagingFactory> factory;
 Imaging():init(CoInitializeEx(nullptr,COINIT_MULTITHREADED)){
  CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory.p));
 }
 ~Imaging(){
  if(factory.p){factory.p->Release();factory.p=nullptr;}
  if(SUCCEEDED(init))CoUninitialize();
 }
};
}
// Destination is straight alpha, packed AARRGGBB.
bool readPanelImage(const std::string& layer,const std::string& id,std::vector<uint32_t>& values,int width,int height){
 static Imaging wic;
 if(!wic.factory.p)return false;
 wchar_t path[32768];auto len=GetModuleFileNameW(nullptr,path,32768);
 if(!len||len>=32768)return false;
 namespace fs=std::filesystem;
 auto root=fs::path(path).parent_path().parent_path();
 for(auto base:{fs::current_path().parent_path()/"ArtOverrides",root/"Art"}){
  auto file=base/layer/(id+".png");
  Ref<IWICBitmapDecoder> decoder; Ref<IWICBitmapFrameDecode> frame;Ref<IWICBitmapScaler> scaler;
  Ref<IWICFormatConverter> conv;
  if(FAILED(wic.factory->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder.p)))continue;
  UINT x=0,y=0;
  if(FAILED(decoder->GetFrame(0,&frame.p))||FAILED(frame->GetSize(&x,&y))||x<32||y<32||x>8192||y>8192)continue;
  IWICBitmapSource *src=frame.p;
  if(x!=unsigned(width)||y!=unsigned(height)){
   if(FAILED(wic.factory->CreateBitmapScaler(&scaler.p))||FAILED(scaler->Initialize(src,width,height,WICBitmapInterpolationModeFant)))continue;
   src=scaler.p;
  }
  if(FAILED(wic.factory->CreateFormatConverter(&conv.p))||FAILED(conv->Initialize(src,GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))continue;
  values.resize(width*height);
  if(SUCCEEDED(conv->CopyPixels(nullptr,4*width,4*width*height,(BYTE*)values.data())))return true;
  values.clear();
 }
 return false;
}
