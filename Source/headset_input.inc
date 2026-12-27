// Flight Deck OpenXR input and refresh helpers. GPL-2.0-or-later.
// Included only by headset.cpp, inside its anonymous namespace.
// No runtime calls are made on the game thread. Never hold this mutex
// during an OpenXR call or a render callback.
struct Published {
    std::mutex lock;
    bool enabled=false,available=false,focused=false;
    uint64_t epoch=1;
    Hands sample{};
    Clock::time_point when{};
    float pulses[2]{};
    void clear(){
        sample.hand[0]={};sample.hand[1]={};
        pulses[0]=pulses[1]=0;
        ++sample.serial;++epoch;
    }
    void expire(){
        if((sample.hand[0].tracked||sample.hand[1].tracked)&&
           Clock::now()-when>std::chrono::milliseconds(150))clear();
    }
} published;

std::atomic<int> preferredHz{0};
std::atomic<float> reportedHz{0},predictedHz{0};
std::atomic<const char*> preference{"system rate"};

struct DisplayRate {
    PFN_xrEnumerateDisplayRefreshRatesFB enumerate=nullptr;
    PFN_xrGetDisplayRefreshRateFB get=nullptr;
    PFN_xrRequestDisplayRefreshRateFB request=nullptr;
    XrSession session=XR_NULL_HANDLE;
    float desired=0,original=0;
    bool requested=false,available=false;
    bool extensionPresent(){
        uint32_t n=0;
        if(XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr,0,&n,nullptr))||!n||n>4096)return false;
        std::vector<XrExtensionProperties> ext(n,XrExtensionProperties{XR_TYPE_EXTENSION_PROPERTIES});
        if(XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr,n,&n,ext.data())))return false;
        for(const auto& e:ext)
            if(!std::strcmp(e.extensionName,XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME))return true;
        return false;
    }
    float read(){
        float hz=0;
        if(get&&XR_SUCCEEDED(get(session,&hz))&&std::isfinite(hz)&&hz>0){
            reportedHz=hz;
            return hz;
        }
        return 0;
    }
    void init(XrInstance instance,XrSession xr,bool supported){
        session=xr;
        const int hz=preferredHz;
        preference=hz?"rate control unavailable":"system rate";
        if(!supported)return;
        auto resolve=[&](const char* name,auto& fn){
            PFN_xrVoidFunction p=nullptr;
            if(XR_FAILED(xrGetInstanceProcAddr(instance,name,&p))||!p)return false;
            fn=reinterpret_cast<std::remove_reference_t<decltype(fn)>>(p);
            return true;
        };
        if(!resolve("xrGetDisplayRefreshRateFB",get))return;
        read();
        if(!hz||!resolve("xrEnumerateDisplayRefreshRatesFB",enumerate)||
           !resolve("xrRequestDisplayRefreshRateFB",request))return;
        uint32_t n=0;
        if(XR_FAILED(enumerate(session,0,&n,nullptr))||!n||n>256)return;
        std::vector<float> rates(n);
        if(XR_FAILED(enumerate(session,n,&n,rates.data())))return;
        for(float f:rates)if(std::abs(f-hz)<.01f){desired=f;available=true;break;}
        preference=available?"waiting for focus":"preferred rate unsupported";
    }
    void focus(){
        original=read();
        if(!available)return;
        if(!original){preference="initial rate unknown";return;}
        if(std::abs(original-desired)<.01f){preference="preferred rate already active";return;}
        requested=XR_SUCCEEDED(request(session,desired));
        preference=requested?(desired>100?"120 Hz requested":"90 Hz requested"):"rate request declined";
        read();
    }
    void restore(){
        if(!requested)return;
        requested=false;
        // Respect a later change by the system. Cancel an outstanding request
        // or restore the actual rate that was active when this app got focus.
        float current=read();
        if(current>0&&std::abs(current-desired)<.01f)request(session,original);
        else if(!current||std::abs(current-original)<.01f)request(session,0);
        read();
        preference="system rate";
    }
};

// Suppress a held control until released after initial acquisition, loss of
// tracking, a cockpit switch or recenter. Use hysteresis around the detent.
struct Button {
    bool armed=false,pressed=false;
    bool update(float amount){
        if(amount<=.4f){armed=true;pressed=false;}
        else if(amount>=.6f&&armed)pressed=true;
        return pressed;
    }
};
struct Controller {
    XrPath path=XR_NULL_PATH;
    XrSpace aim=XR_NULL_HANDLE;
    Button pull,grasp;
    bool buzzing=false;
};
struct ControllerActions {
    XrInstance instance=XR_NULL_HANDLE;
    XrSession session=XR_NULL_HANDLE;
    XrActionSet set=XR_NULL_HANDLE;
    XrAction point=XR_NULL_HANDLE,press=XR_NULL_HANDLE,hold=XR_NULL_HANDLE,buzz=XR_NULL_HANDLE;
    Controller controller[2];
    bool attached=false,active=false;
    uint64_t epoch=0;
    static const char* side(int i){return i?"/user/hand/right":"/user/hand/left";}
    bool action(XrAction& a,const char* name,const char* label,XrActionType type){
        XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
        std::snprintf(info.actionName,sizeof(info.actionName),"%s",name);
        std::snprintf(info.localizedActionName,sizeof(info.localizedActionName),"%s",label);
        XrPath paths[]={controller[0].path,controller[1].path};
        info.actionType=type;info.countSubactionPaths=2;info.subactionPaths=paths;
        return XR_SUCCEEDED(xrCreateAction(set,&info,&a));
    }
    bool profile(const char* profileName,const char* trigger,const char* grip){
        XrInteractionProfileSuggestedBinding info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        if(XR_FAILED(xrStringToPath(instance,profileName,&info.interactionProfile)))return false;
        XrActionSuggestedBinding paths[8]{};
        unsigned n=0;
        for(int i=0;i<2;++i){
            auto bind=[&](XrAction a,const char* component){
                if(!a||!component)return true;
                char name[128];std::snprintf(name,sizeof name,"%s%s",side(i),component);
                XrPath path=XR_NULL_PATH;
                if(XR_FAILED(xrStringToPath(instance,name,&path)))return false;
                paths[n++]={a,path};return true;
            };
            if(!bind(point,"/input/aim/pose")||!bind(press,trigger)||
               !bind(hold,grip)||!bind(buzz,"/output/haptic"))return false;
        }
        info.suggestedBindings=paths;info.countSuggestedBindings=n;
        return XR_SUCCEEDED(xrSuggestInteractionProfileBindings(instance,&info));
    }
    void init(XrInstance xr,XrSession sess){
        instance=xr;session=sess;
        XrActionSetCreateInfo info{XR_TYPE_ACTION_SET_CREATE_INFO};
        std::strcpy(info.actionSetName,"cockpit");
        std::strcpy(info.localizedActionSetName,"Flight Deck cockpit");
        if(XR_FAILED(xrCreateActionSet(instance,&info,&set)))return;
        for(int i=0;i<2;++i)
            if(XR_FAILED(xrStringToPath(instance,side(i),&controller[i].path)))return;
        if(!action(point,"point","Aim at a control",XR_ACTION_TYPE_POSE_INPUT)||
           !action(press,"trigger","Operate a control",XR_ACTION_TYPE_FLOAT_INPUT)||
           !action(hold,"grip","Grip a control",XR_ACTION_TYPE_FLOAT_INPUT))return;
        action(buzz,"pulse","Cockpit feedback",XR_ACTION_TYPE_VIBRATION_OUTPUT);
        // The runtime converts click paths to 0 or 1 on float actions.
        const char* t="/input/trigger/value",*g="/input/squeeze/value",*c="/input/squeeze/click";
        bool supported=profile("/interaction_profiles/khr/simple_controller","/input/select/click",nullptr);
        supported|=profile("/interaction_profiles/oculus/touch_controller",t,g);
        supported|=profile("/interaction_profiles/valve/index_controller",t,g);
        supported|=profile("/interaction_profiles/htc/vive_controller",t,c);
        supported|=profile("/interaction_profiles/microsoft/motion_controller",t,c);
        if(!supported)return;
        XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
        attach.countActionSets=1;attach.actionSets=&set;
        if(XR_FAILED(xrAttachSessionActionSets(session,&attach)))return;
        for(auto& c:controller){
            XrActionSpaceCreateInfo space{XR_TYPE_ACTION_SPACE_CREATE_INFO};
            space.action=point;space.subactionPath=c.path;space.poseInActionSpace.orientation.w=1;
            if(XR_SUCCEEDED(xrCreateActionSpace(session,&space,&c.aim)))attached=true;
        }
        std::lock_guard<std::mutex> guard(published.lock);
        published.available=attached;
    }
    void pulse(Controller& c,float amount){
        if(!buzz||(!c.buzzing&&amount<=0))return;
        XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};
        info.action=buzz;info.subactionPath=c.path;
        if(amount<=0){xrStopHapticFeedback(session,&info);c.buzzing=false;return;}
        XrHapticVibration p{XR_TYPE_HAPTIC_VIBRATION};
        p.duration=24000000;p.amplitude=amount;p.frequency=XR_FREQUENCY_UNSPECIFIED;
        c.buzzing=XR_SUCCEEDED(xrApplyHapticFeedback(session,&info,
                    reinterpret_cast<const XrHapticBaseHeader*>(&p)));
    }
    void reset(Controller& c){c.pull={};c.grasp={};pulse(c,0);}
    void suspend(){
        if(!active)return;
        active=false;
        for(auto& c:controller)reset(c);
        std::lock_guard<std::mutex> guard(published.lock);
        published.clear();
    }
    void close(){
        suspend();
        for(auto& c:controller)if(c.aim)xrDestroySpace(c.aim);
        attached=false;
    }
    float amount(XrAction action,XrPath side){
        XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};
        info.action=action;info.subactionPath=side;
        XrActionStateFloat state{XR_TYPE_ACTION_STATE_FLOAT};
        if(XR_FAILED(xrGetActionStateFloat(session,&info,&state))||!state.isActive||
           !std::isfinite(state.currentState))return -1;
        return std::fmin(1.f,std::fmax(0.f,state.currentState));
    }
    Hand sample(Controller& c,XrTime when,XrSpace local,const XrPosef& centre){
        Hand hand;
        if(!c.aim)return hand;
        XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};
        info.action=point;info.subactionPath=c.path;
        XrActionStatePose state{XR_TYPE_ACTION_STATE_POSE};
        if(XR_FAILED(xrGetActionStatePose(session,&info,&state))||!state.isActive)return hand;
        XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
        constexpr auto tracked=poseValid|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT|XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
        if(XR_FAILED(xrLocateSpace(c.aim,local,when,&location))||
           (location.locationFlags&tracked)!=tracked)return hand;
        XrView view{XR_TYPE_VIEW};
        view.pose=location.pose;
        const Eye ray=relativeEye(centre,view);
        hand.tracked=true;hand.origin=ray.origin;hand.direction=ray.forward;
        float pull=amount(press,c.path),squeeze=amount(hold,c.path);
        if(pull>=0)hand.trigger=c.pull.update(pull);else c.pull={};
        if(squeeze>=0){
            hand.grip=c.grasp.update(squeeze);
            if(c.grasp.armed)hand.squeeze=squeeze;
        }else c.grasp={};
        return hand;
    }
    void update(XrTime when,XrSpace local,const XrPosef& centre){
        if(!attached)return;
        uint64_t version;bool enabled;
        {
            std::lock_guard<std::mutex> guard(published.lock);
            published.expire();
            version=published.epoch;enabled=published.enabled&&published.focused;
        }
        if(!enabled){suspend();return;}
        if(version!=epoch){for(auto& c:controller)reset(c);epoch=version;}
        XrActiveActionSet binding{set,XR_NULL_PATH};
        XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};
        sync.countActiveActionSets=1;sync.activeActionSets=&binding;
        if(xrSyncActions(session,&sync)!=XR_SUCCESS){suspend();return;}
        active=true;
        Hands out;
        for(int i=0;i<2;++i){
            out.hand[i]=sample(controller[i],when,local,centre);
            if(!out.hand[i].tracked)reset(controller[i]);
        }
        float strength[2]{};
        {
            std::lock_guard<std::mutex> guard(published.lock);
            if(version!=published.epoch||!published.enabled||!published.focused)return;
            out.serial=published.sample.serial+1;
            published.sample=out;published.when=Clock::now();
            for(int i=0;i<2;++i){
                if(out.hand[i].tracked)strength[i]=published.pulses[i];
                published.pulses[i]=0;
            }
        }
        for(int i=0;i<2;++i)if(strength[i]>0)pulse(controller[i],strength[i]);
    }
};
