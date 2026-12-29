#include "RavenRules.h"
#include "SpeedReportRules.h"
#include "ScepterRules.h"
#include "RavenLedger.h"
#include <filesystem>
#include <fstream>
#include <cassert>
#include <climits>
#include <iostream>
int main(){
 using namespace RavenRules;
 SpeedReportRules::History speeds;
 assert(!speeds.Matches(56,56,10));speeds.Record(56,56,100);
 assert(speeds.Matches(56,56,101) && speeds.Matches(56,56,2100));
 assert(!speeds.Matches(56,56,2101) && !speeds.Matches(57,56,101) && !speeds.Matches(56,9,101));
 speeds.Record(9,9,200);speeds.Record(49,49,300);assert(speeds.Matches(56,56,301));
 speeds.Record(56,56,1000);assert(speeds.Matches(56,56,2900));
 speeds=SpeedReportRules::History{};assert(!speeds.Matches(56,56,2900));
 speeds.Record(56,56,0xfffffff0u);assert(speeds.Matches(56,56,20));
 assert(!speeds.Matches(56,56,3000));speeds.Record(-1,-1,20);assert(!speeds.Matches(-1,-1,20));
 PetProgress pet;assert(pet.Level()==1);pet.Gain(1000);assert(pet.Level()==2);
 pet.experience=ExperienceForLevel(20);assert(pet.Level()==20);
 pet.experience=ExperienceForLevel(40);assert(pet.Level()==40);
 pet.Gain(UINT_MAX);assert(pet.Level()==50 && pet.experience==ExperienceForLevel(50));
 auto folder=std::filesystem::temp_directory_path()/"muzeus-raven-ledger-test";
 std::filesystem::create_directories(folder);std::filesystem::remove(RavenLedger::File(folder,1234));
 assert(!RavenLedger::Save(folder,0,pet));assert(RavenLedger::Save(folder,1234,pet));
 assert(RavenLedger::Load(folder,1234).Level()==50);
 {std::ofstream partial(RavenLedger::File(folder,1234),std::ios::app);partial<<"1 1234 42";}
 assert(RavenLedger::Load(folder,1234).Level()==50);
 pet.experience=ExperienceForLevel(20);assert(RavenLedger::Save(folder,1234,pet));
 assert(RavenLedger::Load(folder,1234).Level()==20);
 std::filesystem::remove(RavenLedger::File(folder,1234));
 ControlState mode;mode.Select(1);assert(mode.NextAttack(0)==57);
 mode.Select(1);assert(mode.NextAttack(0)==57);assert(mode.automaticStep==2);
 assert(mode.NextAttack(1)==59&&mode.NextAttack(2)==58);
 mode.Select(0);mode.Select(1);assert(mode.automaticStep==0&&mode.NextAttack(2)==58);
 int total=0;for(int ray=0;ray<6;++ray){const int value=LightRayDamage(1000,ray);total+=value;if(ray)assert(value>LightRayDamage(1000,ray-1));}
 assert(total==2400&&LightRayDamage(1000,-1)==0&&LightRayDamage(1000,6)==0);
 assert(LightRayDamage(INT_MAX,5)==1000000&&LightRayDamage(0,0)==0);
 for(int skill: {57,58,59}) {unsigned previous=Cooldown(0,skill);
  for(int agility=0;agility<=33000;agility+=31) {auto next=Cooldown(agility,skill);assert(next<=previous && next>=675);previous=next;}}
 assert(Cooldown(-1,57)==1080 && Cooldown(INT_MAX,59)==2700);
 assert(InRange(0,6));assert(InRange(-6,0));assert(!InRange(6,1));assert(!InRange(0,7));
 assert(Ready(100,100));assert(!Ready(99,100));assert(Ready(2,0xfffffffe));assert(!Ready(0xfffffffe,2));
 assert(Recipe(1,2,2,1,1,0));assert(!Recipe(0,2,2,1,1,0));assert(!Recipe(1,2,2,1,1,1));assert(!Recipe(2,2,2,1,1,0));
 assert(!Recipe(1,1,2,1,1,0));assert(!Recipe(1,2,1,1,1,0));assert(!Recipe(1,2,2,0,1,0));assert(!Recipe(1,2,2,1,0,0));
 for(int energy=0;energy<65000;energy+=11){assert(Damage(energy+11,400,0,200)>=Damage(energy,400,0,200));assert(Damage(energy,400,0,200)<=Damage(energy,400,1,200));}
 assert(Damage(1500,400,1,0)==516);
 assert(Damage(26,1,1,0)==14 && Damage(26,1,50,0)==27);
 assert(Damage(32000,400,50,0)==21150);
 assert(HitRate(26,1,1,26)==25);
 assert(Damage(26,1,1,0,26)==23 && Damage(26,1,50,0,26)==45);
 for(int stat=0;stat<=32000;stat+=113) {
   assert(Damage(stat,400,50,200,26)==Damage(26,400,50,200,stat));
   assert(HitRate(stat,400,50,1000,26)==HitRate(26,400,50,1000,stat));
 }
 assert(Damage(32000,400,50,200,32000)>Damage(32000,400,50,200,26));
 assert(HitRate(32000,400,50,32000)>HitRate(26,1,1,26));
 for(int sub=9;sub<=14;++sub) {
   assert(ScepterRules::PetBonus(sub,0)>=15 && ScepterRules::PetBonus(sub,13)>ScepterRules::PetBonus(sub,0));
   assert(ScepterRules::MagicBonus(sub,13)<ScepterRules::PetBonus(sub,13));
 }
 assert(ScepterRules::PetBonus(8,15)==0 && ScepterRules::MagicBonus(15,15)==0);
 assert(ScepterRules::Apply(1000,15)==1150);
 assert(Damage(INT_MAX,INT_MAX,INT_MAX,0)==1000000);assert(Damage(-1,-1,-1,10000)==1);
 std::cout<<"PASS: range, cooldown including wrap, complete/invalid recipes, energy scaling, level scaling and damage limits.\n";
}
