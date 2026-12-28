#pragma once
#include <cmath>
namespace RavenAppearance {
constexpr int Stage(int level) { return level>=40?2:level>=20?1:0; }
// Existing preview item-level field transports appearance only, never stored item stats.
constexpr int PreviewItemLevel(int level) { return Stage(level)==2?11:Stage(level)==1?7:0; }
constexpr int FromPreviewItemLevel(int level) { return level>=11?40:level>=7?20:1; }
constexpr int Mesh(int level) { return 2-Stage(level); }
struct Point { float x,y,z; };
inline Point Anchor(Point owner,Point hand,float scale,bool mountedPreview,float facingDegrees=0) {
    if(mountedPreview) {
        const float radians=facingDegrees*0.01745329252f;
        return {hand.x+std::sin(radians)*110.0f*scale,
                hand.y-std::cos(radians)*110.0f*scale,hand.z+115.0f*scale};
    }
    float dx=hand.x-owner.x,dy=hand.y-owner.y;
    const float length=std::sqrt(dx*dx+dy*dy);
    if(length>0.001f) { dx/=length;dy/=length; } else { dx=1;dy=0; }
    const float clearance=(mountedPreview?52.0f:18.0f)*scale;
    return {hand.x+dx*clearance,hand.y+dy*clearance,
            hand.z+(mountedPreview?58.0f:12.0f)*scale};
}
inline Point PreviewOrbit(Point center,float seconds,float scale) {
    const float angle=seconds*0.7853981634f; // One small circle every eight seconds.
    return {center.x+std::cos(angle)*18.0f*scale,
            center.y+std::sin(angle)*18.0f*scale,
            center.z+std::sin(angle*2)*3.0f*scale};
}
}
