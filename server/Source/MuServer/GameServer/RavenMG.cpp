#include "stdafx.h"
#include "RavenMG.h"
#include "RavenRules.h"
#include "ScepterRules.h"
#include "RavenLedger.h"
#include "Attack.h"
#include "ChaosBox.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "Map.h"
#include "Notice.h"
#include "Path.h"
#include "SkillManager.h"
#include "Util.h"
#include "Viewport.h"
#include "Log.h"

namespace RavenMG {
namespace {
struct State : RavenRules::ControlState {
    char name[11]{}; unsigned next=0,chainNext=0; 
    int chain[4]{},chainCount=0,chainCursor=0;
    bool pending=false;unsigned castAt=0;int castTarget=-1;
    int rays[6]{},rayClasses[6]{},rayCount=0,rayCursor=0,currentRay=-1;
    DWORD raySpawn[6]{};unsigned rayNext=0;
    int ownerTarget=-1,selectedTarget=-1;unsigned ownerAttackAt=0;
    DWORD petSerial=0;RavenRules::PetProgress progress;unsigned infoAt=0;
};
State states[MAX_OBJECT];
unsigned itemQueryAt[MAX_OBJECT]{};
std::string ProgressFolder() {return gPath.GetFullPath("Custom/RavenPets");}
void SendProgress(LPOBJ owner,State& state,int slot=1,bool broadcast=true) {
    BYTE packet[20]={0xC1,20,0xF3,0xC7,SET_NUMBERHB(owner->Index),SET_NUMBERLB(owner->Index),BYTE(state.progress.Level())};
    const std::uint32_t xp=state.progress.experience,next=RavenRules::ExperienceForLevel(std::min(50,state.progress.Level()+1));
    for(int i=0;i<4;i++) {packet[7+i]=BYTE(xp>>(8*i));packet[11+i]=BYTE(next>>(8*i));}
    for(int i=0;i<4;i++) packet[15+i]=BYTE(state.petSerial>>(8*i));
    packet[19]=BYTE(slot);DataSend(owner->Index,packet,sizeof(packet));
    if(broadcast) {packet[19]=255;MsgSendV2(owner,packet,sizeof(packet));}
    state.infoAt=GetTickCount();
}
State& Get(LPOBJ owner) {
    State& s=states[owner->Index];
    if (strncmp(s.name,owner->Name,10)!=0) {
        s=State{}; memcpy(s.name,owner->Name,10);
    }
    const DWORD serial=owner->Inventory[1].m_Serial;
    if(s.petSerial!=serial) {s.petSerial=serial;s.progress=RavenLedger::Load(ProgressFolder(),serial);s.infoAt=0;}
    return s;
}
bool Target(LPOBJ owner,int index,bool completing=false) {
    if (!Equipped(owner) || !owner->Live || !OBJECT_RANGE(index) ||
        !gObjIsConnected(index)) return false;
    LPOBJ target=&gObj[index];
    // Initial MG adaptation is PvE: no pet-assisted attacks on other players.
    if (!target->Live || target->Type!=OBJECT_MONSTER || target->SummonIndex>=0 ||
        owner->Map!=target->Map || !(completing ? ((target->X-owner->X)*(target->X-owner->X)+(target->Y-owner->Y)*(target->Y-owner->Y)<=100) : RavenRules::InRange(target->X-owner->X,target->Y-owner->Y))) return false;
    if (gMap[owner->Map].CheckAttr(owner->X,owner->Y,1) ||
        gMap[target->Map].CheckAttr(target->X,target->Y,1)) return false;
    return gMap[owner->Map].CheckWall(owner->X,owner->Y,target->X,target->Y)!=0 &&
        gSkillManager.CheckSkillTarget(owner,index,index,target->Type)!=0;
}
int Nearest(LPOBJ owner,const int* excluded=nullptr,int count=0) {
    int chosen=-1,best=100000;
    for (int i=0;i<MAX_VIEWPORT;i++) {
        const auto& vp=owner->VpPlayer2[i];
        if (vp.state==VIEWPORT_NONE || vp.type!=OBJECT_MONSTER || !Target(owner,vp.index)) continue;
        bool skip=false;for (int j=0;j<count;j++) if (excluded[j]==vp.index) skip=true;
        if (skip) continue;
        int dx=gObj[vp.index].X-owner->X,dy=gObj[vp.index].Y-owner->Y;
        if (dx*dx+dy*dy<best) {best=dx*dx+dy*dy;chosen=vp.index;}
    }
    return chosen;
}
void Launch(LPOBJ owner,int target,int skill) {
    if (!Target(owner,target)) return;
    gLog.Output(LOG_GENERAL,"[RavenMG][Launch][%s] skill=%d target=%d",owner->Name,skill,target);
    gSkillManager.GCSkillAttackSend(owner,skill,target,1);
    if (skill==LightSkill) return; // Release is validated after approach and charge.
    const int delay=skill==LightSkill?650:skill==RushSkill?360:400;
    gObjAddAttackProcMsgSendDelay(owner,50,target,delay,skill,0);
}
}
void Reset(int index) {if (OBJECT_RANGE(index)) {states[index]=State{};itemQueryAt[index]=0;}}
void ItemInfoRequest(LPOBJ owner,int slot) {
    if(!owner || !OBJECT_RANGE(owner->Index) || !gObjIsConnectedGS(owner->Index) || !Enabled() || !INVENTORY_RANGE(slot)) return;
    const unsigned now=GetTickCount();if(itemQueryAt[owner->Index] && now-itemQueryAt[owner->Index]<150) return;
    itemQueryAt[owner->Index]=now;
    auto& item=owner->Inventory[slot];if(!item.IsItem() || item.m_Index!=GET_ITEM(13,41)) return;
    State snapshot;snapshot.petSerial=item.m_Serial;snapshot.progress=RavenLedger::Load(ProgressFolder(),item.m_Serial);
    SendProgress(owner,snapshot,slot,false);
}
bool Enabled() {
    static unsigned checked=0; static bool enabled=false;
    unsigned now=GetTickCount();
    if (!checked || now-checked>=5000) {
        checked=now;
        FILE* f=fopen(gPath.GetFullPath("Custom/RavenMG.enabled"),"rb");
        enabled=f!=nullptr; if (f) fclose(f);
    }
    return enabled;
}
bool Equipped(LPOBJ owner) {
    return owner && owner->Type==OBJECT_USER && owner->Class==CLASS_MG && Enabled() &&
        owner->Inventory[1].IsItem() && owner->Inventory[1].m_Index==GET_ITEM(13,41) &&
        owner->Inventory[1].m_Durability>0 &&
        (!owner->Inventory[0].IsItem() || owner->Inventory[0].m_TwoHand==0);
}
int Damage(LPOBJ owner,int defense,int skill) {
    auto& state=Get(owner);
    int base=RavenRules::Damage(owner->Energy,owner->Level,state.progress.Level(),0,owner->Strength);
    auto& weapon=owner->Inventory[0];
    if(weapon.IsItem() && weapon.m_IsValidItem && weapon.m_Durability>0 && GET_ITEM_SECTION(weapon.m_Index)==2) {
        const int bonus=int(ScepterRules::PetBonus(GET_ITEM_SUB(weapon.m_Index),weapon.m_Level)*weapon.m_CurrentDurabilityState);
        base=ScepterRules::Apply(base,bonus);
    }
    base=std::max(1,base-std::max(0,defense)/2);
    return skill==LightSkill?RavenRules::LightRayDamage(base,state.currentRay):base;
}
int HitRate(LPOBJ owner) {
    return RavenRules::HitRate(owner->Energy,owner->Level,Get(owner).progress.Level(),owner->Dexterity,owner->Strength);
}
void Request(LPOBJ owner,int target,int skill) {
    if (!IsSkill(skill) || !Target(owner,target)) return;
    State& state=Get(owner); unsigned now=GetTickCount();
    if (state.pending && now-state.castAt<5000) return;
    state.pending=false;
    if (!RavenRules::Ready(now,state.next)) return;
    state.next=now+RavenRules::Cooldown(owner->Dexterity,skill);
    if (skill==LightSkill) {state.pending=true;state.castAt=now;state.castTarget=target;}
    if (skill==RushSkill) {
        state.chain[0]=target;state.chainCount=1;state.chainCursor=1;state.chainNext=now+700;
        while (state.chainCount<4) {
            int next=Nearest(owner,state.chain,state.chainCount);if (next<0) break;
            state.chain[state.chainCount++]=next;
        }
    }
    Launch(owner,target,skill);
}
void Release(LPOBJ owner,int target) {
    if (!Target(owner,target,true)) return;
    State& state=Get(owner);const unsigned now=GetTickCount();
    if (!state.pending || state.castTarget!=target || now-state.castAt<350 || now-state.castAt>5000) return;
    state.pending=false;state.next=now+RavenRules::Cooldown(owner->Dexterity,LightSkill);
    gLog.Output(LOG_GENERAL,"[RavenMG][Release][%s] skill=58 target=%d preparation=%u",owner->Name,target,now-state.castAt);
    int targets[6]={target},count=1;
    while(count<6) {const int next=Nearest(owner,targets,count);if(next<0) break;targets[count++]=next;}
    state.rayCount=6;state.rayCursor=0;state.rayNext=now+250;
    for(int i=0;i<6;++i) {
        const int recipient=targets[i%count];state.rays[i]=recipient;
        state.rayClasses[i]=gObj[recipient].Class;state.raySpawn[i]=gObj[recipient].RegenTime;
        // Existing skill60 message announces each authoritative projectile recipient.
        gSkillManager.GCSkillAttackSend(owner,ReleaseSkill,recipient,1);
    }
}
void Impact(LPOBJ owner,int target,int attackSkill) {
    // Equipment, owner life, map, distance, walls and safe zones are checked again.
    if (!IsSkill(attackSkill) || !Target(owner,target,true) || (attackSkill==LightSkill && Get(owner).currentRay<0)) return;
    CSkill skill;
    if (skill.Set(attackSkill,0)) {
        float before=gObj[target].Life;
        bool applied=gAttack.Attack(owner,&gObj[target],&skill,false,0,0);
        gLog.Output(LOG_GENERAL,"[RavenMG][Impact][%s] skill=%d target=%d applied=%d life=%.0f->%.0f energy=%d",owner->Name,attackSkill,target,(int)applied,before,gObj[target].Life,owner->Energy);
    }
}
void Tick(LPOBJ owner) {
    if (!owner || !OBJECT_RANGE(owner->Index)) return;
    if (!Equipped(owner)) { states[owner->Index]=State{}; return; }
    State& state=Get(owner);
    while(state.rayCursor<state.rayCount && RavenRules::Ready(GetTickCount(),state.rayNext)) {
        const int ray=state.rayCursor++,recipient=state.rays[ray];state.rayNext+=75;
        if(Target(owner,recipient,true) && gObj[recipient].Class==state.rayClasses[ray] && gObj[recipient].RegenTime==state.raySpawn[ray]) {
            state.currentRay=ray;Impact(owner,recipient,LightSkill);state.currentRay=-1;
        }
    }
    if (!state.infoAt || GetTickCount()-state.infoAt>=2000) SendProgress(owner,state);
    if (state.pending && (GetTickCount()-state.castAt>5000 || !Target(owner,state.castTarget,true))) {
        state.pending=false;state.next=GetTickCount()+300;
    }
    if (state.chainCursor<state.chainCount && RavenRules::Ready(GetTickCount(),state.chainNext)) {
        Launch(owner,state.chain[state.chainCursor++],RushSkill);
        state.chainNext=GetTickCount()+700;
    }
    if (!state.mode || !RavenRules::Ready(GetTickCount(),state.next)) return;
    int chosen=-1, candidates=0;
    if (state.mode==3 && Target(owner,state.selectedTarget)) chosen=state.selectedTarget;
    if (state.mode==2 && GetTickCount()-state.ownerAttackAt<5000 && Target(owner,state.ownerTarget)) chosen=state.ownerTarget;
    const bool locked=chosen>=0;
    for (int i=0;i<MAX_VIEWPORT && !locked;i++) {
        if (owner->VpPlayer2[i].state==VIEWPORT_NONE || owner->VpPlayer2[i].type!=OBJECT_MONSTER) continue;
        int target=owner->VpPlayer2[i].index;
        if (!Target(owner,target)) continue;
        if (state.mode==3) continue;
        if (state.mode==2 && gObj[target].TargetNumber!=owner->Index) continue;
        if (GetLargeRand()%++candidates==0) chosen=target;
    }
    if (chosen>=0) {
        if (!state.pending) Request(owner,chosen,state.NextAttack(GetLargeRand()));
    }
}
void Control(LPOBJ owner,int mode,int target) {
    if (!Equipped(owner) || mode<0 || mode>3) return;
    State& state=Get(owner);
    if (mode==3 && !Target(owner,target)) return;
    state.Select(mode);state.selectedTarget=mode==3?target:-1;
    if (!mode) {state.pending=false;state.chainCount=state.chainCursor=0;}
    gSkillManager.GCSkillAttackSend(owner,61+mode,owner->Index,1);
    gLog.Output(LOG_GENERAL,"[RavenMG][Mode][%s] mode=%d target=%d",owner->Name,mode,state.selectedTarget);
}
void GainExperience(LPOBJ owner,int monsterLevel) {
    if(!Equipped(owner)) return;
    State& state=Get(owner);if(!RavenLedger::ValidSerial(state.petSerial)) return;
    auto next=state.progress;const int before=next.Level();next.Gain(unsigned(std::clamp(monsterLevel,1,200))*200u);
    if(next.experience==state.progress.experience) return;
    if(!RavenLedger::Save(ProgressFolder(),state.petSerial,next)) {
        gLog.Output(LOG_GENERAL,"[RavenMG][Progress] save failed serial=%u",state.petSerial);return;
    }
    state.progress=next;
    if(next.Level()!=before) {
        gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Nivel %d/50!",next.Level());SendProgress(owner,state);
        gLog.Output(LOG_GENERAL,"[RavenMG][Level][%s] serial=%u level=%d xp=%u",owner->Name,state.petSerial,next.Level(),next.experience);
    }
}
void OwnerAttack(LPOBJ owner,int target) {
    if (!Equipped(owner) || !Target(owner,target)) return;
    State& state=Get(owner);state.ownerTarget=target;state.ownerAttackAt=GetTickCount();
}
bool NpcTalk(LPOBJ npc,LPOBJ owner) {
    if(npc->Class!=226 && npc->Class!=227) return false;
    if(!Enabled()) {gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Servico indisponivel.");return true;}
    if(npc->Class==226) return false; // Native Chaos station, with its own guide.
    auto& pet=owner->Inventory[1];
    if(!pet.IsItem() || pet.m_Index!=GET_ITEM(13,41)) {
        gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Equipe o corvo na mao esquerda para reparar.");return true;
    }
    if(pet.m_Durability>=pet.m_BaseDurability) {
        gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Sua vida ja esta completa.");return true;
    }
    DWORD money=owner->Money;
    if(gItemManager.RepairItem(owner,&pet,1,0,&money)) {
        GCMoneySend(owner->Index,owner->Money);
        gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Reparado. Nivel e experiencia preservados.");
    }
    return true;
}
bool Command(LPOBJ owner,const char* message) {
    if (strncmp(message,"/corvo",6)!=0 || (message[6] && message[6]!=' ')) return false;
    if (!Enabled()) return true;
    const char* arg=message+6; while (*arg==' ') ++arg;
    if (strcmp(arg,"teste")==0 && (owner->Authority&32)) {
        gObjTeleport(owner->Index,0,180,128);return true;
    }
    if (strcmp(arg,"criar")==0 && (owner->Authority&32)) {
        GDCreateItemSend(owner->Index,0xEB,0,0,GET_ITEM(13,41),0,255,1,0,0,-1,0);
        return true;
    }
    if (!Equipped(owner)) {
        gNotice.GCNoticeSend(owner->Index,1,"[Corvo] MG: equipe o corvo na mao esquerda.");return true;
    }
    State& state=Get(owner);
    if (!strncmp(arg,"nivel ",6) && (owner->Authority&32)) {
        int level=atoi(arg+6);if(level<1 || level>50) return true;
        auto next=state.progress;next.experience=RavenRules::ExperienceForLevel(level);
        if(RavenLedger::Save(ProgressFolder(),state.petSerial,next)) {state.progress=next;SendProgress(owner,state);gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Nivel de teste: %d/50.",level);}
        return true;
    }
    if (!strcmp(arg,"auto")) {
        const bool enable=state.mode!=1;
        Control(owner,enable?1:0,-1);
        if (!enable) {state.pending=false;state.chainCount=state.chainCursor=0;}
        gNotice.GCNoticeSend(owner->Index,1,enable?"[Corvo] Automatico ligado: ataques variados.":"[Corvo] Automatico desligado.");
        return true;
    }
    if (!strcmp(arg,"investida") || !strcmp(arg,"luz")) {
        int target=Nearest(owner);
        if (target<0) {gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Nenhum monstro proximo fora da cidade.");return true;}
        if (state.pending || !RavenRules::Ready(GetTickCount(),state.next)) {gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Aguarde a recarga.");return true;}
        state.mode=0;
        Request(owner,target,!strcmp(arg,"luz")?LightSkill:RushSkill);
        gNotice.GCNoticeSend(owner->Index,1,!strcmp(arg,"luz")?"[Corvo] Disparo luminoso.":"[Corvo] Investida rapida.");
        return true;
    }
    if (!strcmp(arg,"seguir") || !strcmp(arg,"recolher")) {state.mode=0;state.chainCount=state.chainCursor=0;state.pending=false;}
    else if (!strcmp(arg,"defender")) state.mode=2;
    else if (!strcmp(arg,"cacar")) state.mode=1;
    else {
        gNotice.GCNoticeSend(owner->Index,1,"[Corvo] /corvo seguir | defender | cacar. F9: atacar o monstro selecionado.");return true;
    }
    Control(owner,state.mode,-1);
    gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Modo: %s.",state.mode==1?"automatico aleatorio":state.mode==2?"apoio ao dono":"espera");
    return true;
}
bool Mix(LPOBJ owner) {
    if (!Enabled()) return false;
    int spirit=0,bless=0,soul=0,chaos=0,creation=0,other=0;
    for (int i=0;i<CHAOS_BOX_SIZE;i++) {
        CItem& item=owner->ChaosBox[i]; if (!item.IsItem()) continue;
        if (item.m_Index==GET_ITEM(13,42)) ++spirit;
        else if (item.m_Index==GET_ITEM(14,13)) ++bless;
        else if (item.m_Index==GET_ITEM(14,14)) ++soul;
        else if (item.m_Index==GET_ITEM(12,15)) ++chaos;
        else if (item.m_Index==GET_ITEM(14,22)) ++creation;
        else ++other;
    }
    if (!spirit) return false;
    // A partial raven recipe must never fall through into an unrelated mixture.
    if (owner->Class!=CLASS_MG || !RavenRules::Recipe(spirit,bless,soul,chaos,creation,other)) {
        gNotice.GCNoticeSend(owner->Index,1,"[Corvo] Receita: 1 Espirito, 2 Bless, 2 Soul, 1 Chaos, 1 Creation.");
        gChaosBox.GCChaosMixSend(owner->Index,7,0); return true;
    }
    owner->ChaosSuccessRate=RavenRules::MixChance;owner->ChaosMoney=RavenRules::MixMoney;
    if (owner->Money<RavenRules::MixMoney) {gChaosBox.GCChaosMixSend(owner->Index,2,0);return true;}
    owner->Money-=RavenRules::MixMoney;GCMoneySend(owner->Index,owner->Money);
    if (GetLargeRand()%100<RavenRules::MixChance)
        GDCreateItemSend(owner->Index,0xFF,0,0,GET_ITEM(13,41),0,255,1,0,0,-1,0);
    else {gChaosBox.ChaosBoxInit(owner);gChaosBox.GCChaosBoxSend(owner);gChaosBox.GCChaosMixSend(owner->Index,0,0);}
    return true;
}
}
