// Flight Deck headset worker. GPL-2.0-or-later.
// Only this worker owns XR resources. It consumes scene snapshots via DrawPair
// and never reads the emulator or SDL from the headset thread.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_D3D11
#include "headset.h"
#include "openxr/openxr_platform.h"
#include <wrl/client.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>
#include <type_traits>
#include <vector>

namespace headset {
namespace {
using Microsoft::WRL::ComPtr;
using Clock=std::chrono::steady_clock;
constexpr auto stereo=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
constexpr auto poseValid=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
constexpr auto eyesValid=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
std::atomic<const char*> title{"XR off"};
std::atomic<bool> quitting{false}, centreNext{true};

struct Worker {
    std::thread thread;
    void join(){
        quitting=true;
        if(thread.joinable())thread.join();
    }
    ~Worker(){join();}
};
Worker& worker(){
    static Worker w;
    return w;
}

// Quaternion rotation in the original OpenXR frame (right, up, back).
XrVector3f rotate(XrQuaternionf q,XrVector3f v){
    const float tx=2*(q.y*v.z-q.z*v.y);
    const float ty=2*(q.z*v.x-q.x*v.z);
    const float tz=2*(q.x*v.y-q.y*v.x);
    return {v.x+q.w*tx+q.y*tz-q.z*ty,
            v.y+q.w*ty+q.z*tx-q.x*tz,
            v.z+q.w*tz+q.x*ty-q.y*tx};
}
Eye relativeEye(const XrPosef& centre,const XrView& view){
    const auto& q=centre.orientation;
    const auto& v=view.pose;
    // Invert the neutral head pose, then convert to the renderer's +Z forward.
    auto cockpit=[&](XrVector3f a){
        auto r=rotate({-q.x,-q.y,-q.z,q.w},a);
        return vc::Point{r.x,r.y,-r.z};
    };
    Eye eye;
    eye.origin=cockpit({v.position.x-centre.position.x,v.position.y-centre.position.y,
                        v.position.z-centre.position.z});
    eye.right=cockpit(rotate(v.orientation,{1,0,0}));
    eye.up=cockpit(rotate(v.orientation,{0,1,0}));
    eye.forward=cockpit(rotate(v.orientation,{0,0,-1}));
    eye.leftTan=std::tan(view.fov.angleLeft);
    eye.rightTan=std::tan(view.fov.angleRight);
    eye.downTan=std::tan(view.fov.angleDown);
    eye.upTan=std::tan(view.fov.angleUp);
    return eye;
}

#include "headset_input.inc"
struct Chain {
    XrSwapchain handle=XR_NULL_HANDLE;
    XrRect2Di rectangle{};
    std::vector<XrSwapchainImageD3D11KHR> images;
    bool create(XrSession session,const XrViewConfigurationView& view,DXGI_FORMAT format){
        XrSwapchainCreateInfo info{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        info.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
        info.format=format;
        info.width=view.recommendedImageRectWidth;
        info.height=view.recommendedImageRectHeight;
        info.sampleCount=info.arraySize=info.faceCount=info.mipCount=1;
        if(!info.width || !info.height || info.width>D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
           info.height>D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION)return false;
        rectangle.extent={int32_t(info.width),int32_t(info.height)};
        if(XR_FAILED(xrCreateSwapchain(session,&info,&handle)))return false;
        uint32_t n=0;
        if(XR_FAILED(xrEnumerateSwapchainImages(handle,0,&n,nullptr))||!n||n>256)return false;
        images.resize(n,XrSwapchainImageD3D11KHR{XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
        return XR_SUCCEEDED(xrEnumerateSwapchainImages(handle,n,&n,
            reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data())))&&n==images.size();
    }
};
struct Lease {
    XrSwapchain handle=XR_NULL_HANDLE;
    bool ready=false;
    bool acquire(Chain& c,ID3D11Texture2D*& texture){
        handle=c.handle;
        XrSwapchainImageAcquireInfo request{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        uint32_t index=0;
        if(XR_FAILED(xrAcquireSwapchainImage(handle,&request,&index)))return false;
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        wait.timeout=100000000; // 100 ms. Re-wait the same acquired image after a timeout.
        XrResult result;
        do {
            result=xrWaitSwapchainImage(handle,&wait);
        }while(result==XR_TIMEOUT_EXPIRED&&!quitting);
        if(XR_FAILED(result)||result==XR_TIMEOUT_EXPIRED)return false;
        ready=true;
        if(index>=c.images.size())return false;
        texture=c.images[index].texture;
        return texture!=nullptr;
    }
    bool release(){
        if(!ready)return true;
        ready=false;
        XrSwapchainImageReleaseInfo releaseInfo{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        return XR_SUCCEEDED(xrReleaseSwapchainImage(handle,&releaseInfo));
    }
    ~Lease(){release();}
};

struct Session {
    DrawPair draw;
    Release release;
    XrInstance instance=XR_NULL_HANDLE;
    XrSystemId system=XR_NULL_SYSTEM_ID;
    XrSession session=XR_NULL_HANDLE;
    XrSpace local=XR_NULL_HANDLE,head=XR_NULL_HANDLE;
    XrPosef centre{};
    XrTime changeTime=0;
    XrEnvironmentBlendMode blend=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
    Chain chain[2];
    bool running=false,exitSent=false;
    bool focused=false;
    ControllerActions actions;
    DisplayRate rate;
    const char* failure=nullptr;
    Session(DrawPair d,Release r):draw(d),release(r){}
    ~Session(){
        focus(false);
        actions.close();
        // Drop the renderer's RTVs and any pipeline references before XR
        // destroys the swapchains. D3D stays alive until after the session.
        if(device && release)release();
        if(context){context->ClearState();context->Flush();}
        for(auto& c:chain)if(c.handle)xrDestroySwapchain(c.handle);
        if(head)xrDestroySpace(head);
        if(local)xrDestroySpace(local);
        if(session)xrDestroySession(session);
        if(actions.set)xrDestroyActionSet(actions.set);
        if(instance)xrDestroyInstance(instance);
    }
    void focus(bool value){
        if(focused==value)return;
        focused=value;
        {
            std::lock_guard<std::mutex> guard(published.lock);
            published.focused=value;
            published.clear();
        }
        if(value)rate.focus();
        else{actions.suspend();rate.restore();}
    }
    bool fail(const char* msg){if(!failure)failure=msg;return false;}

    bool createDevice(){
        PFN_xrGetD3D11GraphicsRequirementsKHR getRequirements=nullptr;
        if(XR_FAILED(xrGetInstanceProcAddr(instance,"xrGetD3D11GraphicsRequirementsKHR",
                reinterpret_cast<PFN_xrVoidFunction*>(&getRequirements)))||!getRequirements)return false;
        XrGraphicsRequirementsD3D11KHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
        if(XR_FAILED(getRequirements(instance,system,&req)))return false;
        ComPtr<IDXGIFactory1> factory;
        if(FAILED(CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf()))))return false;
        for(UINT i=0;;++i){
            ComPtr<IDXGIAdapter1> adapter;
            if(FAILED(factory->EnumAdapters1(i,adapter.GetAddressOf())))return false;
            DXGI_ADAPTER_DESC1 desc{};
            if(FAILED(adapter->GetDesc1(&desc)) || (desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE) ||
               desc.AdapterLuid.HighPart!=req.adapterLuid.HighPart ||
               desc.AdapterLuid.LowPart!=req.adapterLuid.LowPart)continue;
            // Explicit adapter selected by the runtime. Never use WARP or
            // silently fall back to a different GPU on multi-adapter systems.
            constexpr D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_12_1,D3D_FEATURE_LEVEL_12_0,
                                                 D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0};
            for(auto level:levels){
                if(level<req.minFeatureLevel)break;
                HRESULT hr=D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,
                    D3D11_CREATE_DEVICE_BGRA_SUPPORT,&level,1,D3D11_SDK_VERSION,
                    device.ReleaseAndGetAddressOf(),nullptr,context.ReleaseAndGetAddressOf());
                if(SUCCEEDED(hr))return true;
            }
            return false;
        }
    }
    bool makeSpace(XrReferenceSpaceType type,XrSpace& space){
        XrReferenceSpaceCreateInfo info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        info.referenceSpaceType=type;
        info.poseInReferenceSpace.orientation.w=1;
        return XR_SUCCEEDED(xrCreateReferenceSpace(session,&info,&space));
    }
    bool initialise(){
        const char* ext[]={XR_KHR_D3D11_ENABLE_EXTENSION_NAME,XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME};
        XrInstanceCreateInfo info{XR_TYPE_INSTANCE_CREATE_INFO};
        std::strcpy(info.applicationInfo.applicationName,"Flight Deck Air Combat");
        std::strcpy(info.applicationInfo.engineName,"Flight Deck");
        info.applicationInfo.applicationVersion=3;
        info.applicationInfo.engineVersion=3;
        info.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);
        info.enabledExtensionCount=rate.extensionPresent()?2:1;
        info.enabledExtensionNames=ext;
        auto result=xrCreateInstance(&info,&instance);
        if(result==XR_ERROR_EXTENSION_NOT_PRESENT&&info.enabledExtensionCount==2){
            info.enabledExtensionCount=1;
            result=xrCreateInstance(&info,&instance);
        }
        if(result==XR_ERROR_RUNTIME_UNAVAILABLE)return fail("XR no active runtime");
        if(result==XR_ERROR_EXTENSION_NOT_PRESENT)return fail("XR needs D3D11");
        if(XR_FAILED(result))return fail("XR runtime unavailable");
        if(quitting)return false;
        XrSystemGetInfo sys{XR_TYPE_SYSTEM_GET_INFO};
        sys.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
        if(XR_FAILED(xrGetSystem(instance,&sys,&system)))return fail("XR no headset");
        uint32_t n=0;
        XrViewConfigurationView config[2]={{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};
        if(XR_FAILED(xrEnumerateViewConfigurationViews(instance,system,stereo,2,&n,config))||n!=2)
            return fail("XR stereo unavailable");
        XrEnvironmentBlendMode modes[8]{};
        if(XR_FAILED(xrEnumerateEnvironmentBlendModes(instance,system,stereo,8,&n,modes))||!n||n>8)
            return fail("XR no display mode");
        blend=modes[0];
        for(unsigned j=0;j<n;++j)if(modes[j]==XR_ENVIRONMENT_BLEND_MODE_OPAQUE)blend=modes[j];
        if(quitting)return false;
        if(!createDevice())return fail("XR compatible GPU unavailable");
        XrGraphicsBindingD3D11KHR binding{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};
        binding.device=device.Get();
        XrSessionCreateInfo start{XR_TYPE_SESSION_CREATE_INFO};
        start.next=&binding; start.systemId=system;
        if(XR_FAILED(xrCreateSession(instance,&start,&session)))return fail("XR session unavailable");
        if(!makeSpace(XR_REFERENCE_SPACE_TYPE_LOCAL,local)||!makeSpace(XR_REFERENCE_SPACE_TYPE_VIEW,head))
            return fail("XR tracking space unavailable");
        rate.init(instance,session,info.enabledExtensionCount==2);
        actions.init(instance,session);
        if(XR_FAILED(xrEnumerateSwapchainFormats(session,0,&n,nullptr))||!n||n>4096)
            return fail("XR no image formats");
        std::vector<int64_t> available(n);
        if(XR_FAILED(xrEnumerateSwapchainFormats(session,n,&n,available.data()))||n!=available.size())
            return fail("XR image formats changed");
        constexpr DXGI_FORMAT preferred[]={DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,DXGI_FORMAT_B8G8R8A8_UNORM_SRGB,
                                         DXGI_FORMAT_R8G8B8A8_UNORM,DXGI_FORMAT_B8G8R8A8_UNORM};
        for(auto requested:preferred)for(auto supported:available)
            if(requested==supported&&format==DXGI_FORMAT_UNKNOWN)format=requested;
        if(format==DXGI_FORMAT_UNKNOWN)return fail("XR needs 8-bit colour");
        for(int i=0;i<2;++i)
            if(!chain[i].create(session,config[i],format))return fail("XR eye texture unavailable");
        title="XR waiting";
        return true;
    }

    bool events(){
        for(;;){
            XrEventDataBuffer data{XR_TYPE_EVENT_DATA_BUFFER};
            auto result=xrPollEvent(instance,&data);
            if(result==XR_EVENT_UNAVAILABLE)return true;
            if(XR_FAILED(result))return fail("XR runtime disconnected");
            if(data.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)return fail("XR runtime stopped");
            if(data.type==XR_TYPE_EVENT_DATA_DISPLAY_REFRESH_RATE_CHANGED_FB){
                rate.read();continue;
            }
            if(data.type==XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED){
                actions.suspend();continue;
            }
            if(data.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING){
                auto& ev=reinterpret_cast<const XrEventDataReferenceSpaceChangePending&>(data);
                if(ev.session==session&&ev.referenceSpaceType==XR_REFERENCE_SPACE_TYPE_LOCAL)
                    changeTime=ev.changeTime;
                continue;
            }
            if(data.type!=XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)continue;
            auto& ev=reinterpret_cast<const XrEventDataSessionStateChanged&>(data);
            if(ev.session!=session)continue;
            focus(ev.state==XR_SESSION_STATE_FOCUSED&&!quitting);
            switch(ev.state){
            case XR_SESSION_STATE_READY:
                if(!running&&!quitting){
                    XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO};
                    begin.primaryViewConfigurationType=stereo;
                    if(XR_FAILED(xrBeginSession(session,&begin)))return fail("XR session start failed");
                    running=true;centreNext=true;
                }
                break;
            case XR_SESSION_STATE_STOPPING:
                if(running&&XR_FAILED(xrEndSession(session)))return fail("XR session end failed");
                running=false;title="XR waiting";
                break;
            case XR_SESSION_STATE_EXITING:return fail("XR closed");
            case XR_SESSION_STATE_LOSS_PENDING:return fail("XR headset disconnected");
            default:break;
            }
        }
    }
    // Keep the submitted layer in the runtime's original space. Recentring
    // affects only the aircraft-relative poses passed to the renderer.
    bool prepare(XrTime when,XrCompositionLayerProjectionView (&views)[2],bool& drawn){
        XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};
        locate.displayTime=when;locate.space=local;locate.viewConfigurationType=stereo;
        XrViewState state{XR_TYPE_VIEW_STATE};
        XrView raw[2]={{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
        uint32_t n=0;
        if(XR_FAILED(xrLocateViews(session,&locate,&state,2,&n,raw)))return fail("XR pose failed");
        if(n!=2||(state.viewStateFlags&eyesValid)!=eyesValid){actions.suspend();title="XR waiting for tracking";return true;}
        if(changeTime&&when>=changeTime){changeTime=0;centreNext=true;}
        if(centreNext.exchange(false)){
            actions.suspend();
            XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
            if(XR_FAILED(xrLocateSpace(head,local,when,&location)))return fail("XR recenter failed");
            if((location.locationFlags&poseValid)!=poseValid){
                centreNext=true; title="XR waiting for tracking"; return true;
            }
            centre=location.pose;
        }
        constexpr auto headTracking=XR_VIEW_STATE_ORIENTATION_TRACKED_BIT|XR_VIEW_STATE_POSITION_TRACKED_BIT;
        if(focused&&(state.viewStateFlags&headTracking)==headTracking)actions.update(when,local,centre);
        else actions.suspend();
        Eye eyes[2];
        ID3D11Texture2D* textures[2]{};
        Lease lease[2];
        for(int i=0;i<2;++i){
            eyes[i]=relativeEye(centre,raw[i]);
            views[i].pose=raw[i].pose;
            views[i].fov=raw[i].fov;
            views[i].subImage.swapchain=chain[i].handle;
            views[i].subImage.imageRect=chain[i].rectangle;
            if(!lease[i].acquire(chain[i],textures[i]))return fail("XR image unavailable");
        }
        bool ok=false;
        try {ok=draw(device.Get(),eyes,textures,format);} catch(...) {ok=false;}
        context->OMSetRenderTargets(0,nullptr,nullptr);
        const bool left=lease[0].release(),right=lease[1].release();
        if(!left||!right)return fail("XR image release failed");
        if(!ok)return fail("XR renderer failed");
        drawn=true;title="XR active";
        return true;
    }
    bool frame(){
        XrFrameWaitInfo wait{XR_TYPE_FRAME_WAIT_INFO};
        XrFrameState state{XR_TYPE_FRAME_STATE};
        if(XR_FAILED(xrWaitFrame(session,&wait,&state)))return fail("XR frame wait failed");
        if(state.predictedDisplayPeriod>0)predictedHz=1e9f/state.predictedDisplayPeriod;
        XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
        if(XR_FAILED(xrBeginFrame(session,&begin)))return fail("XR frame start failed");
        XrCompositionLayerProjectionView views[2]={{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
                                                   {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
        bool drawn=false;
        bool ok=true;
        if(!quitting&&state.shouldRender)ok=prepare(state.predictedDisplayTime,views,drawn);
        else {actions.suspend();if(!quitting)title="XR standby";}
        XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
        layer.space=local;layer.viewCount=2;layer.views=views;
        auto* base=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer);
        XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};
        end.displayTime=state.predictedDisplayTime;
        end.environmentBlendMode=blend;
        if(drawn){end.layerCount=1;end.layers=&base;}
        if(XR_FAILED(xrEndFrame(session,&end)))return fail("XR frame submission failed");
        return ok;
    }
    void run(){
        if(!initialise())return;
        Clock::time_point deadline{};
        while(events()){
            if(quitting){
                focus(false);
                if(!running)return;
                if(!exitSent){
                    if(XR_FAILED(xrRequestExitSession(session)))return;
                    deadline=Clock::now()+std::chrono::seconds(1);
                    exitSent=true;
                    continue;
                }
                if(Clock::now()>=deadline)return;
            }
            if(!running)std::this_thread::sleep_for(std::chrono::milliseconds(10));
            else if(!frame())return;
        }
    }
};

void runWorker(DrawPair draw,Release release){
    const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try {
        Session xr(draw,release);
        xr.run();
        if(xr.failure)title=xr.failure;
    } catch(...) {title="XR worker failed";}
    {
        std::lock_guard<std::mutex> guard(published.lock);
        published.available=published.focused=false;
        published.clear();
    }
    reportedHz=0;predictedHz=0;
    if(SUCCEEDED(com))CoUninitialize();
}
} // anonymous namespace

void start(DrawPair draw,Release release){
    auto& w=worker();
    w.join();
    if(!draw){title="XR renderer unavailable";return;}
    quitting=false; centreNext=true; title="XR starting";
    preference="starting";
    try {w.thread=std::thread(runWorker,draw,release);}
    catch(...) {title="XR worker unavailable";}
}
void stop(){enableHands(false);worker().join();title="XR off";preference="system rate";}
void recenter(){
    std::lock_guard<std::mutex> guard(published.lock);
    published.clear();centreNext=true;
}
const char* status(){return title.load();}
void requestHz(int hz){preferredHz=(hz==90||hz==120)?hz:0;}
float refreshHz(){return reportedHz.load();}
void enableHands(bool enabled){
    std::lock_guard<std::mutex> guard(published.lock);
    if(published.enabled!=enabled){published.enabled=enabled;published.clear();}
}
Hands hands(){
    std::lock_guard<std::mutex> guard(published.lock);
    published.expire();
    return published.sample;
}
void haptic(int side,float strength){
    if(side<0||side>1||!std::isfinite(strength)||strength<=0)return;
    std::lock_guard<std::mutex> guard(published.lock);
    published.expire();
    if(published.enabled&&published.focused&&published.sample.hand[side].tracked)
        published.pulses[side]=std::fmin(strength,1.f);
}
const char* diagnostics(){
    thread_local char text[196];
    std::lock_guard<std::mutex> guard(published.lock);
    published.expire();
    const bool left=published.sample.hand[0].tracked,right=published.sample.hand[1].tracked;
    const char* state=!published.enabled?"disabled":!published.available?"unavailable":
              !published.focused?"waiting for focus":left?(right?"L+R":"L"):right?"R":"waiting for tracking";
    char display[56];
    const float hz=reportedHz,period=predictedHz;
    if(hz>0)std::snprintf(display,sizeof display,"%.1f Hz reported",hz);
    else if(period>0)std::snprintf(display,sizeof display,"%.1f Hz predicted",period);
    else std::strcpy(display,"rate unknown");
    std::snprintf(text,sizeof text,"%s | %s | %s | controllers %s",status(),display,preference.load(),state);
    return text;
}
}
