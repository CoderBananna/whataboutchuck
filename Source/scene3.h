// Virtual cockpit exchange format. GPL-2.0-or-later.
#pragma once
#include <cstdint>
#include <vector>
#include <memory>
namespace vc {
struct Point {float x=0,y=0,z=0,u=0,v=0;};
struct Face {
 std::vector<Point> points;
 uint32_t rgb=0xffffff;
 int texture=0; // 0 solid, 1 current 1280x800 cockpit (opaque), 2 static Photo (alpha), 3 original live 1280x800 VGA-scaled, 4 skin
 int alpha=255;
 // A vapour quad can share the aircraft's existing motion vector. Store
 // the first aircraft face plus one, and a blend for each end of the quad.
 uint16_t wakeSource=0;
 uint8_t wakeFront=0,wakeBack=0;
};
struct Track { uint32_t id,first,end; Point centre; bool onRail=false; int level=-1; };
struct Shadow {uint32_t id;Point at;float cosine,sine,width;int tile;};
struct Cloud {Point centre; float radius; uint32_t rgb;}; struct Scene { std::vector<Cloud> clouds;
 std::vector<Shadow> shadows;
 std::shared_ptr<const std::vector<uint32_t>> shadowMap;
 std::vector<Track> tracks;
 // Local to the pilot's fixed airframe, never the zoomable world camera.
 std::vector<Face> seatVapour;
 std::vector<Face> faces; // 2 points = line, 3 or more = triangle fan
 Point up={0,1,0};
 bool valid=false;
 int serial=0,terrainRevision=0;bool cloudSwitch=false;
 bool sun=false,simple=false,blendHorizon=true,blasts=true,referenceGrid=false;
 int detail=2;
 float fx=256,fy=256,cx=160.5f,cy=67.5f; // game projection in 320x200 units
 Point eastDir={1,0,0}, northDir={0,0,1}; float height=0,east=0,north=0; float units=1.f; // camera-space units per metre (used only for leaning)
};
// Menu items 0300–0307, English VGA release. 0xf0fe means permission
// to draw the highest aircraft detail, hence the inverted Simple toggle.
constexpr int skinCols=6,skinRows=3,skinW=512*skinCols,skinH=512*skinRows;
inline bool sunGlare=true;
inline bool samPass=false; // Flight Deck only. No game-side projectile or hits.
inline bool periodGrid=false;
inline void preferences(Scene& scene,const uint8_t* ds){
 scene.detail=ds[0xf108]<=2?ds[0xf108]:2;
 scene.simple=!ds[0xf0fe];
 scene.blendHorizon=ds[0x781]!=0;
 scene.blasts=ds[0xc31e]!=0;
 scene.referenceGrid=periodGrid;
}
}



