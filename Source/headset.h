// Flight Deck integrated headset bridge. GPL-2.0-or-later.
#pragma once
#include "scene3.h"
#include <d3d11.h>
namespace headset {
struct Eye {
 vc::Point origin{},right{1,0,0},up{0,1,0},forward{0,0,1}; // camera basis in aircraft frame (+Z forward), metres
 float leftTan=-1,rightTan=1,downTan=-1,upTan=1; // signed, relative to each eye
};
using DrawPair=bool(*)(ID3D11Device*,const Eye eyes[2],ID3D11Texture2D* const images[2],DXGI_FORMAT format);
using Release=void(*)(); // call on worker thread before releasing D3D device
void start(DrawPair draw,Release release); // starts a new worker
void recenter(); 
void stop(); // joins worker
const char* status(); // thread-safe string literals for window title
struct Hand {
 vc::Point origin{},direction{0,0,1}; // metres and a unit ray in cockpit coordinates
 bool tracked=false,trigger=false,grip=false;
 float squeeze=0; // analogue grip, from zero to one
};
struct Hands {
 Hand hand[2]; // left, right
 uint64_t serial=0;
};
Hands hands(); // latest snapshot, safe on the game thread or in DrawPair
void enableHands(bool enabled); // disable on leaving the 3D cockpit
void haptic(int side,float strength=.4f); // short optional pulse
void requestHz(int hz); // before start, 0 follows the runtime, 90 or 120 requests a supported rate
float refreshHz(); // current rate reported by the runtime, or zero when unknown
const char* diagnostics(); // thread-local text, valid until next call on this thread
}

