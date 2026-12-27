// High resolution world and live cockpit, Flight Deck GPL-2.0-or-later.
#pragma once
#include "scene3.h"
namespace visor {
struct Pose { float yaw=0,pitch=0,x=0,y=0,z=0; };
struct Pointer {vc::Point start{},end{};bool visible=false,over=false,down=false;};
struct Frame {
 const vc::Scene *ground,*planes;
 const std::vector<vc::Face> *cockpit;
 const uint32_t *panel,*photo,*skin;
 int revision;
 bool seat,sight,stereo;
 const uint32_t* source=nullptr;
 int plane=0;
 const uint32_t* materials=nullptr;
 Pose snap{};
 Pointer pointers[2]{};
 bool defer=false;
 int fixed=0;
 float blackout=0;
 bool ring=false;float pipX=0,pipY=0;
 const std::vector<vc::Face>* guidance=nullptr,*fractures=nullptr;
 const std::vector<vc::Face>* hud=nullptr,*insets=nullptr;
 const uint32_t* cards=nullptr;
 bool samePanel=false,bullets=false,exterior=false;
 const std::vector<vc::Track>* guideTracks=nullptr;
 uint32_t sightColour=0xffff55;
 float barX=0,barY=0;
 float redout=0,peripheral=0;
};
bool hangar(const std::vector<vc::Face>& hall,const std::vector<vc::Face>& actors,const std::vector<uint32_t>& atlas,const std::vector<uint32_t>& portrait,int revision,const Pose& pose,int set,float fade,uint32_t* dest,bool defer);
bool display(const Frame&,const Pose&,uint32_t* dest);
void flat(const uint32_t*,int width,int height);
bool openWindow(void* window,int hz,bool measure=false);
void present(const uint32_t* hud,int width,int height,bool active,int capture=0);
bool windowOK();
void prepareFlat();
void wantXR(bool);
void centreXR();
void shutdown();
const char *state();
}
