#include "RavenAppearance.h"
#include <cassert>
int main(){using namespace RavenAppearance;
 for(int level=1;level<=50;++level)assert(Stage(FromPreviewItemLevel(PreviewItemLevel(level)))==Stage(level));
 assert(Mesh(19)==2&&Mesh(20)==1&&Mesh(39)==1&&Mesh(40)==0);
 auto hand=Anchor({0,0,0},{-40,20,100},1,false);assert(hand.x<-40&&hand.y>20&&hand.z==112);
 auto hover=Anchor({0,0,0},{-40,20,100},1,true);assert(hover.x==-40&&hover.y==-90&&hover.z==175);
 auto rotated=Anchor({0,0,0},{-40,20,100},1,true,90);assert(rotated.x>69.9f&&rotated.y>19.9f);
 auto mirror=Anchor({0,0,0},{40,-20,100},1,false);assert(mirror.x==-hand.x&&mirror.y==-hand.y);
}
