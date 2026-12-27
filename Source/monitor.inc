// The compositor owns its own D3D11 context. Snapshots have no pointers
// into DOS memory. One atomic mailbox keeps the latest frame only.
struct Monitor {
 Render renderer;
 HWND hwnd=nullptr;
 ComPtr<IDXGISwapChain1> chain;
 ComPtr<ID3D11RenderTargetView> back;
 ComPtr<ID3D11ShaderResourceView> resolved;
 std::shared_ptr<const Packet> latest;
 std::thread thread;
 std::atomic<bool> stopping{false},failed{false},complete{true};
 std::atomic<int> measured{0};
 int hz=120,sw=0,sh=0;
 unsigned presents=0,activeFrames=0,hitches=0;double worst=0,activeSpan=0;
 void open(HWND window,int rate){
  hwnd=window;hz=rate;
  renderer.open();renderer.target(1280,800,DXGI_FORMAT_B8G8R8A8_UNORM,true);
  auto& d=renderer.device;
  require(d->CreateShaderResourceView(renderer.resolved.Get(),nullptr,&resolved),"display view");
  ComPtr<IDXGIDevice1> id;ComPtr<IDXGIAdapter> card;ComPtr<IDXGIFactory2> factory;
  require(d.As(&id),"DXGI");id->SetMaximumFrameLatency(1);
  require(id->GetAdapter(&card),"video adapter");
  require(card->GetParent(IID_PPV_ARGS(&factory)),"DXGI 1.2");
  DXGI_SWAP_CHAIN_DESC1 desc={};desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
  desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=2;
  desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;desc.Scaling=DXGI_SCALING_STRETCH;
  require(factory->CreateSwapChainForHwnd(d.Get(),hwnd,&desc,nullptr,nullptr,&chain),"display swap chain");
  factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
  complete=false;
  thread=std::thread([this]{run();});
 }
 void resize(int w,int h){
  if(sw==w&&sh==h)return;
  renderer.ctx->OMSetRenderTargets(0,nullptr,nullptr);
  back.Reset();
  require(chain->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"display resize");
  ComPtr<ID3D11Texture2D> surface;
  require(chain->GetBuffer(0,IID_PPV_ARGS(&surface)),"back buffer");
  require(renderer.device->CreateRenderTargetView(surface.Get(),nullptr,&back),"window surface");
  sw=w;sh=h;prior=0;for(auto& slot:audit){slot.id=0;slot.tex.Reset();}
 }
 // Explicit hidden-window QA only. Read the actual back buffer so the
 // tests cover letterboxing and the HUD pass as well as the offscreen mesh.
 int previousCapture=0,reelIndex=0;
 double reelStart=0;
 void save(int id){
  if(id<=0||previousCapture==id)return;
  previousCapture=id;
  ComPtr<ID3D11Texture2D> surface,temp;
  require(chain->GetBuffer(0,IID_PPV_ARGS(&surface)),"QA window");
  D3D11_TEXTURE2D_DESC d{};surface->GetDesc(&d);d.BindFlags=0;d.MiscFlags=0;
  d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
  require(renderer.device->CreateTexture2D(&d,nullptr,&temp),"QA surface");
  auto c=renderer.ctx;c->CopyResource(temp.Get(),surface.Get());
  D3D11_MAPPED_SUBRESOURCE map{};
  require(c->Map(temp.Get(),0,D3D11_MAP_READ,0,&map),"QA pixels");
  if(auto f=std::fopen(("display"+std::to_string(id)+".bmp").c_str(),"wb")){
   BITMAPFILEHEADER b={};BITMAPINFOHEADER h={};
   b.bfType=0x4d42;b.bfOffBits=sizeof b+sizeof h;b.bfSize=b.bfOffBits+sw*sh*4;
   h.biSize=sizeof h;h.biWidth=sw;h.biHeight=-sh;h.biPlanes=1;h.biBitCount=32;
   std::fwrite(&b,1,sizeof b,f);std::fwrite(&h,1,sizeof h,f);
   for(int y=0;y<sh;y++)std::fwrite((const char*)map.pData+map.RowPitch*y,1,sw*4,f);
   if(compare)std::fprintf(f,"Back buffer %dx%d, adjacent pairs %u, changed %u, identical %u, missed reads %u\n",sw,sh,matched,different,matched-different,missed);
   std::fclose(f);
  }
  c->Unmap(temp.Get(),0);
 }
 // Optional hidden-window diagnostic only. Take an asynchronous copy of
 // the final frame after compositing. Compare every pixel of adjacent
 // submissions. Never infer motion across a missed read or a menu boundary.
 struct Read {ComPtr<ID3D11Texture2D> tex;unsigned id=0;};
 Read audit[5];bool compare=false;
 unsigned taken=0,matched=0,different=0,missed=0,prior=0;
 std::vector<U> before;
 void compareFrame(bool flight){
  if(!compare)return;
  if(!flight){prior=0;for(auto& slot:audit)slot.id=0;return;}
  auto& slot=audit[taken++%5];
  auto& ctx=renderer.ctx;
  if(slot.id){
   D3D11_MAPPED_SUBRESOURCE m{};
   if(ctx->Map(slot.tex.Get(),0,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&m)==S_OK){
    bool changed=false;
    for(int y=0;y<sh;++y){
     auto dst=before.data()+size_t(y)*sw;
     auto src=(const char*)m.pData+size_t(y)*m.RowPitch;
     changed=changed||std::memcmp(dst,src,4*sw)!=0;
     std::memcpy(dst,src,4*sw);
    }
    ctx->Unmap(slot.tex.Get(),0);
    if(prior&&prior+1==slot.id){++matched;different+=changed;}
    prior=slot.id;
   }else{++missed;prior=0;}
  }
  ComPtr<ID3D11Texture2D> image;
  require(chain->GetBuffer(0,IID_PPV_ARGS(&image)),"comparison surface");
  if(!slot.tex){
   D3D11_TEXTURE2D_DESC d{};image->GetDesc(&d);
   d.BindFlags=d.MiscFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
   require(renderer.device->CreateTexture2D(&d,nullptr,&slot.tex),"comparison staging");
   before.resize(size_t(sw)*sh);
  }
  ctx->CopyResource(slot.tex.Get(),image.Get());slot.id=presents+1;
 }
 unsigned ticks=0,updates=0,between=0,held=0,sampled=0;
 int lastTick=0;
 Basis lastBasis{};
 double lastStamp=0;
 std::array<unsigned,202> gaps{};
 void show(const Packet& f){
  auto& r=renderer;auto& c=r.ctx;
  r.prepare(f);
  if(!f.land)lastStamp=0;
  if(f.land){
   auto p=f.desktopPose;
   auto eye=view(p.x,p.y,p.z,p.yaw,p.pitch,f.fx,f.fy,f.cx,f.cy);
   double stamp=now();
   if(f.tick>0){
    auto b=f.motion.sample(stamp);
    auto diff=[](Point a,Point b){return std::abs(a.x-b.x)+std::abs(a.y-b.y)+std::abs(a.z-b.z);};
    bool moved=lastStamp&& (diff(b.east,lastBasis.east)+diff(b.up,lastBasis.up)+diff(b.north,lastBasis.north)>.000002f||
          std::abs(b.x-lastBasis.x)+std::abs(b.y-lastBasis.y)+std::abs(b.z-lastBasis.z)>.0004f);
    if(lastStamp){
     ++sampled;
     if(lastTick!=f.tick)++ticks;
     if(moved){++updates;if(lastTick==f.tick)++between;}else ++held;
    }
    lastStamp=stamp;lastTick=f.tick;lastBasis=b;
   }else lastStamp=0;
   r.draw(f,eye,0,1280,false,stamp);
   r.copy(r.resolved.Get());
  }
  c->OMSetRenderTargets(1,back.GetAddressOf(),nullptr);
  float bg[4]={0,0,0,1};c->ClearRenderTargetView(back.Get(),bg);
  float scale=std::min(float(sw)/4,float(sh)/3);
  D3D11_VIEWPORT vp={(sw-scale*4)*.5f,(sh-scale*3)*.5f,scale*4,scale*3,0.f,1.f};
  c->RSSetViewports(1,&vp);c->OMSetDepthStencilState(r.noDepth.Get(),0);c->OMSetBlendState(nullptr,nullptr,~0u);
  c->IASetInputLayout(nullptr);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  c->VSSetShader(r.sky.Get(),nullptr,0);c->PSSetShader(r.blit.Get(),nullptr,0);
  Uniforms u={};u.lens={1,1,0,0};
  u.fx.x=f.blackout;u.setup={float(f.w),float(f.h),float(!!f.hud),float(f.w<=640)};
  c->UpdateSubresource(r.constant.Get(),0,nullptr,&u,0,0);
  r.texture(r.images[4],f.hud,1280,800);
  ID3D11ShaderResourceView* source[]={f.land?resolved.Get():r.images[0].view.Get(),f.hud?r.images[4].view.Get():nullptr};
  c->PSSetShaderResources(0,2,source);
  c->Draw(3,0);
  c->OMSetRenderTargets(0,nullptr,nullptr);
  if(f.capture<0){
   // A capture request tied to a particular emulator packet can be
   // overwritten before the compositor wakes up. Sample the actual
   // desktop on a separate clock for a stable QA recording.
   const double stamp=now();
   if(!reelIndex)reelStart=stamp;
   if(stamp>=reelStart+reelIndex/30.)save(++reelIndex);
  }else if(f.capture)save(f.capture);
  compareFrame(f.land&&f.tick>0);
  require(chain->Present(0,0),"present");
 }
 void run(){
  auto timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
  if(!timer)timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
  SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);
  double next=now(),start=next,prev=0;
  int count=0;
  try{
   while(!stopping.load()){
    auto snap=std::atomic_load(&latest);
    RECT r{};
    if(!snap||!GetClientRect(hwnd,&r)||r.right<8||r.bottom<8||IsIconic(hwnd)){
     Sleep(8);next=start=now();prev=0;count=0;continue;
    }
    resize(r.right,r.bottom);
    show(*snap);
    ++presents;++count;
    auto t=now();
    bool flying=snap->land&&snap->tick>0;
    if(flying&&prev){
     double delta=t-prev;++gaps[std::clamp(int(delta*2000+.5),0,201)];
     activeSpan+=delta;++activeFrames;
     if(delta>1.6/hz)++hitches;
     worst=std::max(worst,delta);
    }
    prev=flying?t:0;
    if(t-start>=1){measured=int(std::round(count/(t-start)));start=t;count=0;}
    next+=1./hz;
    // Keep the deadline if there is any time left in this slot.
    if(t>next)next=t;
    double remain=next-t;
    if(remain>.00048&&timer){
     LARGE_INTEGER due;due.QuadPart=-LONGLONG((remain-.0004)*10000000);
     if(SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE))WaitForSingleObject(timer,25);
    }
    while(now()<next)YieldProcessor();
   }
  }catch(const std::exception& e){logFailure("Display worker",e.what());failed=true;}
  if(timer)CloseHandle(timer);
  complete=true;
 }
 void close(){
  stopping=true;
  if(thread.joinable()){
   // DXGI can send synchronous window messages inside Present or ResizeBuffers.
   while(!complete){MSG m;PeekMessageW(&m,nullptr,0,0,PM_NOREMOVE);Sleep(1);}
   thread.join();
  }
  if(auto f=std::fopen("../Flight timing.log","a")){
   std::fprintf(f,"Desktop target %d Hz, %ux MSAA, total presents %u, 3D intervals %u, mean %.1f fps, late %u, longest %.2f ms\n",
   hz,renderer.ms,presents,activeFrames,activeSpan>0?activeFrames/activeSpan:0,hitches,worst*1000);
   unsigned n=0,p99=0;
   for(;p99<gaps.size()&&uint64_t(n)*100<uint64_t(activeFrames)*99;++p99)n+=gaps[p99];
   std::fprintf(f,"Flight camera intervals %u, new world packets %u, changed poses %u (including %u between packets), held poses %u, p99 %.1f ms\n",sampled,ticks,updates,between,held,p99?(.5*(p99-1)):0.);
   if(compare)std::fprintf(f,"Back buffer %dx%d, adjacent pairs %u, changed %u, identical %u, missed reads %u\n",sw,sh,matched,different,matched-different,missed);
   std::fclose(f);
  }
 }
};
static std::unique_ptr<Monitor> monitor;
static std::shared_ptr<Packet> prepared;
bool openWindow(void* window,int hz,bool measure){
 try{
  monitor=std::make_unique<Monitor>();
  monitor->compare=measure;
  monitor->open(static_cast<HWND>(window),hz);
  return true;
 }catch(const std::exception& e){
  logFailure("Direct display unavailable",e.what());monitor.reset();return false;
 }
}
bool windowOK(){return monitor&&!monitor->failed;}
void present(const U* data,int w,int h,bool active,int capture){
 if(!monitor)return;
 auto f=active?std::move(prepared):nullptr;
 if(!f){
  f=std::make_shared<Packet>();f->w=w;f->h=h;f->panel=snapshot(data,w*h);
 }else if(f->defer&&!f->land){
  static std::shared_ptr<const Colour> lastHud;
  if(!f->samePanel||!lastHud)lastHud=snapshot(data,w*h);
  f->hud=lastHud;
 }
 f->capture=capture;
 std::atomic_store(&monitor->latest,std::shared_ptr<const Packet>(std::move(f)));
}

