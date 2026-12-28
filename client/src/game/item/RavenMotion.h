#pragma once
#include <algorithm>
#include <cmath>

// The pet owns its flight state; no destination depends on the wall clock.
namespace RavenMotion {
struct Vec {
    float x=0,y=0,z=0;
    Vec operator+(Vec b) const {return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b) const {return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float s) const {return {x*s,y*s,z*s};}
};
inline float Length(Vec p) {return std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);}
inline Vec Limit(Vec p,float maximum) {
    const float n=Length(p);return n>maximum?p*(maximum/n):p;
}
inline Vec Curve(Vec a,Vec b,Vec c,Vec d,float t) {
    const float u=1-t;return a*(u*u*u)+b*(3*u*u*t)+c*(3*u*t*t)+d*(t*t*t);
}
inline float StrikeDuration(int skill) {return skill==59?.36f:.4f;}
enum class Phase {Perch,Takeoff,Follow,Orbit,Strike,Escape,Return,Approach,Charge,Land};
struct Motion {
    Vec position{},velocity{},launch{},launchVelocity{},aim{};
    Phase phase=Phase::Perch;
    float age=0,orbit=0,animationTime=0;
    int skill=57;
    bool initialized=false;
    Vec previousOwner{},followDirection{0,-1,0};
    float movingHold=0,idleTimer=0,flightHeading=0,flightSpeed=90;
    unsigned idleSeed=73;
    Vec idleGoal{};
    float Random() {idleSeed=idleSeed*1664525u+1013904223u;return float((idleSeed>>8)&65535)/65535.0f;}
    void Change(Phase next) {phase=next;age=0;}
    void Reset(Vec owner,Vec hand,bool perched) {
        *this=Motion{};initialized=true;
        position=perched?hand:owner+Vec{150,0,220};
        phase=perched?Phase::Perch:Phase::Return;
        previousOwner=owner;idleSeed+=unsigned(std::abs(owner.x*3+owner.y*7));
    }
    void Attack(Vec target,int type) {
        if (!initialized || phase==Phase::Perch || phase==Phase::Land) return;
        launch=position;launchVelocity=velocity;aim=target;skill=type;
        Change(type==58?(Length(target-position)<=850?Phase::Charge:Phase::Approach):Phase::Strike);
        if (phase==Phase::Charge) velocity={};
    }
    void Steer(Vec target,float speed,float dt,float acceleration=1800) {
        Vec desired=Limit((target-position)*3.5f,speed);
        velocity=velocity+Limit(desired-velocity,acceleration*dt);
        position=position+velocity*dt;
    }
    void Substep(float dt,Vec owner,Vec hand,bool perched) {
        if (perched && phase!=Phase::Perch && phase!=Phase::Land) {launch=position;launchVelocity=velocity;Change(Phase::Land);}
        if (!perched && (phase==Phase::Perch || phase==Phase::Land)) {
            orbit=std::atan2(position.y-owner.y,position.x-owner.x);
            Change(Phase::Takeoff);
        }
        age+=dt;animationTime+=dt;
        if (movingHold>0 && (phase==Phase::Orbit || phase==Phase::Return)) Change(Phase::Follow);
        switch (phase) {
        case Phase::Perch:position=hand;velocity={};break;
        case Phase::Takeoff: {
            Vec target=movingHold>0?owner-followDirection*180+Vec{0,0,230}:
                owner+Vec{std::cos(orbit)*220,std::sin(orbit)*220,270};
            Steer(target,430,dt);
            if (Length(target-position)<40) Change(movingHold>0?Phase::Follow:Phase::Return);
            break;
        }
        case Phase::Follow: {
            Vec side{-followDirection.y,followDirection.x,0};
            Steer(owner-followDirection*180+side*60+Vec{0,0,230},550,dt,700);
            if (movingHold<=0) Change(Phase::Return);
            break;
        }
        case Phase::Land: {
            // Time-bounded approach to a moving hand; never chase it indefinitely.
            const float t=(std::min)(age/.45f,1.0f);
            const Vec before=position;
            position=Curve(launch,launch+Limit(launchVelocity,300)*.1f,hand,hand,t);
            velocity=(position-before)*(1/dt);
            if (t>=1) {position=hand;velocity={};Change(Phase::Perch);}
            break;
        }
        case Phase::Orbit: {
            // Classic CSPetDarkSpirit flight: radius 150, low cruise speed inside,
            // owner-seeking outside and occasional course changes. Adapted to seconds.
            Vec delta=owner-position;delta.z=0;const float distance=Length(delta);
            const float desired=std::atan2(delta.y,delta.x);
            if (distance>=150) {
                float turn=std::remainder(desired-flightHeading,6.2831853f);
                flightHeading+=std::clamp(turn,-2.18f*dt,2.18f*dt);
            }
            idleTimer-=dt;
            if (idleTimer<=0) {
                const float speed=distance>=150?320+Random()*157.5f:80+Random()*17.5f;
                flightSpeed=(flightSpeed+speed)*.5f;
                if (distance<150) flightHeading+=Random()*1.0297f;
                idleTimer=.8f+Random()*.6f;
            }
            const float height=owner.z+250;
            Vec desiredVelocity{std::cos(flightHeading)*flightSpeed,std::sin(flightHeading)*flightSpeed,
                std::clamp((height-position.z)*.8f,-35.0f,35.0f)};
            velocity=velocity+Limit(desiredVelocity-velocity,180*dt);
            position=position+velocity*dt;break;
        }
        case Phase::Strike: {
            const float duration=StrikeDuration(skill);
            const float t=(std::min)(age/duration,1.0f);
            Vec direction=aim-launch;direction.z=0;
            const float distance=Length(direction);
            direction=distance>1?direction*(1/distance):Vec{0,-1,0};
            Vec end=aim+direction*75+Vec{0,0,10};
            Vec control=skill==59?launch+direction*(distance*.35f)+Vec{0,0,-100}:
                launch+launchVelocity*(duration/3)+Vec{0,0,30};
            Vec before=position;
            position=Curve(launch,control,aim-direction*65+Vec{0,0,15},end,t);
            velocity=(position-before)*(1/dt);
            if (age>=duration) {
                velocity=Limit(velocity,900);velocity.z=(std::max)(velocity.z,220.0f);
                Change(Phase::Escape);
            }
            break;
        }
        case Phase::Escape:
            position=position+velocity*dt;
            if (age>=.25f) Change(Phase::Return);
            break;
        case Phase::Approach: {
            Vec direction=launch-aim;direction.z=0;
            const float length=Length(direction);
            direction=length>1?direction*(1/length):Vec{0,1,0};
            Vec target=aim+direction*160+Vec{0,0,160};
            Steer(target,800,dt);
            if (Length(target-position)<25) {
                launch=position;velocity={};Change(Phase::Charge);
            }
            break;
        }
        case Phase::Charge:
            position=launch;velocity={};
            if (age>=.85f) Change(Phase::Return);
            break;
        case Phase::Return: {
            // Rejoin the nearest part of the circle, never an overdue point.
            orbit=std::atan2(position.y-owner.y,position.x-owner.x);
            Vec target=owner+Vec{std::cos(orbit)*150,std::sin(orbit)*150,250};
            Steer(target,420,dt,500);
            if (Length(target-position)<45) {idleTimer=0;flightHeading=std::atan2(velocity.y,velocity.x);Change(Phase::Orbit);}
            break;
        }
        }
    }
    void Step(float dt,Vec owner,Vec hand,bool perched) {
        if (!initialized || Length(position-owner)>2000) Reset(owner,hand,perched);
        float remaining=std::clamp(dt,0.0f,.1f);
        if (remaining>0) {
            Vec movement=owner-previousOwner;movement.z=0;
            const float distance=Length(movement);
            if (distance/remaining>35) {
                followDirection=movement*(1/distance);movingHold=.35f;
            } else movingHold=(std::max)(0.0f,movingHold-remaining);
            previousOwner=owner;
        }
        while (remaining>.00001f) {
            const float slice=(std::min)(remaining,.02f);
            Substep(slice,owner,hand,perched);remaining-=slice;
        }
    }
    int Action() const {
        if (phase==Phase::Perch) return 2;
        if (phase==Phase::Strike) return 3;
        return 0; // This supplied BMD flaps in action 0; action 1 is gliding.
    }
};
struct Frames {float current=0,previous=0;};
inline Frames Sample(float clock,int count,float rate) {
    if (count<=1) return {};
    const float phase=std::fmod(clock*rate,float(count));
    const float before=std::floor(phase);
    // BMD_Animation blends previous -> current using current's fraction.
    const float next=float((int(before)+1)%count);
    return {next+(phase-before),before};
}
}
