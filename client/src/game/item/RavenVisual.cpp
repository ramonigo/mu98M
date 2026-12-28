#include "stdafx.h"
#include "RavenVisual.h"
#include "RavenMotion.h"
#include "RavenAppearance.h"
#include "assets/data/ContentCatalog.h"
#include "assets/model/ModelTypes.h"
#include "assets/model/SmdImport.h"
#include "game/entity/EntityTypes.h"
#include "game/item/ItemDefines.h"
#include "game/item/ItemTypes.h"
#include "render/EquipmentVisuals.h"
#include "render/JointTypes.h"
#include "render/EffectIds.h"
#include "net/Net.h"
#include "render/Gfx.h"
#include "app/core/Window.h"
#include "ui/UIState.h"
#include "globals.h"
#include "functions.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <array>
#include <algorithm>

extern "C" void DbgLogPublic(const char* msg);
namespace RavenVisual {
namespace {
struct Flight {
    WORD owner=0,targetKey=0;
    DWORD attacked=0,chargeAt=0;
    int rayTargets[6]{},rayCount=0;WORD rayKeys[6]{};
    int target=-1,skill=57,petLevel=1;DWORD petExperience=0,nextExperience=1000;
    float position[3]{},launch[3]{},aim[3]{};
    RavenMotion::Motion motion;
    DWORD updated=0;
    int scene=-1;
    float yaw=0,pitch=0,bank=0;
    bool released=false,raysSpawned=false;DWORD trailTick=0;
};
Flight flights[400];
struct ItemProgress {DWORD serial=0,xp=0,next=0,received=0;int level=1;};
ItemProgress itemProgress[128];
int commandMode=0;bool choosingTarget=false;WORD commandOwner=0;
void NativeEffect(const char* name,const float* position,float* angles,float scale,float alpha,float* light) {
    const int model=gContentCatalog.LoadClientModel("Effect\\MuZeusRaven\\",name);
    if (model<0 || alpha<=0) return;
    char bones[sizeof(g_BoneScratch)];memcpy(bones,g_BoneScratch,sizeof(bones));
    float root[12];memcpy(root,&DAT_06989c9c,sizeof(root));
    void* raw=(void*)(Models+model*BMD_STRIDE);EquipmentModelContext scope(raw);
    BMD* b=AsModel(raw);b->CurrentAction=0;b->BodyScale=scale;b->BodyHeight=0;b->LightEnable=0;
    memcpy(b->BodyOrigin,position,12);float zero[3]{};
    BMD_Animation(raw,(float*)g_BoneScratch,0,0,0,(unsigned*)angles,zero,0,0);
    OBJECT object{};object.Type=(short)model;object.Alpha=alpha;object.Scale=scale;
    object.BlendMesh=-1;object.BlendMeshLight=1;
    memcpy(object.Position,position,12);memcpy(object.Angle,angles,12);
    Equipment_AddMesh(model,&object,light,alpha,0,0,0x42,1);
    memcpy(g_BoneScratch,bones,sizeof(bones));memcpy(&DAT_06989c9c,root,sizeof(root));
}
int Slot(const void* c) {
    const auto offset=(const char*)c-(const char*)(uintptr_t)CharactersClient;
    return offset>=0 && offset<400*CHARACTER_STRIDE && offset%CHARACTER_STRIDE==0
        ? (int)(offset/CHARACTER_STRIDE) : -1;
}
}
bool Equipped(const void* c) {
    if (!c || (AsCharacter(c)->Class&7)!=3) return false;
    short logic=-1, own=-1;
    gContentCatalog.GetEntityPartModels(c,6,logic,own);
    return gContentCatalog.GetModelItemType(own)==GetItemIndex(13,41);
}
static bool RidingFenrir(const void* c) {
    return c && (SceneFlag==4 || !AsCharacter(c)->SafeZone) &&
        IsMuZeusFenrirItem(gContentCatalog.GetModelItemType(gContentCatalog.EntityHelperModel(c)));
}
bool Perched(const void* c) {
    return Slot(c)>=0 && AsCharacter(c)->Object.Type==390 &&
        (SceneFlag==4 || (SceneFlag==5 && AsCharacter(c)->SafeZone)) && !RidingFenrir(c) && Equipped(c);
}
void ApplyPerchPose(void* c,void* raw,float* matrices) {
    if (!Perched(c) || !matrices) return;
    const BMD* model=AsModel(raw);
    if (model->NumActions<=181 || model->NumBones<=42) return;
    const auto* bones=reinterpret_cast<const ModelAnimationBone*>(model->Bones);
    // Keep locomotion on the original action. Only the left arm holds the pet.
    for (int i=34;i<=42;i++) {
        if (bones[i].Dummy || bones[i].Parent<0) continue;
        const auto& pose=bones[i].Keys[181];
        float local[12]{};
        QuatToMatrix(pose.Quaternions,local,0,0);
        for (int axis=0;axis<3;axis++) local[axis*4+3]=pose.Positions[axis];
        R_ConcatTransforms(matrices+bones[i].Parent*12,local,matrices+i*12);
    }
}
void Attack(int casterSlot,int targetSlot,int skill) {
    if (casterSlot<0 || casterSlot>=400 || targetSlot<0 || targetSlot>=400) return;
    const auto* c=AsCharacter((const char*)(uintptr_t)CharactersClient+casterSlot*CHARACTER_STRIDE);
    auto& flight=flights[casterSlot];
    if (flight.owner!=c->Key) { flight=Flight{};flight.owner=c->Key; }
    flight.attacked=Platform::GetTimer().Ticks();flight.target=targetSlot;
    flight.chargeAt=0;flight.released=false;flight.raysSpawned=false;flight.trailTick=0;
    flight.skill=skill;flight.rayCount=0;
    flight.targetKey=AsCharacter((const char*)(uintptr_t)CharactersClient+targetSlot*CHARACTER_STRIDE)->Key;
    const auto* target=AsCharacter((const char*)(uintptr_t)CharactersClient+targetSlot*CHARACTER_STRIDE);
    if (!flight.motion.initialized) {
        RavenMotion::Vec owner{c->Object.Position[0],c->Object.Position[1],c->Object.Position[2]};
        flight.motion.Reset(owner,owner,false);
    }
    for (int axis=0;axis<3;axis++) flight.aim[axis]=target->Object.Position[axis]+(axis==2?65.0f:0.0f);
    flight.launch[0]=flight.motion.position.x;flight.launch[1]=flight.motion.position.y;flight.launch[2]=flight.motion.position.z;
    flight.motion.Attack({flight.aim[0],flight.aim[1],flight.aim[2]},skill);
}
void LightRay(int casterSlot,int targetSlot) {
    if(casterSlot<0 || casterSlot>=400 || targetSlot<0 || targetSlot>=400) return;
    auto& flight=flights[casterSlot];
    if(flight.skill!=58 || flight.rayCount>=6 || !flight.attacked) return;
    const auto* target=AsCharacter((const char*)(uintptr_t)CharactersClient+targetSlot*CHARACTER_STRIDE);
    flight.rayTargets[flight.rayCount]=targetSlot;flight.rayKeys[flight.rayCount++]=target->Key;
}
void Render(std::intptr_t address) {
    auto* c=AsCharacter(address);
    const int slot=Slot(c);
    if (slot<0 || !Equipped(c) || !c->Object.BoneMatrices || c->Object.Alpha<=0.01f ||
        (SceneFlag!=5 && SceneFlag!=4)) return;
    const int model=gContentCatalog.LoadClientModel("Effect\\MuZeusRaven\\","DarkSpirit");
    if (model<0) return;
    const DWORD now=Platform::GetTimer().Ticks();
    if (c==(CHARACTER*)Hero && SceneFlag==5) {
        if (PressKey(VK_F9) && SelectedCharacter>=0 && SelectedCharacter<400) {
            const auto* target=AsCharacter((const char*)(uintptr_t)CharactersClient+SelectedCharacter*CHARACTER_STRIDE);
            const WORD key=target->Key;
            BYTE packet[6]={0xC1,6,0x19,57,(BYTE)(key>>8),(BYTE)key};
            gNetwork.Send(packet,sizeof(packet));
        }
    }
    Flight& flight=flights[slot];
    if (flight.owner!=c->Key) { flight=Flight{};flight.owner=c->Key; }
    const bool flying=SceneFlag==5 && !c->SafeZone;
    const bool mountedPreview=SceneFlag==4 && RidingFenrir(c);
    if(SceneFlag==4) flight.petLevel=RavenAppearance::FromPreviewItemLevel(c->Weapon[1].Level);
    float pos[3];
    const float* hand=(const float*)c->Object.BoneMatrices+37*12;
    const float perchOffset[3]={-10.0f,0.0f,10.0f};
    for (int axis=0;axis<3;axis++) {
        float local=hand[axis*4+3];
        for (int j=0;j<3;j++) local+=hand[axis*4+j]*perchOffset[j];
        pos[axis]=c->Object.Position[axis]+local*c->Object.Scale;
    }
    RavenMotion::Vec owner{c->Object.Position[0],c->Object.Position[1],c->Object.Position[2]};
    auto anchor=RavenAppearance::Anchor({owner.x,owner.y,owner.z},
        {pos[0],pos[1],pos[2]},c->Object.Scale,mountedPreview,c->Object.Angle[2]);
    if(mountedPreview) anchor=RavenAppearance::PreviewOrbit(anchor,flight.motion.animationTime,c->Object.Scale);
    RavenMotion::Vec handPosition{anchor.x,anchor.y,anchor.z};
    const float dt=flight.updated?std::clamp((now-flight.updated)*.001f,0.0f,.1f):.016f;
    flight.updated=now;
    if (flight.scene!=SceneFlag) {
        flight.scene=SceneFlag;flight.motion.Reset(owner,handPosition,!flying);
        flight.yaw=c->Object.Angle[2]-120.0f;flight.attacked=0;
    }
    if (flight.attacked && flight.target>=0 && flight.target<400) {
        const auto* target=AsCharacter((const char*)(uintptr_t)CharactersClient+flight.target*CHARACTER_STRIDE);
        if (target->Key!=flight.targetKey || !target->Object.Live || target->Dead) {
            flight.attacked=0;
            if (flight.motion.phase==RavenMotion::Phase::Approach || flight.motion.phase==RavenMotion::Phase::Charge ||
                flight.motion.phase==RavenMotion::Phase::Strike) flight.motion.Change(RavenMotion::Phase::Return);
        }
    }
    if (flight.attacked && flight.target>=0 && flight.target<400 &&
        flight.motion.phase==RavenMotion::Phase::Approach) {
        const auto* target=AsCharacter((const char*)(uintptr_t)CharactersClient+flight.target*CHARACTER_STRIDE);
        for (int axis=0;axis<3;axis++) flight.aim[axis]=target->Object.Position[axis]+(axis==2?65.0f:0.0f);
        flight.motion.aim={flight.aim[0],flight.aim[1],flight.aim[2]};
    }
    flight.motion.Step(dt,owner,handPosition,!flying);
    if (flight.skill==58 && flight.motion.phase==RavenMotion::Phase::Charge) {
        if (!flight.chargeAt) flight.chargeAt=now-DWORD(flight.motion.age*1000);
        flight.launch[0]=flight.motion.position.x;flight.launch[1]=flight.motion.position.y;flight.launch[2]=flight.motion.position.z;
        if (!flight.released && flight.motion.age>=.4f && c==(CHARACTER*)Hero) {
            BYTE packet[6]={0xC1,6,0x19,60,(BYTE)(flight.targetKey>>8),(BYTE)flight.targetKey};
            gNetwork.Send(packet,sizeof(packet));flight.released=true;
        }
    }
    const auto& point=flight.motion.position;
    pos[0]=point.x;pos[1]=point.y;pos[2]=point.z;
    const auto& velocity=flight.motion.velocity;
    float desiredYaw=flight.yaw,desiredPitch=0,desiredBank=0;
    const float horizontal=std::sqrt(velocity.x*velocity.x+velocity.y*velocity.y);
    if (flight.motion.phase==RavenMotion::Phase::Perch) {
        flight.yaw=mountedPreview?std::remainder(180.0f+flight.motion.animationTime*45.0f,360.0f):c->Object.Angle[2]-120.0f;
    } else {
        if (flight.motion.phase==RavenMotion::Phase::Charge)
            desiredYaw=std::atan2(flight.aim[0]-pos[0],pos[1]-flight.aim[1])*57.2957795f;
        else if (horizontal>2) {
            desiredYaw=std::atan2(velocity.x,-velocity.y)*57.2957795f;
            desiredPitch=std::clamp(-std::atan2(velocity.z,horizontal)*57.2957795f,-50.0f,50.0f);
        }
        const float turn=std::remainder(desiredYaw-flight.yaw,360.0f);
        // The mesh faces the actual trajectory. Steering already smooths position;
        // a second yaw limiter made the pet slide sideways/backwards after transitions.
        flight.yaw=desiredYaw;
        desiredBank=std::clamp(turn*.35f,-22.0f,22.0f);
    }
    const float soften=1-std::exp(-dt*9);
    flight.pitch+=(desiredPitch-flight.pitch)*soften;
    flight.bank+=(desiredBank-flight.bank)*soften;
    const float angle=flight.yaw,pitch=flight.pitch,bank=flight.bank;
    const int action=mountedPreview?0:flight.motion.Action();
    // Independent world pose: never inherit a stale weapon ParentMatrix.
    // It is recorded by the same presentation pass as wings and other equipment.
    void* raw=(void*)(Models+model*BMD_STRIDE);
    EquipmentModelContext scope(raw);
    BMD* b=AsModel(raw);
    b->CurrentAction=(BYTE)action;b->BodyScale=0.7f;
    memcpy(b->BodyOrigin,pos,sizeof(pos));b->BodyHeight=0;b->LightEnable=1;
    float angles[3]={pitch,bank,angle},zero[3]={};
    const int frames=reinterpret_cast<const ModelAnimationAction*>(b->Actions)[action].FrameCount;
    const auto sample=RavenMotion::Sample(flight.motion.animationTime,frames,action==2?2.0f:11.0f);
    unsigned prior;memcpy(&prior,&sample.previous,sizeof(prior));
    BMD_Animation(raw,reinterpret_cast<float*>(&DAT_06970a9c),sample.current,prior,action,
        (unsigned*)angles,zero,0,0);
    OBJECT object{};
    object.Type=(short)model;object.Alpha=c->Object.Alpha;object.Scale=b->BodyScale;
    object.BlendMesh=-1;object.BlendMeshLight=1.0f;
    memcpy(object.Position,pos,sizeof(pos));memcpy(object.Angle,angles,sizeof(angles));
    float light[3]={1.0f,1.0f,1.0f};
    const auto* originalMeshes=b->Meshs;const short originalCount=b->NumMeshs;
    if(originalCount==4 || originalCount==5) {
        const int armor=RavenAppearance::Mesh(flight.petLevel);
        for(int index : {3,armor,4}) {
            if(index>=originalCount) continue;
            b->NumMeshs=1;b->Meshs=(std::uint8_t*)originalMeshes+index*sizeof(Smd::Mesh);
            Equipment_AddMesh(model,&object,light,c->Object.Alpha,0,0,2,1);
        }
        b->NumMeshs=originalCount;b->Meshs=(std::uint8_t*)originalMeshes;
    } else Equipment_AddMesh(model,&object,light,c->Object.Alpha,0,0,2,1);
    const DWORD elapsed=flight.skill==58?now-flight.chargeAt:now-flight.attacked;
    if (flying && flight.attacked && flight.skill==58 && flight.chargeAt && elapsed<1400) {
        float glow[3]={1.0f,.6f,.4f};
        if (elapsed<400) {
            for (int i=0;i<6;i++) {
                const float phase=elapsed*.018f+i*1.0472f;
                float point[3]={pos[0]+std::cos(phase)*30,pos[1]+std::sin(phase)*30,pos[2]+i*5};
                Equipment_AddSprite(1150,point,1.1f,glow,address,0,0);
            }
        } else if (!flight.raysSpawned && flight.rayCount>0 && (flight.rayCount==6 || elapsed>=650)) {
            flight.raysSpawned=true;
            for (int i=0;i<flight.rayCount;i++) {
                const auto* target=AsCharacter((const char*)(uintptr_t)CharactersClient+flight.rayTargets[i]*CHARACTER_STRIDE);
                if(target->Key!=flight.rayKeys[i] || !target->Object.Live || target->Dead) continue;
                float start[3]={pos[0],pos[1],pos[2]+i*3};
                float destination[3]={target->Object.Position[0],target->Object.Position[1],target->Object.Position[2]+65};
                void* raw=CreateJoint(BITMAP_JOINT_SPIRIT,start,destination,angles,13,(intptr_t)&target->Object,20,0,0);
                if (!raw) continue;
                auto* ray=AsJoint(raw);ray->SubType=13;ray->LifeTime=20;ray->Velocity=40;
                ray->Target=(OBJECT*)&target->Object;ray->Scale=20;ray->MaxTails=10;ray->NumTails=0;
                memcpy(ray->StartPosition,start,12);
                ray->Light[0]=1;ray->Light[1]=.6f;ray->Light[2]=.4f;
                ray->Angle[0]=-35.0f-i*6.0f;ray->Angle[2]=angle+(i-2.5f)*18;
                const float fan=angle*.0174532925f+(i-2.5f)*.35f;
                ray->Direction[0]=std::sin(fan)*160;ray->Direction[1]=-std::cos(fan)*160;ray->Direction[2]=110.0f+i*14.0f;
            }
        }
    } else if (flying && flight.attacked && flight.skill!=58 && elapsed<(flight.skill==59?720u:1100u)) {
        // Classic AttackEffect: ten BITMAP_LIGHT/subtype1 streaks per reference tick.
        float glow[3]={1,.8f,.6f};
        if (flight.motion.phase==RavenMotion::Phase::Strike &&
            flight.motion.age>=RavenMotion::StrikeDuration(flight.skill)-.12f &&
            (!flight.trailTick || now-flight.trailTick>=40)) {
            flight.trailTick=now;
            for(int i=0;i<10;i++) {
                float start[3]={pos[0],pos[1],pos[2]};
                void* raw=CreateJoint(BITMAP_LIGHT,start,start,angles,1,0,float(20+rand()%40),0,0);
                if (!raw) continue;
                JOINT* trail=AsJoint(raw);trail->SubType=1;trail->LifeTime=10;trail->MaxTails=20;trail->NumTails=0;
                trail->Scale=float(20+rand()%40);trail->Skill=(BYTE)(rand()%5);trail->Velocity=float(1+rand()%5);
                trail->Angle[0]=30;trail->Angle[1]=0;trail->Angle[2]=float(rand()%360);
                memcpy(trail->Light,glow,12);memcpy(trail->StartPosition,start,12);
            }
        }
        if (flight.motion.phase==RavenMotion::Phase::Escape && pos[2]>owner.z+100)
            NativeEffect("airforce",pos,angles,.35f,.55f,glow);
        const int impact=flight.skill==59?360:400;
        const int flash=int(elapsed)-impact;
        if (flash>=0 && flash<220) {
            float impactAngles[3]={45,0,angle},gold[3]={1,.8f,.6f};
            NativeEffect("DarkLordSkill",flight.aim,impactAngles,.35f+flash*.0007f,(1-flash/220.0f)*.65f,gold);
        }
    }
}
namespace {
int selectedModeSlot=-1,selectedModeSkill=-1;
const char* modeNames[]={"A\xC3\xA7\xC3\xA3o b\xC3\xA1sica","Ataque autom\xC3\xA1tico aleat\xC3\xB3rio","Atacar com o dono","Atacar alvo"};
const char* modeDescriptions[]={"Espera: segue sem atacar.","Ataca monstros aleatorios proximos.","Apoia seus ataques e reage a agressores.","Use o botao direito sobre o monstro."};
void SendControl(int mode,WORD target) {
    BYTE packet[6]={0xC1,6,0x19,(BYTE)(61+mode),(BYTE)(target>>8),(BYTE)target};
    gNetwork.Send(packet,sizeof(packet));
}
}
void ReceiveProgress(const unsigned char* packet,int size) {
    if(size!=20 || packet[6]<1 || packet[6]>50) return;
    DWORD xp=0,next=0,serial=0;
    for(int i=0;i<4;i++) {xp|=DWORD(packet[7+i])<<(8*i);next|=DWORD(packet[11+i])<<(8*i);serial|=DWORD(packet[15+i])<<(8*i);}
    const WORD owner=WORD((packet[4]<<8)|packet[5]);const int itemSlot=packet[19];
    if(Hero && AsCharacter((void*)Hero)->Key==owner && itemSlot<128) {
        itemProgress[itemSlot]={serial,xp,next,Platform::GetTimer().Ticks(),packet[6]};
    }
    if(itemSlot!=1 && itemSlot!=255) return;
    const WORD key=WORD((packet[4]<<8)|packet[5]);int slot=-1;
    for(int i=0;i<400;i++) {
        const auto* c=AsCharacter((const char*)(uintptr_t)CharactersClient+i*CHARACTER_STRIDE);
        if(c->Object.Live && c->Key==key) {slot=i;break;}
    }
    if(slot<0 || slot>=400) return;
    auto& flight=flights[slot];if(flight.owner!=key) {flight=Flight{};flight.owner=key;}
    flight.petLevel=packet[6];flight.petExperience=0;flight.nextExperience=0;
    for(int i=0;i<4;i++) {flight.petExperience|=DWORD(packet[7+i])<<(8*i);flight.nextExperience|=DWORD(packet[11+i])<<(8*i);}
}
const char* ItemProgressText(const void* address) {
    static char text[100];const auto* item=AsItem((void*)address);
    if(!item || item->Type!=GetItemIndex(13,41)) return "";
    const uintptr_t pointer=(uintptr_t)address,wear=(uintptr_t)CharacterMachine+536,bag=(uintptr_t)Inventory;
    int slot=-1;
    if(pointer>=wear && pointer<wear+12*sizeof(ITEM) && (pointer-wear)%sizeof(ITEM)==0) slot=int((pointer-wear)/sizeof(ITEM));
    else if(pointer>=bag && pointer<bag+64*sizeof(ITEM) && (pointer-bag)%sizeof(ITEM)==0) slot=12+int((pointer-bag)/sizeof(ITEM));
    if(slot<0 || slot>=128) return "Consulte o progresso no inventario.";
    const DWORD now=Platform::GetTimer().Ticks();static DWORD asked=0;static int last=-1;
    if(last!=slot || !asked || now-asked>=500) {
        BYTE packet[5]={0xC1,5,0xF3,0xC7,BYTE(slot)};gNetwork.Send(packet,sizeof(packet));asked=now;last=slot;
    }
    const auto& pet=itemProgress[slot];
    if(!pet.received || now-pet.received>1500) return "Carregando progresso deste corvo...";
    std::snprintf(text,sizeof(text),"N\xC3\xADvel %d/50 - XP %u / %u",pet.level,pet.xp,pet.next);return text;
}
const char* ProgressText() {
    static char text[100];const int slot=Slot((void*)Hero);if(slot<0) return "";
    const auto& pet=flights[slot];
    std::snprintf(text,sizeof(text),"Corvo: n\xC3\xADvel %d/50 - XP %u / %u",pet.petLevel,pet.petExperience,pet.nextExperience);
    return text;
}
const char* ModeName(int skill) {return skill>=60 && skill<=63?modeNames[skill-60]:nullptr;}
const char* ModeDescription(int skill) {return skill>=60 && skill<=63?modeDescriptions[skill-60]:nullptr;}
void ReceiveMode(int casterSlot,int mode) {
    const auto* c=AsCharacter((const char*)(uintptr_t)CharactersClient+casterSlot*CHARACTER_STRIDE);
    if (c==(CHARACTER*)Hero) {commandMode=mode;commandOwner=c->Key;choosingTarget=false;}
    if (!mode) {
        auto& flight=flights[casterSlot];flight.attacked=0;
        if (flight.motion.phase!=RavenMotion::Phase::Perch && flight.motion.phase!=RavenMotion::Phase::Land)
            flight.motion.Change(RavenMotion::Phase::Return);
    }
}
bool UseModeSkill(int skill) {
    if (!ModeName(skill) || !Hero || !Equipped((void*)Hero)) return false;
    if (MouseRButtonPush) {
        WORD target=AsCharacter((void*)Hero)->Key;
        if (skill==63) {
            if (SelectedCharacter<0 || SelectedCharacter>=400) return true;
            const auto* c=AsCharacter((const char*)(uintptr_t)CharactersClient+SelectedCharacter*CHARACTER_STRIDE);
            if (!c->Object.Live || c->Dead) return true;
            target=c->Key;
        }
        SendControl(skill-60,target);MouseRButtonPush=0;
    }
    return true;
}
void UpdateControls() {
    if (!Hero || !CharacterAttribute || SceneFlag!=5) {selectedModeSlot=-1;return;}
    BYTE* ca=(BYTE*)(uintptr_t)CharacterAttribute;
    const bool equipped=Equipped((void*)Hero);
    // Virtual command skills use four free entries; ordinary learned spells stay intact.
    if (!equipped) {
        for (int i=0;i<20;i++) if (ca[87+i]>=60 && ca[87+i]<=63) ca[87+i]=0;
        selectedModeSlot=-1;
    } else {
        // Internal attack packets are not player-selectable commands.
        for (int i=0;i<20;i++) if(ca[87+i]>=57 && ca[87+i]<=59) ca[87+i]=0;
        for (int skill=60;skill<=63;skill++) {
            bool found=false;int empty=-1;
            for (int i=0;i<20;i++) {if(ca[87+i]==skill) found=true;else if(!ca[87+i] && empty<0) empty=i;}
            if (!found && empty>=0) ca[87+empty]=(BYTE)skill;
        }
        const int slot=AsCharacter((void*)Hero)->CurrentSkill;
        const int skill=slot<20?ca[87+slot]:0;
        // Selecting a command only prepares it; right-click activates the persistent mode.
        selectedModeSlot=slot;selectedModeSkill=skill;
        
    }
    int total=0;for(int i=0;i<20;i++) if(ca[87+i]) ++total;
    ca[86]=(BYTE)total;
    static int reported=-1;
    if (reported!=total) {reported=total;char info[256];
        std::snprintf(info,sizeof(info),"RavenModes: count=%d equipped=%d entries=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",total,(int)equipped,ca[87],ca[88],ca[89],ca[90],ca[91],ca[92],ca[93],ca[94],ca[95],ca[96],ca[97],ca[98],ca[99],ca[100],ca[101],ca[102],ca[103],ca[104],ca[105],ca[106]);DbgLogPublic(info);}
}
}
