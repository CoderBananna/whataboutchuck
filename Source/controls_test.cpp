#define SDL_MAIN_HANDLED
#include "controls.h"
#include <cassert>
#include <vector>
#include <cstdio>
#include <algorithm>
using namespace std;
vector<int> sent;
void emit(int key, bool down) { sent.push_back(down ? key : -key); }
struct Virtual {
    SDL_Joystick *j;
    int index;
    void attach(bool pad = false, const char* s="Test Stick") {
        SDL_VirtualJoystickDesc d{};
        d.version=SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        d.naxes=6; d.nbuttons=16; d.nhats=1; d.name=s;
        d.type=pad?SDL_JOYSTICK_TYPE_GAMECONTROLLER:SDL_JOYSTICK_TYPE_FLIGHT_STICK;
        index = SDL_JoystickAttachVirtualEx(&d);
        assert(index>=0); j=SDL_JoystickOpen(index);assert(j);
    }
    void axis(int k,int x){assert(!SDL_JoystickSetVirtualAxis(j,k,x));}
    void button(int k,int x){assert(!SDL_JoystickSetVirtualButton(j,k,x));}
    void hat(int x){assert(!SDL_JoystickSetVirtualHat(j,0,x));}
    void detach(){
        auto id = SDL_JoystickInstanceID(j);
        int n=SDL_NumJoysticks(),i=0;
        while(i<n && SDL_JoystickGetDeviceInstanceID(i)!=id)++i;
        assert(i<n);SDL_JoystickClose(j);
        assert(!SDL_JoystickDetachVirtual(i));
    }
};
void frame(bool focus=true){
    SDL_Event e{};while(SDL_PollEvent(&e))controls::event(e);
    controls::poll(focus);
}
int main(){
    SDL_SetMainReady();assert(!SDL_Init(SDL_INIT_EVENTS|SDL_INIT_GAMECONTROLLER));
    controls::keys(emit);
    int base=SDL_NumJoysticks();
    controls::open(true,base,false,0,false);
    assert(!controls::connected());
    Virtual a,b;
    a.attach();frame();assert(controls::connected() && !controls::gamepad());
    b.attach(true,"Test pad");frame();
    auto names=controls::list();printf("Devices\n%s\n",names.c_str());
    assert(std::count(names.begin(),names.end(),'\n')==base+1);
    assert(names.find("Test Stick\nTest pad")!=string::npos);
    assert(controls::name()=="Test Stick");
    a.axis(0,-32768);a.axis(1,32767);a.button(0,1);a.button(1,1);a.hat(SDL_HAT_RIGHTUP);frame();frame();
    assert(controls::axis(0)==-32768 && controls::axis(1)==32767);
    assert(controls::button(0) && controls::button(1) && !controls::button(2));
    assert(controls::axis(-1)==0 && controls::rawAxis(3)==0);
    assert((sent==vector<int>{RETROK_UP,RETROK_RIGHT}));
    frame(false);
    assert((sent==vector<int>{RETROK_UP,RETROK_RIGHT,-RETROK_UP,-RETROK_RIGHT}));
    assert(!controls::button(0) && !controls::button(1) && !controls::axis(0) && !controls::rawAxis(1));
    a.hat(0);a.button(2,1);a.button(3,1);frame();
    assert(sent.back()==RETROK_ESCAPE);
    a.button(2,0);a.button(3,0);frame();
    assert(sent.back()==-RETROK_ESCAPE);
    puts("PASS hotplug, device list, raw X/Y, both buttons, hat, menu keys and release on blur");
    controls::open(true,a.index,false,12,true);
    a.axis(0,3600);a.axis(1,-32768);frame();assert(controls::axis(1)==32767 && controls::axis(0)==0 && controls::rawAxis(0)==3600);
    a.axis(0,-4200);a.axis(1,1024);frame();assert(controls::axis(1)==0 && controls::axis(0)==-4200);
    controls::open(true,a.index,true,12,false);
    a.axis(0,32000);a.axis(1,7100);frame();assert(controls::axis(0)==32000 && !controls::axis(1));
    a.axis(0,-9000);a.axis(1,0);frame();assert(!controls::axis(0));
    a.axis(0,-32768);a.axis(1,32767);frame();assert(controls::axis(0)==-32768 && controls::axis(1)==32767);
    a.axis(0,0);a.axis(1,6500);frame();assert(controls::axis(1)>0 && controls::axis(1)<6500);
    puts("PASS deadzone, inversion, Flight Deck roll, snap-back, full diagonal and pitch response");
    controls::open(true,b.index,false,0,false);frame();assert(controls::gamepad());
    b.axis(SDL_CONTROLLER_AXIS_LEFTX,8192);b.axis(SDL_CONTROLLER_AXIS_LEFTY,-5000);
    b.button(SDL_CONTROLLER_BUTTON_A,1);b.button(SDL_CONTROLLER_BUTTON_B,1);
    b.button(SDL_CONTROLLER_BUTTON_DPAD_LEFT,1);b.button(SDL_CONTROLLER_BUTTON_BACK,1);b.button(SDL_CONTROLLER_BUTTON_START,1);sent.clear();frame();
    assert(controls::axis(0)==8192 && controls::axis(1)==-5000);
    assert(controls::button(0) && controls::button(1));assert((sent==vector<int>{RETROK_LEFT,RETROK_RETURN,RETROK_ESCAPE}));
    b.button(SDL_CONTROLLER_BUTTON_A,0);b.button(SDL_CONTROLLER_BUTTON_B,0);frame();
    assert(!controls::button(0)&&!controls::button(1));
    b.axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,32767);b.axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);frame();
    assert(controls::button(0)&&controls::button(1));
    b.axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,-32768);frame();assert(!controls::button(0)&&controls::button(1));
    puts("PASS gamepad stick, D-pad, Start/Back, face buttons and both triggers");
    sent.clear(); b.detach();frame();
    assert(!controls::connected() && !controls::button(1) && !controls::axis(1));assert((sent==vector<int>{-RETROK_LEFT,-RETROK_RETURN,-RETROK_ESCAPE}));
    SDL_Delay(520);frame();assert(!controls::connected());
    a.detach();frame();
    b.attach(true,"Test pad");frame();assert(controls::connected() && controls::gamepad() && controls::name()=="Test pad");
    b.button(SDL_CONTROLLER_BUTTON_B,1);frame();assert(controls::button(1));
    controls::open(false,-1,false,0,false);frame();assert(!controls::connected() && !controls::button(1));
    b.detach();frame();controls::close();
    SDL_Quit();puts("PASS removal clears all outputs, no handoff to unrelated controller, reconnect with new index, disabled mode");
}
