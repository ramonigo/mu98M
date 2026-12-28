#include "RavenMotion.h"
#include <cassert>
#include <cstdio>
using namespace RavenMotion;
int main() {
    const Vec owner{},hand{45,-20,130};
    Motion bird;bird.Reset(owner,hand,true);
    Vec before=bird.position;
    bird.Step(1.f/60,owner,hand,false);
    assert(bird.phase==Phase::Takeoff && Length(bird.position-before)<2);
    for(int i=0;i<720;i++) bird.Step(1.f/60,owner,hand,false);
    assert(bird.phase==Phase::Orbit);
    Vec walkingOwner=owner;
    for(int i=0;i<180;i++) {
        walkingOwner.x+=3;
        bird.Step(1.f/60,walkingOwner,walkingOwner+hand,false);
    }
    assert(bird.phase==Phase::Follow && bird.position.x<walkingOwner.x);
    const float followOrbit=bird.orbit;
    for(int i=0;i<60;i++) {walkingOwner.x+=3;bird.Step(1.f/60,walkingOwner,walkingOwner+hand,false);}
    assert(bird.phase==Phase::Follow && bird.orbit==followOrbit);
    for(int i=0;i<500;i++) bird.Step(1.f/60,walkingOwner,walkingOwner+hand,false);
    assert(bird.phase==Phase::Orbit);
    // Movement cannot cancel a live light attack or ground rush.
    bird.Attack(walkingOwner+Vec{250,20,65},58);
    for(int i=0;i<20;i++) {walkingOwner.x+=1;bird.Step(1.f/60,walkingOwner,walkingOwner+hand,false);}
    assert(bird.phase==Phase::Approach || bird.phase==Phase::Charge);
    bird.Attack(walkingOwner+Vec{250,20,65},59);
    for(int i=0;i<12;i++) {walkingOwner.x+=1;bird.Step(1.f/60,walkingOwner,walkingOwner+hand,false);assert(bird.phase==Phase::Strike);}
    bird.Reset(owner,hand,false);
    for(int i=0;i<600;i++) bird.Step(1.f/60,owner,hand,false);
    bird.Attack({200,20,65},58);
    assert(bird.phase==Phase::Charge);
    for(int i=0;i<240 && bird.phase!=Phase::Charge;i++) bird.Step(1.f/60,owner,hand,false);
    assert(bird.phase==Phase::Charge);
    const Vec held=bird.position;const float orbit=bird.orbit,clock=bird.animationTime;
    for(int i=0;i<48;i++) bird.Step(1.f/60,owner,hand,false);
    assert(Length(bird.position-held)<.001f && bird.orbit==orbit);
    assert(bird.animationTime>clock+.79f && bird.Action()==0);
    float fastestReturn=0;
    for(int i=0;i<600;i++) {
        before=bird.position;bird.Step(1.f/60,owner,hand,false);
        fastestReturn=(std::max)(fastestReturn,Length(bird.position-before)*60);
    }
    assert(fastestReturn<660 && bird.phase==Phase::Orbit);
    bird.Attack({250,-50,65},57);
    for(int i=0;i<360;i++) {
        before=bird.position;Phase old=bird.phase;
        bird.Step(1.f/60,owner,hand,false);
        if(old==Phase::Return || old==Phase::Orbit) assert(Length(bird.position-before)<17);
    }
    assert(bird.phase==Phase::Orbit);
    for(int cycle=0;cycle<4;cycle++) {
        for(int i=0;i<400;i++) bird.Step(1.f/60,owner,hand,true);
        assert(bird.phase==Phase::Perch && Length(bird.position-hand)<.001f);
        before=bird.position;bird.Step(1.f/60,owner,hand,false);
        assert(Length(bird.position-before)<2);
        for(int i=0;i<500;i++) bird.Step(1.f/60,owner,hand,false);
    }
    // Landing must finish while the owner's hand keeps moving.
    bird.Reset(owner,hand,false);Vec movingOwner=owner;
    for(int i=0;i<36;i++) {movingOwner.x+=5;bird.Step(1.f/60,movingOwner,movingOwner+hand,true);}
    assert(bird.phase==Phase::Perch && Length(bird.position-(movingOwner+hand))<.001f);
    Frames sample=Sample(.1f,4,7);
    assert(sample.previous==0 && sample.current>1.69f && sample.current<1.71f);
    for(float t=0;t<20;t+=.001f) {
        sample=Sample(t,4,7);assert(sample.current>=0 && sample.current<4);
        assert(int(sample.current)==(int(sample.previous)+1)%4);
    }
    std::puts("PASS: takeoff/landing continuous; magic holds position with animation; return bounded; BMD frames interpolate.");
    std::printf("Maximum post-magic speed %.1f units/s\n",fastestReturn);
}
