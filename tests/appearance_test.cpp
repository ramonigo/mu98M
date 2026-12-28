#include "RavenAppearance.h"
#include <cassert>
int main(){using namespace RavenAppearance;
 for(int level=1;level<=50;++level)assert(Stage(FromPreviewItemLevel(PreviewItemLevel(level)))==Stage(level));
 assert(Mesh(19)==2&&Mesh(20)==1&&Mesh(39)==1&&Mesh(40)==0);
 auto hand=Anchor({0,0,0},{-40,20,100},1,false);assert(hand.x<-40&&hand.y>20&&hand.z==104);
 auto hover=Anchor({0,0,0},{-40,20,100},1,true);assert(hover.x==-40&&hover.y==-120&&hover.z==245);
 auto rotated=Anchor({0,0,0},{-40,20,100},1,true,90);assert(rotated.x>99.9f&&rotated.y>19.9f);
 auto mirror=Anchor({0,0,0},{40,-20,100},1,false);assert(mirror.x==-hand.x&&mirror.y==-hand.y);
 for(int i=0;i<1000;++i){auto orbit=PreviewOrbit(hover,i*.02f,1);const float dx=orbit.x-hover.x,dy=orbit.y-hover.y;
 assert(dx*dx+dy*dy<=324.01f);assert(std::abs(orbit.z-hover.z)<=3.001f);}
 auto start=PreviewOrbit(hover,0,1),end=PreviewOrbit(hover,8,1);assert(std::abs(start.x-end.x)<.001f&&std::abs(start.y-end.y)<.001f);
}
