// Flight Deck 3D graphics. GPL-2.0-or-later.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <memory>
#include <mutex>
#include <thread>
#include <array>
#include <chrono>
#include <atomic>
#include <dxgi1_3.h>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include "visor.h"
#include "headset.h"
#include "hudspace.h"
#include "groundart.h"
#include "flight.fx.h"
namespace visor {
using Microsoft::WRL::ComPtr;
using vc::Point;
using headset::Eye;
using U=uint32_t;
using Colour=std::vector<U>;
struct Vertex{float x,y,z,u,v;U rgba;float tex;float dx=0,dy=0,dz=0;};
using Verts=std::vector<Vertex>;
struct Mesh {
 Mesh()=default;
 Verts triangles,lines,glass;
 int revision=-1;
 explicit Mesh(const std::vector<vc::Face>& src,int rev,int skinSlot=0,size_t begin=0,size_t end=SIZE_MAX,const std::vector<Point>* displacements=nullptr,bool cabin=false):revision(rev){
  end=std::min(src.size(),end);begin=std::min(begin,end);
  triangles.reserve((end-begin)*6);lines.reserve(256);
  for(size_t q=begin;q<end;q++){
   auto& f=src[q];
   auto& p=f.points;
   if(p.size()<2||f.alpha<1)continue;
   U c=f.rgb;
   U rgba=((c&255)<<16)|(c&0xff00)|((c>>16)&255)|(U(f.alpha)<<24);
   const bool wake=displacements&&f.wakeSource&&f.wakeSource<=displacements->size();
   auto v=[&](size_t i){
    auto& a=p[i]; float u=a.u/320.f,t=a.v/200.f;
    if(f.texture==4||(f.texture>=10&&f.texture<30)){
     int index=f.texture==4?skinSlot:f.texture-10;
     u=(std::clamp(u,.001f,.999f)+float(index%vc::skinCols))/vc::skinCols;
     t=(std::clamp(t,.001f,.999f)+float(index/vc::skinCols))/vc::skinRows;
    }
    Point d=displacements?(*displacements)[q]:Point{};
    if(wake){
     const auto& source=(*displacements)[f.wakeSource-1];
     float blend=(i<2?f.wakeFront:f.wakeBack)*(1.f/255.f);
     d={source.x*blend,source.y*blend,source.z*blend};
    }
    // Use the very same combiner polygons, including both bevelled
    // Phantom pieces. No rectangle estimated from eye position.
    bool optic=cabin&&f.texture==0&&((f.alpha==21&&f.rgb==0x99f5ec)||
       ((f.alpha==14||f.alpha==20)&&(f.rgb==0xa8e8e4||f.rgb==0x9ee6e3)));
    return Vertex{a.x,a.y,a.z,u,t,rgba,optic?34.f:float(f.texture),d.x,d.y,d.z};
   };
   if(p.size()==2){lines.push_back(v(0));lines.push_back(v(1));}
   else{
    // In the guidance mesh, use the two triangle batches to separate
    // targeting strokes from labels. Both batches still use vertex alpha.
    const bool designation=f.texture==31||f.texture==32;
    auto &buf=f.alpha<255&&!designation?glass:triangles;
    for(size_t i=2;i<p.size();i++){
     buf.push_back(v(0));buf.push_back(v(i-1));buf.push_back(v(i));
    }
   }
  }
 }
};
// Keep puffs in map coordinates across DOS cloud-slot recycling. Blend both
// the outgoing and arriving bank. A missing object for one scan is harmless.
struct Bank {
 float mist=0;
 struct Puff{Point p;float radius,weight;bool found;};
 std::vector<Puff> live;
 double last=0;
 std::shared_ptr<Mesh> draw(const vc::Scene& g){
  using namespace std::chrono;
  auto t=duration<double>(steady_clock::now().time_since_epoch()).count();
  const float dt=std::clamp(float(t-last),.001f,.12f);
  bool initial=t-last>.6;last=t;
  mist=0;if(initial||!g.cloudSwitch)live.clear();
  if(!g.cloudSwitch)return nullptr;
  auto dot=[](Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;};
  auto diff=[](Point a,Point b){return Point{a.x-b.x,a.y-b.y,a.z-b.z};};
  for(auto& c:live)c.found=false;
  for(auto &c:g.clouds){
   const Point p{g.east+dot(c.centre,g.eastDir),g.height+dot(c.centre,g.up),g.north+dot(c.centre,g.northDir)};
   float best=std::max(100.f,c.radius*c.radius*.06f);
   Puff* match=nullptr;
   for(auto& q:live)if(!q.found&&std::abs(c.radius-q.radius)<1.f){
    Point d=diff(p,q.p);float size=dot(d,d);
    if(size<best){match=&q;best=size;}
   }
   if(match){match->found=true;match->p=p;}
   else if(live.size()<192)live.push_back({p,c.radius,initial?1.f:0.f,true});
  }
  for(auto& c:live)c.weight=std::clamp(c.weight+(c.found?dt:-dt)*1.15f,0.f,1.f);
  live.erase(std::remove_if(live.begin(),live.end(),[](const Puff& c){return c.weight==0;}),live.end());
  auto m=std::make_shared<Mesh>();auto& b=m->glass;b.reserve(live.size()*6);
  for(auto& c:live){
   Point p=diff(c.p,{g.east,g.height,g.north});
   float d=std::sqrt(dot(p,p)),h=std::hypot(p.x,p.z),r=std::max(1.f,c.radius*1.40f);
   mist=std::max(mist,.59f*c.weight*std::clamp(1.04f-d/r,0.f,1.f));
   if(d<.001f)continue;
   Point side=h>.01f?Point{p.z/h,0,-p.x/h}:Point{1,0,0};
   Point up={p.y*side.z/d,(p.z*side.x-p.x*side.z)/d,-p.y*side.x/d};
   // Reduce opacity smoothly at the crossing rather than clipping a
   // full-size billboard in front of the pilot. Mist covers the interior.
   float opacity=c.weight*std::clamp((d/r-.07f)*1.5f,0.f,1.f);
   auto v=[&](float x,float y){
    return Vertex{c.p.x+r*(x*side.x+y*up.x),c.p.y+r*y*up.y,c.p.z+r*(x*side.z+y*up.z),
      x,y,0xffffffu|(U(165*opacity)<<24),5};
   };
   b.insert(b.end(),{v(-1,-1),v(1,-1),v(1,1),v(-1,-1),v(1,1),v(-1,1)});
  }
  return m;
 }
};
#include "motion.inc"
// Use DOS object slot + model to associate centres across samples. New
// objects appear immediately, and a missing slot disappears on this tick.
// Apply translation to the complete model in the vertex shader. Articulation,
// attitude, colours and hits stay with the current authoritative sample.
struct Tracks{
 struct Entry{unsigned key;Point current,offset,displacement;};
 std::shared_ptr<Mesh> guides(const Frame& f,int serial){
  if(!f.guideTracks||f.guideTracks->empty())return std::make_shared<Mesh>(*f.guidance,serial);
  std::vector<Point> delta(f.guidance->size());
  for(const auto& t:*f.guideTracks)for(const auto& e:old)if(e.key==t.id){
   for(unsigned i=t.first;i<t.end&&i<delta.size();i++)delta[i]=e.displacement;
   break;
  }
  return std::make_shared<Mesh>(*f.guidance,serial,0,0,SIZE_MAX,&delta);
 }
 std::vector<Entry> old;
 double start=0,span=0;
 std::shared_ptr<Mesh> sample(const vc::Scene& a,const Motion& motion,bool cut,double t){
  float left=span>0?std::clamp(float(1-(t-start)/span),0.f,1.f):0;
  std::vector<Entry> fresh;
  std::vector<Point> shifts(a.faces.size());
  for(auto& track:a.tracks){
   Point b=track.centre,delta{};
   // The first sample has no preceding missile. Start at the wing even
   // while the camera is blending between two fast-moving positions.
   if(track.onRail&&!cut&&motion.span>0)
    delta={motion.from.x-motion.to.x,motion.from.y-motion.to.y,motion.from.z-motion.to.z};
   if(!cut&&t-start<.18)for(auto& prev:old)if(prev.key==track.id){
    auto q=prev.current,v=prev.offset;
    delta={q.x-b.x+left*v.x,q.y-b.y+left*v.y,q.z-b.z+left*v.z};
    if(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z>230.f*230.f)delta={};
    break;
   }
 
   auto axis=[&](float x,float y,float z){return delta.x*x+delta.y*y+delta.z*z;};
   auto e=a.eastDir,u=a.up,n=a.northDir;
   Point q{axis(e.x,u.x,n.x),axis(e.y,u.y,n.y),axis(e.z,u.z,n.z)};
   fresh.push_back({track.id,b,delta,q});
   for(unsigned k=track.first;k<track.end&&k<shifts.size();k++)shifts[k]=q;
  }
  old.swap(fresh);start=t;span=std::clamp(motion.period+.008,.024,.083);
  return std::make_shared<Mesh>(a.faces,a.serial,0,0,SIZE_MAX,&shifts);
 }
};
struct Stamp {vc::Shadow shadow;Point offset;};
struct Packet {
 std::vector<Stamp> shadows;
 std::shared_ptr<const Colour> shadowMap;
 double trafficTime=0,trafficSpan=0;
 int capture=0;
 float blackout=0,redout=0,peripheral=0;int roomSet=0;
 bool glareEnabled=false,sun=false,referenceGrid=false,blendHorizon=true;
 bool samePanel=false;
 Pose desktopPose{},snap{};Motion motion{};bool defer=false;
 std::shared_ptr<const Mesh> moving,seatVapour;
 std::shared_ptr<const Colour> materials,hud;
 std::shared_ptr<const Mesh> land,air,cabin,weather;
 bool room=false;float fade=0,haze=0;bool worldFixed=false;int tick=0;
 std::shared_ptr<const Colour> panel,photo,skin;
 Point normal,eastDir,northDir;
 float height=0,east=0,north=0;
 float fx=256,fy=222.56f,cx=159.5f,cy=67.5f;
 bool sight=false,ring=false;float pipX=0,pipY=0;
 std::shared_ptr<const Mesh> guidance,readout,windows,rays;
 U sightColour=0xffff55; float barX=0,barY=0;
 std::shared_ptr<const Colour> cards;
 int w=1280,h=800;
};
static bool requested=false,launched=false,disabled=false;
static std::shared_ptr<const Packet> current;
static void require(HRESULT hr,const char* what){
 if(FAILED(hr)){
  char msg[200];std::snprintf(msg,sizeof msg,"%s (0x%08x)",what,unsigned(hr));throw std::runtime_error(msg);
 }
}
struct Four {float x,y,z,w;};
struct Uniforms {Four right,up,forward,eye,lens,ground,east,north,screen,setup,fx,aim,ink,sceneLens,limits,effects;Four origins[32],masks[32],solar;};
static Four point(Point p,float w=0){return {p.x,p.y,p.z,w};}
static Eye view(float x,float y,float z,float yaw,float pitch,float a,float b,float cx,float cy){
 Eye eye{};
 eye.origin={x,y,z};
 float c=std::cos(yaw),s=std::sin(yaw),t=std::sin(pitch),r=std::cos(pitch);
 eye.right={c,0,-s};eye.up={-t*s,r,-t*c};eye.forward={s*r,t,c*r};
 eye.leftTan=-cx/a;eye.rightTan=(320-cx)/a;eye.upTan=cy/b;eye.downTan=(cy-200)/b;
 return eye;
}
struct Render {
 ComPtr<ID3D11Device> device;
 ComPtr<ID3D11DeviceContext> ctx;
 ComPtr<ID3D11VertexShader> vs,sky;
 ComPtr<ID3D11GeometryShader> stroke;
 ComPtr<ID3D11PixelShader> ps,skyp,blit,terrain;
 ComPtr<ID3D11InputLayout> layout;
 ComPtr<ID3D11SamplerState> sampler,groundSampler;
 ComPtr<ID3D11ShaderResourceView> surfaces;
 ComPtr<ID3D11BlendState> blend;
 ComPtr<ID3D11RasterizerState> raster;
 ComPtr<ID3D11DepthStencilState> solid,alpha,noDepth;
 ComPtr<ID3D11Buffer> constant;
 ComPtr<ID3D11Texture2D> buffer,depth,readback,resolved;
 ComPtr<ID3D11RenderTargetView> rtv;
 ComPtr<ID3D11DepthStencilView> dsv;
 struct GPU {
  ComPtr<ID3D11Buffer> v[3];
  UINT cap[3]{},n[3]{};
  std::shared_ptr<const Mesh> loaded;
 } meshes[10];
 struct Image {
  ComPtr<ID3D11Texture2D> tex;
  ComPtr<ID3D11ShaderResourceView> view;
  int w=0,h=0;
  std::shared_ptr<const Colour> loaded;
 } images[6];
 int width=0,height=0;
 unsigned ms=0;
 DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
 ComPtr<ID3DBlob> compile(const char* fn,const char* profile){
  ComPtr<ID3DBlob> code,err;
  HRESULT hr=D3DCompile(flightShader,strlen(flightShader),"Flight Deck",nullptr,nullptr,fn,profile,
                       D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&err);
  if(FAILED(hr)&&err)throw std::runtime_error((const char*)err->GetBufferPointer());
  require(hr,fn);return code;
 }
 void open(ID3D11Device *from=nullptr){
  if(from){device=from;device->GetImmediateContext(&ctx);}
  else{
   D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
   HRESULT hr=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&level,1,D3D11_SDK_VERSION,&device,nullptr,&ctx);
   if(FAILED(hr))require(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,&level,1,D3D11_SDK_VERSION,&device,nullptr,&ctx),"D3D11 device");
  }
  auto v=compile("planeVS","vs_5_0");
  require(device->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs),"model shader");
  D3D11_INPUT_ELEMENT_DESC desc[]={
   {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
   {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
   {"COLOR",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,20,D3D11_INPUT_PER_VERTEX_DATA,0},
   {"TYPE",0,DXGI_FORMAT_R32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
   {"DELTA",0,DXGI_FORMAT_R32G32B32_FLOAT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0}};
  require(device->CreateInputLayout(desc,5,v->GetBufferPointer(),v->GetBufferSize(),&layout),"vertex schema");
  auto a=compile("skyVS","vs_5_0");
  require(device->CreateVertexShader(a->GetBufferPointer(),a->GetBufferSize(),nullptr,&sky),"screen shader");
  auto g=compile("lineGS","gs_5_0");
  require(device->CreateGeometryShader(g->GetBufferPointer(),g->GetBufferSize(),nullptr,&stroke),"line shader");
  auto pixel=[&](const char* n,ComPtr<ID3D11PixelShader>& shader){
   auto p=compile(n,"ps_5_0");require(device->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&shader),n);
  };
  pixel("material",ps);pixel("terrainPS",terrain);pixel("skyPS",skyp);pixel("blitPS",blit);
  D3D11_BUFFER_DESC b={};b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;b.ByteWidth=sizeof(Uniforms);
  require(device->CreateBuffer(&b,nullptr,&constant),"eye buffer");
  D3D11_SAMPLER_DESC s={};
  s.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
  s.ComparisonFunc=D3D11_COMPARISON_ALWAYS;s.MaxLOD=12;s.MaxAnisotropy=1;
  require(device->CreateSamplerState(&s,&sampler),"sampler");
  if(scenery::enabled){
   s.Filter=D3D11_FILTER_ANISOTROPIC;s.MaxAnisotropy=4;
   s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
   require(device->CreateSamplerState(&s,&groundSampler),"ground sampler");
   D3D11_TEXTURE2D_DESC sheet={};
   sheet.Width=sheet.Height=256;sheet.MipLevels=9;sheet.ArraySize=scenery::End-scenery::Deck;
   sheet.SampleDesc.Count=1;sheet.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
   sheet.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
   sheet.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
   ComPtr<ID3D11Texture2D> array;
   require(device->CreateTexture2D(&sheet,nullptr,&array),"ground textures");
   require(device->CreateShaderResourceView(array.Get(),nullptr,&surfaces),"ground texture array");
   std::vector<uint32_t> plate(256*256);
   for(int id=scenery::Deck;id<scenery::End;id++){
    for(int y=0;y<256;y++)for(int x=0;x<256;x++)plate[y*256+x]=scenery::texel(id,x,y);
    ctx->UpdateSubresource(array.Get(),(id-scenery::Deck)*sheet.MipLevels,nullptr,plate.data(),1024,0);
   }
   ctx->GenerateMips(surfaces.Get());
  }
  D3D11_RASTERIZER_DESC r={};r.FillMode=D3D11_FILL_SOLID;r.CullMode=D3D11_CULL_NONE;r.DepthClipEnable=TRUE;r.MultisampleEnable=TRUE;
  require(device->CreateRasterizerState(&r,&raster),"rasteriser");
  D3D11_DEPTH_STENCIL_DESC d={};d.DepthEnable=TRUE;d.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;d.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
  require(device->CreateDepthStencilState(&d,&solid),"depth state");
  d.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
  require(device->CreateDepthStencilState(&d,&alpha),"translucent state");
  d.DepthEnable=FALSE;require(device->CreateDepthStencilState(&d,&noDepth),"background state");
  D3D11_BLEND_DESC bd={};auto& out=bd.RenderTarget[0];out.BlendEnable=TRUE;
  out.SrcBlend=D3D11_BLEND_SRC_ALPHA;out.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;out.BlendOp=D3D11_BLEND_OP_ADD;
  out.SrcBlendAlpha=D3D11_BLEND_ONE;out.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;out.BlendOpAlpha=D3D11_BLEND_OP_ADD;
  out.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
  require(device->CreateBlendState(&bd,&blend),"blend state");
 }
 struct Alternate {
  int w=0,h=0;unsigned samples=0;DXGI_FORMAT fmt=DXGI_FORMAT_UNKNOWN;
  ComPtr<ID3D11Texture2D> buffer,depth;
  ComPtr<ID3D11RenderTargetView> rtv;
  ComPtr<ID3D11DepthStencilView> dsv;
 } alternate;
 void target(int w,int h,DXGI_FORMAT fmt,bool desktop){
  if(width==w&&height==h&&format==fmt)return;
  // Keep the other eye's surfaces for asymmetric OpenXR swapchains.
  if(!desktop&&width){
   auto& b=alternate;
   std::swap(b.w,width);std::swap(b.h,height);std::swap(b.fmt,format);std::swap(b.samples,ms);
   b.buffer.Swap(buffer);b.depth.Swap(depth);b.rtv.Swap(rtv);b.dsv.Swap(dsv);
   if(width==w&&height==h&&format==fmt)return;
  }
  width=w;height=h;format=fmt;
  ms=1;
  for(unsigned q:{8u,4u,2u}){
   if(q>4)continue;
   UINT a=0,b=0;
   device->CheckMultisampleQualityLevels(format,q,&a);
   device->CheckMultisampleQualityLevels(DXGI_FORMAT_D32_FLOAT,q,&b);
   if(a&&b){ms=q;break;}
  }
  D3D11_TEXTURE2D_DESC d={};d.Width=w;d.Height=h;d.MipLevels=d.ArraySize=1;d.Format=fmt;
  d.SampleDesc.Count=ms;d.BindFlags=D3D11_BIND_RENDER_TARGET;
  require(device->CreateTexture2D(&d,nullptr,&buffer),"colour surface");
  require(device->CreateRenderTargetView(buffer.Get(),nullptr,&rtv),"colour view");
  d.Format=DXGI_FORMAT_D32_FLOAT;d.BindFlags=D3D11_BIND_DEPTH_STENCIL;
  require(device->CreateTexture2D(&d,nullptr,&depth),"depth surface");
  require(device->CreateDepthStencilView(depth.Get(),nullptr,&dsv),"depth view");
  if(desktop){
   d.Format=fmt;d.SampleDesc.Count=1;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
   require(device->CreateTexture2D(&d,nullptr,&resolved),"resolve surface");
   d.BindFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
   require(device->CreateTexture2D(&d,nullptr,&readback),"display surface");
  }
 }
 void upload(GPU& gpu,const std::shared_ptr<const Mesh>& data){
  if(gpu.loaded==data)return;
  gpu.loaded=data;
  if(!data)return;
  const Verts* items[3]={&data->triangles,&data->lines,&data->glass};
  for(int i=0;i<3;i++){
   const auto& list=*items[i];gpu.n[i]=unsigned(list.size());if(!gpu.n[i])continue;
   if(gpu.cap[i]<gpu.n[i]){
    gpu.cap[i]=gpu.n[i]+256;
    D3D11_BUFFER_DESC b={};b.BindFlags=D3D11_BIND_VERTEX_BUFFER;b.ByteWidth=sizeof(Vertex)*gpu.cap[i];
    b.Usage=D3D11_USAGE_DYNAMIC;b.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    require(device->CreateBuffer(&b,nullptr,&gpu.v[i]),"mesh buffer");
   }
   D3D11_MAPPED_SUBRESOURCE mem{};
   require(ctx->Map(gpu.v[i].Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mem),"mesh upload");
   memcpy(mem.pData,list.data(),list.size()*sizeof(Vertex));ctx->Unmap(gpu.v[i].Get(),0);
  }
 }
 void texture(Image& img,const std::shared_ptr<const Colour>& pixels,int w,int h){
  if(!pixels || img.loaded==pixels)return;
  if(img.w!=w||img.h!=h){
   D3D11_TEXTURE2D_DESC d={};d.Width=w;d.Height=h;d.ArraySize=d.SampleDesc.Count=1;
   d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;d.MipLevels=1;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
   if(&img==&images[3]||&img==&images[2]||&img==&images[4]){
    d.BindFlags|=D3D11_BIND_RENDER_TARGET;d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;d.MipLevels=5;
   }
   require(device->CreateTexture2D(&d,nullptr,&img.tex),"panel texture");
   require(device->CreateShaderResourceView(img.tex.Get(),nullptr,&img.view),"texture view");img.w=w;img.h=h;
  }
  ctx->UpdateSubresource(img.tex.Get(),0,nullptr,pixels->data(),w*4,0);img.loaded=pixels;
  if(&img==&images[3]||&img==&images[2]||&img==&images[4])ctx->GenerateMips(img.view.Get());
 }
 void prepare(const Packet& f){
  ID3D11ShaderResourceView* empty[6]{};ctx->PSSetShaderResources(0,6,empty);
  texture(images[4],f.shadowMap,1024,1024);
  upload(meshes[9],f.seatVapour);upload(meshes[8],f.rays);
  upload(meshes[6],f.readout);upload(meshes[7],f.windows);texture(images[5],f.cards,1280,800);
  upload(meshes[5],f.guidance);upload(meshes[4],f.weather);upload(meshes[0],f.land);upload(meshes[1],f.air);upload(meshes[2],f.cabin);upload(meshes[3],f.moving);
  texture(images[0],f.panel,f.w,f.h);texture(images[1],f.photo,1280,800);texture(images[2],f.skin,vc::skinW,vc::skinH);texture(images[3],f.materials,1280,1280);
  ID3D11ShaderResourceView* srvs[]={images[0].view.Get(),images[1].view.Get(),images[2].view.Get(),images[3].view.Get(),images[5].view.Get(),images[4].view.Get()};
  ctx->PSSetShaderResources(0,6,srvs);ctx->PSSetSamplers(0,1,sampler.GetAddressOf());
  if(surfaces){
   ctx->PSSetShaderResources(6,1,surfaces.GetAddressOf());
   ctx->PSSetSamplers(1,1,groundSampler.GetAddressOf());
  }
  ctx->VSSetConstantBuffers(0,1,constant.GetAddressOf());ctx->GSSetConstantBuffers(0,1,constant.GetAddressOf());
  ctx->PSSetConstantBuffers(0,1,constant.GetAddressOf());ctx->RSSetState(raster.Get());
 }
 // Presentation-clock adaptation. One exposure per stereo pair, even on
 // a repeated physics frame. Discard history on cuts to menus or long gaps.
 double lastGlare=0;
 float wash=0;
 // Intersect the centre of the solar disc against opaque geometry only.
 // In particular the camera under a jet should sit in its shadow. These
 // are the same triangle positions, including motion, used by planeVS.
 static bool eclipsed(const Mesh* mesh,const Point& eye,const Point& sun,float motion){
  if(!mesh)return false;
  auto pos=[&](const Vertex& p){return Point{p.x+p.dx*motion-eye.x,p.y+p.dy*motion-eye.y,p.z+p.dz*motion-eye.z};};
  auto dot=[](Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;};
  auto cross=[](Point a,Point b){return Point{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};};
  const auto& t=mesh->triangles;
  for(size_t j=2;j<t.size();j+=3){
   // Photo masks can have a completely transparent centre. The opaque
   // fuselage, canopy bows and wing meshes can block the sun directly.
   if(t[j].tex==2||t[j].tex==7||(t[j].tex>=30&&t[j].tex!=35))continue;
   Point a=pos(t[j-2]),b=pos(t[j-1]),c=pos(t[j]);
   if(std::max({dot(a,sun),dot(b,sun),dot(c,sun)})<.032f)continue;
   float ab=dot(cross(a,b),sun),bc=dot(cross(b,c),sun);
   if((ab<0&&bc>0)||(ab>0&&bc<0))continue;
   float ca=dot(cross(c,a),sun);
   if((ca<0&&(ab>0||bc>0))||(ca>0&&(ab<0||bc<0)))continue;
   float area=ab+bc+ca;
   if(std::abs(area)>1.e-9f&&dot(a,cross(b,c))/area>.032f)return true;
  }
  return false;
 }
 // A wide, off-centre gunsight lens can put the disc in plain view
 // even when it is well away from the aircraft's forward axis.
 float sunlight(const Packet& f,const Eye& worldEye,const Eye& seatEye,double t,bool second,
                float motion,bool xr,int x,int w,Four& solar){
  if(!f.land||f.room||!f.sun||!f.glareEnabled){lastGlare=0;return wash=0;}
  auto dot=[&](const Point& a){return a.x*f.normal.x+a.y*f.normal.y+a.z*f.normal.z;};
  const float z=dot(worldEye.forward);
  float exposure=0;
  if(z>.01f){
   const float tx=dot(worldEye.right)/z,ty=dot(worldEye.up)/z;
   const float dx=worldEye.rightTan-worldEye.leftTan,dy=worldEye.upTan-worldEye.downTan;
   const float u=(tx-worldEye.leftTan)/dx,v=(worldEye.upTan-ty)/dy;
   // Keep the hot spot at the projected disc, including when a cockpit
   // or a readout uses a different lens and when eyes share a viewport.
   solar={x+u*w,v*height,dx/w,dy/height};
   if(second)return wash;
   const float margin=std::min({tx-worldEye.leftTan,worldEye.rightTan-tx,
                               ty-worldEye.downTan,worldEye.upTan-ty});
   const float angle=std::clamp((z-.931f)/.066f,0.f,1.f);
   float glare=angle*angle*(3-2*angle);
   if(f.cabin){
    // Allow a gentler wash at the edge of the pilot's field of view.
    // At high magnification the frustum can be narrower than this cone.
    const float radius=2.f*std::hypot(u-.5f,v-.5f);
    const float offAxis=std::clamp((z-.35f)/.39f,0.f,1.f);
    glare=std::max(glare,offAxis*std::clamp(1.f-.56f*radius,.0f,1.f));
   }
   glare*=std::clamp((margin+.012f)*36.f,0.f,1.f);
   if(glare>0&&eclipsed(f.air.get(),worldEye.origin,f.normal,motion))glare=0;
   if(glare>0&&f.cabin){
    // The interpolated world eye can be metres behind the seat. Trace
    // through the same pixel of the actual, fixed cockpit projection.
    float sx=xr?seatEye.leftTan+u*(seatEye.rightTan-seatEye.leftTan):(u*320.f-160.5f)/200.f;
    float sy=xr?seatEye.upTan-v*(seatEye.upTan-seatEye.downTan):(67.5f-v*200.f)/166.667f;
    Point ray{seatEye.forward.x+sx*seatEye.right.x+sy*seatEye.up.x,
              seatEye.forward.y+sx*seatEye.right.y+sy*seatEye.up.y,
              seatEye.forward.z+sx*seatEye.right.z+sy*seatEye.up.z};
    if(eclipsed(f.cabin.get(),seatEye.origin,ray,0)||
       eclipsed(f.moving.get(),seatEye.origin,ray,0))glare=0;
   }
   exposure=glare*(1-std::clamp(f.haze,0.f,1.f));
  }
  if(second)return wash;
  double dt=t-lastGlare;lastGlare=t;
  if(dt<0||dt>.30){wash=0;dt=.016;}
  wash+=(exposure-wash)*(1.f-std::exp(-float(dt)*(exposure>wash?3.1f:5.7f)));
  return wash<.001f?0.f:wash;
 }
 void draw(const Packet& f,Eye eye,int x,int w,bool xr=false,double stamp=0,const headset::HudSpace* hud=nullptr,bool second=false){
  auto fixedEye=eye;
  if(f.land&&!f.room&&stamp>0)eye=f.motion.world(eye,stamp);
  ctx->OMSetRenderTargets(1,rtv.GetAddressOf(),dsv.Get());
  D3D11_VIEWPORT viewport{float(x),0,float(w),float(height),0,1};
  ctx->RSSetViewports(1,&viewport);
  ctx->ClearDepthStencilView(dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
  bool linear=format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB||format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
  Uniforms u={point(eye.right),point(eye.up),point(eye.forward),point(eye.origin),{},
    point(f.normal,f.height),point(f.eastDir,f.east),point(f.northDir,f.north),
    {2.f/w,2.f/height,float(linear),f.land?0.f:2.f},{float(!!f.skin),float(f.sight),float(w),float(height)}};
  u.ink.w=surfaces?float(scenery::Grass-scenery::Deck):0.f;
  u.fx={f.blackout,f.pipX,f.pipY,float(f.ring)};u.setup.w=f.haze;
  u.setup.z=stamp>0&&f.trafficSpan>0?std::clamp(float(1-(stamp-f.trafficTime)/f.trafficSpan),0.f,1.f):0;
  // The shadow and its owner ride the same position curve in both eyes.
  int num=0;
  for(const auto& mark:f.shadows){
   if(num>=32)break;
   auto& a=mark.shadow;
   float x=a.at.x+mark.offset.x*u.setup.z,z=a.at.z+mark.offset.z*u.setup.z;
   float h=std::max(0.f,a.at.y+mark.offset.y*u.setup.z);
   const float r=a.width*.71f;
   // Cull only when the entire vertical column is behind this eye.
   auto dot=[&](Point p){return eye.forward.x*p.x+eye.forward.y*p.y+eye.forward.z*p.z;};
   float depth=(x-f.east)*dot(f.eastDir)+(z-f.north)*dot(f.northDir)-f.height*dot(f.normal)-dot(eye.origin);
   if(depth+std::max(h*dot(f.normal),0.f)<-r-2.f)continue;
   u.origins[num]={x,z,h+1.f,r};
   const int across=a.tile>=16?8:4,tile=a.tile>=16?a.tile-16:a.tile;
   u.limits.y=1.f/across;
   u.masks[num]={a.cosine/a.width,a.sine/a.width,((tile%across)+.5f)*u.limits.y,((tile/across)+.5f)*u.limits.y};
   num++;
  }
  u.limits.x=float(num);u.limits.z=float(f.sun);u.limits.w=float(f.blendHorizon);
  u.effects={f.redout,f.peripheral,float(f.referenceGrid),0.f};
  if(f.room){u.screen.w=f.roomSet==4?-3.f:f.roomSet==2?-4.f:-2.f;u.setup.z=f.fade;u.setup.w=(float)std::fmod(stamp>0?stamp:now(),3600.0);}
  auto lens=[&](float l,float r,float b,float t){
   u.lens={2/(r-l),2/(t-b),-(r+l)/(r-l),-(t+b)/(t-b)};
   ctx->UpdateSubresource(constant.Get(),0,nullptr,&u,0,0);
  };
  // The desktop cabin is wider than the zoomable DOS world. Align their
  // forward axes while the pilot looks through the combiner. Only shift the
  // principal point, never the focal length or tracked pose. Ease out as
  // the glass leaves the frame. The OpenXR runtime owns both eye frusta.
  if(f.cabin&&!f.room&&!xr&&fixedEye.forward.z>.001f){
   float xaxis=fixedEye.right.z/fixedEye.forward.z;
   float yaxis=fixedEye.up.z/fixedEye.forward.z;
   float outside=std::max(0.f,std::hypot(xaxis,yaxis)-.68f);
   float weight=1.f/(1.f+3.f*outside*outside);
   float dx=xaxis*weight*std::clamp(200.f-f.fx,-72.f,72.f)/f.fx;
   float dy=yaxis*weight*std::clamp(166.667f-f.fy,-60.f,60.f)/f.fy;
   eye.leftTan-=dx;eye.rightTan-=dx;
   eye.downTan-=dy;eye.upTan-=dy;
  }
  u.effects.w=sunlight(f,eye,fixedEye,stamp>0?stamp:now(),second,u.setup.z,xr,x,w,u.solar);
  // Match the fixed airframe at separation and the world lens in flight.
  if(f.cabin&&!f.room&&!xr)u.sceneLens={400.f/320,333.334f/200,1.f/320,65.f/200};
  lens(eye.leftTan,eye.rightTan,eye.downTan,eye.upTan);
  auto full=[&](ID3D11PixelShader* pixel){
   ctx->IASetInputLayout(nullptr);ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
   ctx->VSSetShader(sky.Get(),nullptr,0);ctx->PSSetShader(pixel,nullptr,0);
   ctx->OMSetDepthStencilState(noDepth.Get(),0);ctx->Draw(3,0);
  };
  ctx->OMSetBlendState(nullptr,nullptr,~0u);
  full(skyp.Get());
  if(!f.land)return;
  ctx->IASetInputLayout(layout.Get());ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
  auto batch=[&](GPU& g,int i){
   if(!g.loaded||!g.n[i])return;
   UINT stride=sizeof(Vertex),offset=0;
   ctx->IASetVertexBuffers(0,1,g.v[i].GetAddressOf(),&stride,&offset);
   ctx->IASetPrimitiveTopology(i==1?D3D11_PRIMITIVE_TOPOLOGY_LINELIST:D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
   if(i==1)ctx->GSSetShader(stroke.Get(),nullptr,0);
   ctx->Draw(g.n[i],0);
   if(i==1)ctx->GSSetShader(nullptr,nullptr,0);
  };
  ctx->OMSetDepthStencilState(solid.Get(),0);
  auto layer=[&](float id){u.screen.w=id;ctx->UpdateSubresource(constant.Get(),0,nullptr,&u,0,0);};
  if(f.worldFixed){layer(-1);ctx->PSSetShader(terrain.Get(),nullptr,0);}
  batch(meshes[0],0);batch(meshes[0],1);
  if(f.worldFixed){layer(0);ctx->PSSetShader(ps.Get(),nullptr,0);}
  batch(meshes[1],0);batch(meshes[1],1);
  ctx->OMSetDepthStencilState(alpha.Get(),0);ctx->OMSetBlendState(blend.Get(),nullptr,~0u);
  batch(meshes[1],2);batch(meshes[0],2);
  if(f.weather){layer(-1);batch(meshes[4],2);}
  ctx->OMSetDepthStencilState(solid.Get(),0);ctx->OMSetBlendState(nullptr,nullptr,~0u);
  const auto worldLens=u;
  if(f.cabin&&!f.room){
   u.screen.w=1;
   u.sceneLens=worldLens.lens;
   u.aim={f.barX,f.barY,1.f/std::max(1.f,f.fx),1.f/std::max(1.f,f.fy)};
   u.ink={float(f.sightColour>>16&255)/255.f,float(f.sightColour>>8&255)/255.f,float(f.sightColour&255)/255.f,1};
   eye=fixedEye;u.right=point(eye.right);u.up=point(eye.up);u.forward=point(eye.forward);u.eye=point(eye.origin);
   if(xr)lens(eye.leftTan,eye.rightTan,eye.downTan,eye.upTan);
   else lens(-160.5f/200,159.5f/200,-132.5f/166.667f,67.5f/166.667f);
   batch(meshes[2],0);batch(meshes[3],0);batch(meshes[2],1);batch(meshes[3],1);
   ctx->OMSetDepthStencilState(alpha.Get(),0);
   ctx->OMSetBlendState(blend.Get(),nullptr,~0u);
   // Depth-test condensation against the wing and canopy with the same
   // fixed lens, head translation and binocular offsets as the airframe.
   batch(meshes[9],2);batch(meshes[2],2);batch(meshes[3],2);

  }
  if(f.guidance){
   // Restore the actual world projection and interpolated pose, including
   // zoom. A closer rail must never cut a corner off a targeting cue.
   u=worldLens;layer(1);
   ctx->IASetInputLayout(layout.Get());ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
   ctx->OMSetDepthStencilState(noDepth.Get(),0);ctx->OMSetBlendState(blend.Get(),nullptr,~0u);
   batch(meshes[5],1);batch(meshes[5],2);
  }
  if(f.readout||f.windows||f.rays){
   ctx->IASetInputLayout(layout.Get());ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
   ctx->OMSetDepthStencilState(noDepth.Get(),0);
   ctx->OMSetBlendState(blend.Get(),nullptr,~0u);
   eye=fixedEye;u.screen.w=1;
   auto overlay=[&](int id){for(int i=0;i<3;i++)batch(meshes[id],i);};
   if(f.readout){
    // Peripheral text follows the viewer, including a rear or overhead
    // snap. Keep eye separation for the head-relative 2.5 m XR display.
    auto sight=u.aim;
    if(xr&&hud){
     const auto& h=hud->eye[second?1:0];
     u.right=point(h.right);u.up=point(h.up);u.forward=point(h.forward);u.eye=point(h.origin);
     float s=hud->size();
     u.screen.w=1.25f;
     u.aim={hud->side-.8f*s,hud->top-.6f*s,hud->bottom-.6f*s,s};
     lens(h.leftTan,h.rightTan,h.downTan,h.upTan);
    }else{
     u.right={1,0,0,0};u.up={0,1,0,0};u.forward={0,0,1,0};u.eye={};
     lens(-.8f,.8f,-.60f,.60f);
    }
    overlay(6);
    u.screen.w=1;u.aim=sight;
   }
   if(f.windows||f.rays){
    u.right=point(eye.right);u.up=point(eye.up);u.forward=point(eye.forward);u.eye=point(eye.origin);
    if(xr||!f.cabin)lens(eye.leftTan,eye.rightTan,eye.downTan,eye.upTan);
    else lens(-160.5f/200,159.5f/200,-132.5f/166.667f,67.5f/166.667f);
    if(f.windows)overlay(7);
    if(f.rays)overlay(8);
   }
  }
  if(f.guidance&&meshes[5].n[0]){
   // A selected aircraft can cross a readout or a movable panel. Paint
   // the brackets and edge X last, with the very same world/eye pose.
   u=worldLens;layer(1);
   batch(meshes[5],0);
  }
 }
 void copy(ID3D11Texture2D* dst){
  ctx->OMSetRenderTargets(0,nullptr,nullptr);
  if(ms>1)ctx->ResolveSubresource(dst,0,buffer.Get(),0,format);else ctx->CopyResource(dst,buffer.Get());
 }
 void read(U* dest){
  copy(resolved.Get());ctx->CopyResource(readback.Get(),resolved.Get());
  D3D11_MAPPED_SUBRESOURCE p{};
  require(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&p),"display readback");
  for(int y=0;y<height;y++)memcpy(dest+y*width,(uint8_t*)p.pData+p.RowPitch*y,4*width);
  ctx->Unmap(readback.Get(),0);
 }
};


static std::unique_ptr<Render> desktop,head;
static std::shared_ptr<Mesh> land,air,cabin;
static std::shared_ptr<Colour> skin,photo;
static void logFailure(const char *name,const char *msg){
 std::fprintf(stderr,"%s %s\n",name,msg);
 if(auto f=std::fopen("../Graphics.log","a")){std::fprintf(f,"%s %s\n",name,msg);std::fclose(f);}
}
// A panel and HUD each span 4 MB. Keep a short bounded free list, with
// ownership returned only when both consumers have released a snapshot.
struct Buffers {
 std::mutex guard;
 std::unique_ptr<Colour> spare[8];
};
static std::shared_ptr<Colour> snapshot(const U* src,int count){
 if(count!=1280*800)return std::make_shared<Colour>(src,src+count);
 static auto pool=std::make_shared<Buffers>();
 std::unique_ptr<Colour> item;
 {
  std::lock_guard<std::mutex> lock(pool->guard);
  for(auto& slot:pool->spare)if(slot){item=std::move(slot);break;}
 }
 if(!item)item=std::make_unique<Colour>();
 item->assign(src,src+count);
 return std::shared_ptr<Colour>(item.release(),[store=pool](Colour* p){
  std::unique_ptr<Colour> returned(p);
  std::lock_guard<std::mutex> lock(store->guard);
  for(auto& slot:store->spare)if(!slot){slot=std::move(returned);break;}
 });
}
#include "monitor.inc"
static bool pair(ID3D11Device* device,const Eye eyes[2],ID3D11Texture2D* const textures[2],DXGI_FORMAT fmt){
 try{
  auto frame=std::atomic_load(&current);
  if(!frame)return false;
  if(!head){head.reset(new Render);head->open(device);}
  head->prepare(*frame);double stamp=now();
  const headset::HudSpace hud(eyes);
  for(int i=0;i<2;i++){
   D3D11_TEXTURE2D_DESC d={};textures[i]->GetDesc(&d);
   head->target(d.Width,d.Height,fmt,false);
   head->draw(*frame,snapView(eyes[i],frame->snap),0,d.Width,true,stamp,&hud,i!=0);
   head->copy(textures[i]);
  }
  head->ctx->Flush();
  return true;
 }catch(const std::exception& e){logFailure("OpenXR",e.what());return false;}
}
static void publish(std::shared_ptr<const Packet> p){
 if(!requested)return;
 std::atomic_store(&current,std::move(p));
 if(!launched){launched=true;headset::start(pair,[](){head.reset();});}
}
static auto copyPixels(const U* src,int pixels){
 return snapshot(src,pixels);
}
void flat(const U* data,int w,int h){
 if(!launched||!data||w<32||h<32)return;
 auto packet=std::make_shared<Packet>();packet->w=w;packet->h=h;
 packet->panel=copyPixels(data,w*h);publish(packet);
}
bool display(const Frame& f,const Pose& p,U* dest){
 if(disabled||!f.ground||!f.ground->valid||!dest)return false;
 try{
  if(!f.defer&&!desktop){desktop.reset(new Render);desktop->open();desktop->target(1280,800,DXGI_FORMAT_B8G8R8A8_UNORM,true);}
  auto packet=std::make_shared<Packet>();auto& k=*packet;
  auto &g=*f.ground;
  static Motion motion;static int previous=-1,sourceId=-1;
  static Bank banks;static Tracks tracks;
  // Use one timestamp even if the cloud or land mesh needs a rebuild.
  const double sceneTime=now();
  bool cut=previous!=(f.seat?f.plane:-1);
  static std::shared_ptr<Mesh> weather;
  if(sourceId!=g.serial||previous!=(f.seat?f.plane:-1)){
   sourceId=g.serial;
   motion.set({g.eastDir,g.up,g.northDir,g.east,g.height,g.north},cut,sceneTime);
   previous=f.seat?f.plane:-1;weather=banks.draw(g);
  }
  if(!land||land->revision!=g.terrainRevision)land=std::make_shared<Mesh>(g.faces,g.terrainRevision);
  k.tick=g.serial;k.worldFixed=true;k.weather=weather;k.haze=banks.mist;
  k.pipX=f.pipX;k.pipY=f.pipY;k.ring=f.ring;
  if(f.hud&&!f.hud->empty())k.readout=std::make_shared<Mesh>(*f.hud,g.serial);
  if(f.insets&&f.cards&&!f.insets->empty()){
   k.windows=std::make_shared<Mesh>(*f.insets,g.serial);
   k.cards=copyPixels(f.cards,1280*800);
  }
  k.barX=f.barX;k.barY=f.barY;k.sightColour=f.sightColour;
  k.redout=f.redout;k.peripheral=f.peripheral;k.glareEnabled=vc::sunGlare;k.sun=f.planes&&f.planes->valid&&f.planes->sun;
  k.referenceGrid=g.referenceGrid;k.blendHorizon=g.blendHorizon;
  k.blackout=f.blackout;k.land=land;k.motion=motion;k.desktopPose=p;k.snap=f.snap;k.defer=f.defer;
  k.height=g.height;k.normal=g.up;k.east=g.east;k.north=g.north;k.eastDir=g.eastDir;k.northDir=g.northDir;
  k.fx=g.fx;k.fy=g.fy;k.cx=g.cx;k.cy=g.cy;
  if(f.planes&&f.planes->valid){
   if(!air||air->revision!=f.planes->serial||cut)air=tracks.sample(*f.planes,motion,cut,sceneTime);
   k.trafficTime=tracks.start;k.trafficSpan=tracks.span;
   k.air=air;
   k.shadowMap=f.planes->shadowMap;
   for(auto& shade:f.planes->shadows){
    Point delta{};
    for(auto& prev:tracks.old)if(prev.key==shade.id){delta=prev.offset;break;}
    k.shadows.push_back({shade,delta});
   }
  }
  if(f.guidance)k.guidance=tracks.guides(f,g.serial);
  if(!f.bullets&&f.seat&&f.source&&g.fx>1&&g.fy>1){
   // The P-51's pink tracer runs are screen-space effects. Keep the original
   // angular direction and duration. Their binocular depth is an estimate,
   // independent of the simulated projectile and damage calculations.
   std::shared_ptr<Mesh> effects;
   constexpr float z=150.f;
   for(int y=24;y<88;y++)for(int x=78;x<242;){
    auto tracer=[&](int i){return (f.source[y*320+i]&0xffffff)==0xff9e9e;};
    if(!tracer(x)){++x;continue;}
    int left=x++;
    while(x<242&&tracer(x))++x;
    if(!effects)effects=k.air?std::make_shared<Mesh>(*k.air):std::make_shared<Mesh>(std::vector<vc::Face>{},0);
    auto v=[&](float i,float j){return Vertex{z*(i-g.cx)/g.fx,z*(g.cy-j)/g.fy,z,0,0,0xff9e9effu,0};};
    auto& a=effects->triangles;
    a.insert(a.end(),{v(left,y),v(x,y),v(x,y+1),v(left,y),v(x,y+1),v(left,y+1)});
   }
   if(effects)k.air=effects;
  }
  if(f.seat){
   static int model=-1;
   static std::shared_ptr<Colour> surface;
   static std::shared_ptr<Mesh> parts;
   bool reset=model!=f.plane;
   const size_t fixed=f.fixed>0?size_t(f.fixed):f.cockpit->size();
   static size_t loadedFixed=0;
   if(!cabin||reset||fixed!=loadedFixed||(f.fixed<=0&&cabin->revision!=f.revision))
    cabin=std::make_shared<Mesh>(*f.cockpit,f.revision,f.plane,0,fixed,nullptr,true);
   loadedFixed=fixed;
   if(reset){photo.reset();surface.reset();model=f.plane;parts.reset();}
   if(!parts||parts->revision!=f.revision)
    parts=std::make_shared<Mesh>(*f.cockpit,f.revision,f.plane,fixed);
   k.cabin=cabin;k.sight=f.sight;k.moving=parts;
   if(f.planes&&f.planes->valid&&!f.planes->seatVapour.empty()){
    static std::shared_ptr<Mesh> vapour;
    if(!vapour||vapour->revision!=f.planes->serial||cut)
     vapour=std::make_shared<Mesh>(f.planes->seatVapour,f.planes->serial);
    k.seatVapour=vapour;
   }
   if(f.fractures){
    auto fractured=std::make_shared<Mesh>(*parts);
    Mesh damage(*f.fractures,g.serial);
    fractured->lines.insert(fractured->lines.end(),damage.lines.begin(),damage.lines.end());
    k.moving=fractured;
   }
   static std::shared_ptr<const Colour> lastPanel;
   k.samePanel=f.samePanel&&!reset&&bool(lastPanel);
   if(!k.samePanel)lastPanel=copyPixels(f.panel,1280*800);
   k.panel=lastPanel;
   if(!photo&&f.photo)photo=copyPixels(f.photo,1280*800);
   if(!surface&&f.materials)surface=copyPixels(f.materials,1280*1280);
   k.photo=photo;k.materials=surface;
  }
  for(auto& ray:f.pointers)if(ray.visible){
   if(!k.rays)k.rays=std::make_shared<Mesh>();
   auto& lines=std::const_pointer_cast<Mesh>(k.rays)->lines;
   uint32_t rgba=ray.over?(ray.down?0xff51b4ff:0xff9cfc62):0xffe8c299;
   for(auto pt:{ray.start,ray.end})lines.push_back({pt.x,pt.y,pt.z,0,0,rgba,0});
  }
  if(f.skin){if(!skin)skin=copyPixels(f.skin,vc::skinW*vc::skinH);k.skin=skin;}
  if(f.defer){
   prepared=std::make_shared<Packet>(k);
   if(requested)publish(packet);
   return true;
  }
  auto& r=*desktop;
  r.prepare(k);
  if(f.stereo&&f.seat){
   Eye eyes[2];
   for(int i=0;i<2;i++){
    float shift=(i?.032f:-.032f);
    eyes[i]=view(p.x+std::cos(p.yaw)*shift,p.y,p.z-std::sin(p.yaw)*shift,p.yaw,p.pitch,202,85,160,85);
   }
   const headset::HudSpace hud(eyes);
   for(int i=0;i<2;i++)r.draw(k,eyes[i],i*640,640,true,0,&hud,i!=0);
  }else{
   auto e=view(p.x,p.y,p.z,p.yaw,p.pitch,k.fx,k.fy,k.cx,k.cy);
   r.draw(k,e,0,1280);
  }
  r.read(dest);
  if(f.seat||f.exterior)publish(packet);
  return true;
 }catch(const std::exception& e){
  disabled=true;logFailure("3D renderer",e.what());return false;
 }
}
bool hangar(const std::vector<vc::Face>& hall,const std::vector<vc::Face>& actors,const std::vector<uint32_t>& atlas,const std::vector<uint32_t>& portrait,int revision,const Pose& pose,int set,float fade,uint32_t* dest,bool defer){
 try{
  if(!defer&&!desktop){desktop=std::make_unique<Render>();desktop->open();desktop->target(1280,800,DXGI_FORMAT_B8G8R8A8_UNORM,true);}
  static std::shared_ptr<Mesh> shed,empty=std::make_shared<Mesh>();
  static std::shared_ptr<Colour> signs,picture;
  static int prev=0;
  if(!shed)shed=std::make_shared<Mesh>(hall,0);
  if(!picture&&!portrait.empty())picture=copyPixels(portrait.data(),1280*800);
  if(!signs||prev!=revision){signs=copyPixels(atlas.data(),1280*800);prev=revision;}
  auto packet=std::make_shared<Packet>();auto& k=*packet;
  k.roomSet=set;k.room=true;k.land=(set==2||set==4)?empty:shed;k.cabin=empty;k.air=std::make_shared<Mesh>(actors,0);
  k.panel=signs;k.photo=set==3?copyPixels(dest,1280*800):picture;k.snap=k.desktopPose=pose;
  k.normal={0,1,0};k.northDir={0,0,1};k.eastDir={1,0,0};k.height=pose.y;
  k.fade=std::clamp(fade,0.f,1.f);k.cx=160;k.cy=100;k.fx=178;k.fy=148.33f;
  if(defer)prepared=packet;
  else{
   auto& r=*desktop;r.prepare(k);
   auto e=view(pose.x,pose.y,pose.z,pose.yaw,pose.pitch,k.fx,k.fy,k.cx,k.cy);
   r.draw(k,e,0,1280);r.read(dest);
  }
  publish(packet);return true;
 }catch(const std::exception& ex){logFailure("Hangar",ex.what());return false;}
}
void prepareFlat(){
 try{
  desktop=std::make_unique<Render>();desktop->open();desktop->target(1280,800,DXGI_FORMAT_B8G8R8A8_UNORM,true);
 }catch(const std::exception& e){logFailure("Flat view preflight",e.what());desktop.reset();}
}
void wantXR(bool enabled){requested=enabled;}
void centreXR(){if(launched)headset::recenter();}
void shutdown(){
 if(monitor){monitor->close();monitor.reset();}
 if(launched)headset::stop();
 std::atomic_store(&current,std::shared_ptr<const Packet>{});head.reset();desktop.reset();
}
const char *state(){
 if(disabled)return "3D unavailable - see Graphics.log";
 if(launched)return headset::diagnostics();
 if(monitor){
  static char fps[90];
  std::snprintf(fps,sizeof fps,"%ux MSAA  |  %d fps  |  %d Hz target",monitor->renderer.ms,monitor->measured.load(),monitor->hz);
  return fps;
 }
 if(requested)return "OpenXR waiting for cockpit";
 if(desktop)return desktop->ms==8?"8x MSAA":desktop->ms==4?"4x MSAA":desktop->ms==2?"2x MSAA":"GPU";
 return "";
}
} // namespace visor


