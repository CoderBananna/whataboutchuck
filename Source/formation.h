#pragma once
#include <cstdint>

namespace formation {
// Rendering contract independent of the simulator, network encoding and art pack.
// Right/up/forward world coordinates (m), local attitude (rad), normalised controls.
// Model order Mustang, Fw 190, Sabre, MiG-15, Phantom, MiG-21.
struct Pose {
    float x=0,y=0,z=0,yaw=0,pitch=0,roll=0;
    float gear=0,flaps=0,brake=0,throttle=0,aileron=0,elevator=0,rudder=0;
    uint32_t model=0,stores=0,map=0;
    uint32_t tick=0; // Sender simulation clock, 256 Hz.
};
struct Peer {
    Pose pose;
    uint32_t id=0,slot=0;
};
}
